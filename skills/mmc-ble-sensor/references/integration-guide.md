<p align="right"><a href="integration-guide.zh_CN.md">简体中文</a> · <strong>English</strong></p>

# ESP-IDF & AI Passport Integration Guide

> **Scope note**: The code examples in this guide target **ESP-IDF / FoloToy AI Passport** (Workflows A & B). For ARM MCU, Python, Android, and iOS integration steps, follow Workflows C–F in `../SKILL.md`.

## 1. Adding the `mmc_sensor` component

Copy `assets/mmc_sensor/` from this skill folder (or `components/mmc_sensor/` from a full kit checkout) into `<your-passport-project>/components/mmc_sensor/`.

`CMakeLists.txt` automatically:
- Adds `include/` (`mmc_sensor.h` and `mmc_scanner.h`);
- Links `lib/${IDF_TARGET}/libmmc_sensor.a`;
- Compiles `src/mmc_scanner.c` **only** when `CONFIG_BT_NIMBLE_ENABLED` and `CONFIG_BT_NIMBLE_ROLE_OBSERVER` are enabled (so when NimBLE is disabled on supported targets such as `esp32c2`/`esp32c3`/`esp32c6`/`esp32h2`, you can still compile `mmc_sensor.h` + `libmmc_sensor.a` cleanly and call `mmc_sensor_parse_adv()` directly on raw AD bytes received over UART/Wi-Fi).

## 2. Minimal `sdkconfig.defaults` for ESP32-C3 (no PSRAM)

AI Passport runs on ESP32-C3 with **no PSRAM**. Keep NimBLE strictly scoped to Observer mode when your app does not advertise or accept GATT connections:

```ini
CONFIG_BT_ENABLED=y
CONFIG_BT_NIMBLE_ENABLED=y
CONFIG_BT_NIMBLE_ROLE_OBSERVER=y
CONFIG_BT_NIMBLE_ROLE_CENTRAL=n
CONFIG_BT_NIMBLE_ROLE_PERIPHERAL=n
CONFIG_BT_NIMBLE_ROLE_BROADCASTER=n
CONFIG_BT_NIMBLE_SM_LEGACY=n
CONFIG_BT_NIMBLE_SM_SC=n
CONFIG_BT_NIMBLE_MAX_CONNECTIONS=0
CONFIG_BT_NIMBLE_HOST_BASED_PRIVACY=n
CONFIG_BT_NIMBLE_NVS_PERSIST=n
```

> Note: If an older ESP-IDF 5.x Kconfig requires `CONFIG_BT_NIMBLE_MAX_CONNECTIONS >= 1`, set it to `1`.

## 3. Minimal application lifecycle

```c
#include "mmc_scanner.h"

void app_sensor_start(void) {
    mmc_scanner_config_t cfg = mmc_scanner_default_config();
    cfg.min_rssi = -85;
    cfg.passive  = true; /* MOT-U202 & MHO-C122 send full data in primary adv */
    ESP_ERROR_CHECK(mmc_scanner_init(&cfg));
}

/* Poll from an LVGL timer (e.g. every 200 ms) or app worker task: */
void app_sensor_poll(void) {
    static bool started = false;
    if (!started && mmc_scanner_ready()) {
        if (mmc_scanner_start(0) == 0) { /* 0 = continuous; or 30000 for 30s window */
            started = true;
        }
    }

    mmc_scanner_sample_t s;
    while (mmc_scanner_pop(&s, 0)) {
        const char *model = mmc_sensor_model_name(s.reading.model);
        bool has_hum = (s.reading.valid_mask & MMC_SENSOR_HAS_HUMIDITY) != 0;
        /* Update UI state safely here (already on LVGL task, or hold bsp_lvgl_lock()). */
        (void)model;
        (void)has_hum;
    }
}
```

## 4. BLE + Wi-Fi coexistence on ESP32-C3 (no PSRAM)

Running LVGL + NimBLE + Wi-Fi + TLS simultaneously on ESP32-C3 without PSRAM frequently exhausts contiguous DRAM heap. For cloud upload / MQTT / Home Assistant apps, use **time-slicing**:

1. Start `mmc_scanner_init()` and scan for 10–30 s until all target sensors report.
2. Call `mmc_scanner_deinit()` to release NimBLE host task stack and controller buffers.
3. Connect Wi-Fi, publish readings, disconnect and deinit Wi-Fi.
4. Repeat on the next interval.

## 5. Deep sleep & audio interaction

- Before entering deep sleep, call `mmc_scanner_deinit()` so NimBLE cleanly stops its task and controller before AI Passport powers down the codec and display.
- Keep audio alerts (e.g. `bsp_audio_*`) in a dedicated worker task; never trigger blocking PCM writes directly from a button callback or BLE callback.
