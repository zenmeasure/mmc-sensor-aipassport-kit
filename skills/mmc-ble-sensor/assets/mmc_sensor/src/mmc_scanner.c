#include "mmc_scanner.h"

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "host/ble_gap.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nvs_flash.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

static const char *TAG = "mmc_scanner";

#define MMC_SCANNER_STOP_TIMEOUT_MS 2000u
#define MMC_SCANNER_HOST_STACK_SIZE 4096u

static QueueHandle_t s_queue = NULL;
static SemaphoreHandle_t s_host_stopped = NULL;
static TaskHandle_t s_host_task = NULL;
static mmc_scanner_config_t s_cfg;
static mmc_sensor_decoder_t s_decoder;
static atomic_bool s_ready = false;
static atomic_int s_min_rssi = -90;
static uint8_t s_own_addr_type = 0;
static bool s_initialized = false;

static void gap_mac_to_msb(const uint8_t gap_val[6], uint8_t out_msb[6])
{
    for (int i = 0; i < 6; i++) {
        out_msb[i] = gap_val[5 - i];
    }
}

static bool mac_allowed(const uint8_t mac_msb[6])
{
    if (s_cfg.allowlist_count == 0u) {
        return true;
    }
    for (uint8_t i = 0; i < s_cfg.allowlist_count; i++) {
        if (memcmp(s_cfg.allowlist[i], mac_msb, 6) == 0) {
            return true;
        }
    }
    return false;
}

static int on_gap_event(struct ble_gap_event *event, void *arg)
{
    (void)arg;
    if (event->type != BLE_GAP_EVENT_DISC) {
        return 0;
    }

    int8_t rssi = event->disc.rssi;
    int min_rssi = atomic_load(&s_min_rssi);
    if (rssi <= min_rssi || rssi > 0) {
        return 0;
    }

    uint8_t mac_msb[6];
    gap_mac_to_msb(event->disc.addr.val, mac_msb);
    if (!mac_allowed(mac_msb)) {
        return 0;
    }

    uint8_t addr7[7];
    addr7[0] = event->disc.addr.type;
    memcpy(addr7 + 1, event->disc.addr.val, 6);

    mmc_scanner_sample_t sample;
    memset(&sample, 0, sizeof(sample));
    sample.addr_type = event->disc.addr.type;
    memcpy(sample.mac, mac_msb, sizeof(sample.mac));
    sample.rssi = rssi;
    sample.timestamp_ms = (uint64_t)(esp_timer_get_time() / 1000);

    if (!mmc_sensor_decoder_feed(
            &s_decoder,
            addr7,
            event->disc.data,
            event->disc.length_data,
            sample.timestamp_ms,
            &sample.reading)) {
        return 0;
    }

    if (s_cfg.model_filter != MMC_MODEL_UNKNOWN &&
        sample.reading.model != s_cfg.model_filter) {
        return 0;
    }

    if (s_queue) {
        if (xQueueSend(s_queue, &sample, 0) != pdTRUE) {
            /* Queue full: drop oldest sample so consumers always see fresh data. */
            mmc_scanner_sample_t dropped;
            (void)xQueueReceive(s_queue, &dropped, 0);
            (void)xQueueSend(s_queue, &sample, 0);
        }
    }
    return 0;
}

static void on_sync(void)
{
    int rc = ble_hs_util_ensure_addr(0);
    if (rc == 0) {
        rc = ble_hs_id_infer_auto(0, &s_own_addr_type);
    }
    atomic_store(&s_ready, rc == 0);
    if (rc != 0) {
        ESP_LOGE(TAG, "NimBLE address sync failed: %d", rc);
    }
}

static void on_reset(int reason)
{
    atomic_store(&s_ready, false);
    ESP_LOGW(TAG, "NimBLE host reset: %d", reason);
}

static void host_task(void *arg)
{
    (void)arg;
    nimble_port_run();
    atomic_store(&s_ready, false);
    if (s_host_stopped) {
        xSemaphoreGive(s_host_stopped);
    }
    for (;;) {
        vTaskSuspend(NULL);
    }
}

static esp_err_t ensure_nvs_ready(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS requires erase/reinit for RF calibration");
        err = nvs_flash_erase();
        if (err == ESP_OK) {
            err = nvs_flash_init();
        }
    }
    return err;
}

mmc_scanner_config_t mmc_scanner_default_config(void)
{
    mmc_scanner_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.min_rssi            = -90;
    cfg.passive             = true;
    cfg.scan_interval_units = 160; /* 100 ms */
    cfg.scan_window_units   = 80;  /* 50 ms  */
    cfg.queue_depth         = 8;
    cfg.model_filter        = MMC_MODEL_UNKNOWN;
    return cfg;
}

esp_err_t mmc_scanner_init(const mmc_scanner_config_t *cfg)
{
    if (s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    s_cfg = cfg ? *cfg : mmc_scanner_default_config();
    if (s_cfg.queue_depth == 0u) {
        s_cfg.queue_depth = 8u;
    }
    if (s_cfg.scan_interval_units == 0u) {
        s_cfg.scan_interval_units = 160u;
    }
    if (s_cfg.scan_window_units == 0u || s_cfg.scan_window_units > s_cfg.scan_interval_units) {
        s_cfg.scan_window_units = s_cfg.scan_interval_units / 2u;
        if (s_cfg.scan_window_units == 0u) {
            s_cfg.scan_window_units = s_cfg.scan_interval_units;
        }
    }
    if (s_cfg.allowlist_count > MMC_SCANNER_MAX_ALLOWLIST) {
        s_cfg.allowlist_count = MMC_SCANNER_MAX_ALLOWLIST;
    }

    esp_err_t err = ensure_nvs_ready();
    if (err != ESP_OK) {
        return err;
    }

    mmc_sensor_decoder_init(&s_decoder);
    atomic_store(&s_min_rssi, s_cfg.min_rssi);
    atomic_store(&s_ready, false);

    s_queue = xQueueCreate(s_cfg.queue_depth, sizeof(mmc_scanner_sample_t));
    s_host_stopped = xSemaphoreCreateBinary();
    if (!s_queue || !s_host_stopped) {
        if (s_queue) { vQueueDelete(s_queue); s_queue = NULL; }
        if (s_host_stopped) { vSemaphoreDelete(s_host_stopped); s_host_stopped = NULL; }
        return ESP_ERR_NO_MEM;
    }

    err = nimble_port_init();
    if (err != ESP_OK) {
        vQueueDelete(s_queue); s_queue = NULL;
        vSemaphoreDelete(s_host_stopped); s_host_stopped = NULL;
        return err;
    }

    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.reset_cb = on_reset;
    s_initialized = true;

    if (xTaskCreate(host_task, "mmc_ble", MMC_SCANNER_HOST_STACK_SIZE, NULL, 5, &s_host_task) != pdPASS) {
        s_host_task = NULL;
        (void)mmc_scanner_deinit();
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

esp_err_t mmc_scanner_deinit(void)
{
    if (!s_initialized) {
        return ESP_OK;
    }

    if (s_host_task) {
        if (ble_gap_disc_active()) {
            (void)ble_gap_disc_cancel();
        }
        int rc = nimble_port_stop();
        if (rc != 0) {
            ESP_LOGE(TAG, "nimble_port_stop failed: %d", rc);
            return ESP_FAIL;
        }
        if (xSemaphoreTake(s_host_stopped, pdMS_TO_TICKS(MMC_SCANNER_STOP_TIMEOUT_MS)) != pdTRUE) {
            ESP_LOGE(TAG, "Timed out waiting for NimBLE host stop");
            return ESP_ERR_TIMEOUT;
        }
        vTaskDelete(s_host_task);
        s_host_task = NULL;
    }

    esp_err_t err = nimble_port_deinit();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "nimble_port_deinit failed: %s", esp_err_to_name(err));
        return err;
    }

    if (s_queue) {
        vQueueDelete(s_queue);
        s_queue = NULL;
    }
    if (s_host_stopped) {
        vSemaphoreDelete(s_host_stopped);
        s_host_stopped = NULL;
    }

    atomic_store(&s_ready, false);
    s_initialized = false;
    return ESP_OK;
}

bool mmc_scanner_ready(void)
{
    return atomic_load(&s_ready);
}

int mmc_scanner_start(uint32_t duration_ms)
{
    if (!mmc_scanner_ready()) {
        return BLE_HS_ENOTSYNCED;
    }
    if (ble_gap_disc_active()) {
        return 0;
    }
    if (s_queue) {
        xQueueReset(s_queue);
    }
    mmc_sensor_decoder_init(&s_decoder);

    struct ble_gap_disc_params params;
    memset(&params, 0, sizeof(params));
    params.passive = s_cfg.passive ? 1 : 0;
    params.itvl = s_cfg.scan_interval_units;
    params.window = s_cfg.scan_window_units;
    params.filter_duplicates = 0;
    params.limited = 0;

    int32_t dur = (duration_ms == 0u) ? BLE_HS_FOREVER : (int32_t)duration_ms;
    return ble_gap_disc(s_own_addr_type, dur, &params, on_gap_event, NULL);
}

int mmc_scanner_stop(void)
{
    if (!mmc_scanner_ready() || !ble_gap_disc_active()) {
        return 0;
    }
    return ble_gap_disc_cancel();
}

bool mmc_scanner_is_scanning(void)
{
    return mmc_scanner_ready() && ble_gap_disc_active();
}

bool mmc_scanner_pop(mmc_scanner_sample_t *out, uint32_t timeout_ms)
{
    if (!out || !s_queue) {
        return false;
    }
    TickType_t ticks = (timeout_ms == 0u) ? 0 : pdMS_TO_TICKS(timeout_ms);
    return xQueueReceive(s_queue, out, ticks) == pdTRUE;
}

void mmc_scanner_set_min_rssi(int8_t min_rssi)
{
    atomic_store(&s_min_rssi, min_rssi);
}

void mmc_scanner_format_mac(const uint8_t mac[6], char out[18])
{
    if (!mac || !out) {
        return;
    }
    snprintf(out, 18, "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}
