#pragma once

#include "esp_err.h"
#include "zm_sensor.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Maximum number of MAC addresses supported in the scanner allowlist. */
#define ZM_SCANNER_MAX_ALLOWLIST 8u

/** Scanner configuration for ESP-IDF NimBLE Observer mode. */
typedef struct {
    int8_t   min_rssi;              /**< Drop packets with RSSI <= min_rssi (default: -90; use -127 to accept all) */
    bool     passive;               /**< true = passive scan (recommended; MOT-U202 & MHO-C122 need no scan response) */
    uint16_t scan_interval_units;   /**< BLE scan interval in 0.625 ms units (default: 160 = 100 ms) */
    uint16_t scan_window_units;     /**< BLE scan window in 0.625 ms units   (default: 80  = 50 ms) */
    uint16_t queue_depth;           /**< Sample queue depth (default: 8) */
    uint16_t model_filter;          /**< ZM_MODEL_UNKNOWN = all supported models; or specific zm_sensor_model_t */
    uint8_t  allowlist_count;       /**< 0 = accept any nearby sensor; 1..ZM_SCANNER_MAX_ALLOWLIST = bound MACs only */
    uint8_t  allowlist[ZM_SCANNER_MAX_ALLOWLIST][6]; /**< MACs in standard human order (MSB first: AA:BB:CC:DD:EE:FF) */
} zm_scanner_config_t;

/** Decoded sensor reading delivered from the NimBLE scanner queue. */
typedef struct {
    zm_sensor_reading_t reading;
    uint8_t  addr_type;    /**< BLE address type */
    uint8_t  mac[6];       /**< Standard human order MAC (MSB first: mac[0]:mac[1]:...:mac[5]) */
    int8_t   rssi;         /**< Received signal strength in dBm */
    uint64_t timestamp_ms; /**< Monotonic uptime timestamp in milliseconds */
} zm_scanner_sample_t;

/** Return conservative defaults tuned for FoloToy AI Passport (ESP32-C3, no PSRAM). */
zm_scanner_config_t zm_scanner_default_config(void);

/**
 * Initialize NimBLE in Observer mode and start the host task.
 * Safe to call NVS init automatically if the application has not done so yet.
 */
esp_err_t zm_scanner_init(const zm_scanner_config_t *cfg);

/**
 * Stop scanning, stop the NimBLE host task, and release NimBLE RAM.
 * Recommended before starting Wi-Fi uploads or entering deep sleep on no-PSRAM boards.
 */
esp_err_t zm_scanner_deinit(void);

/** Return true once the NimBLE host has synced and is ready to scan. */
bool zm_scanner_ready(void);

/**
 * Start scanning for sensors.
 * @param duration_ms 0 = continuous scan until zm_scanner_stop(); >0 = bounded window (e.g. 30000 ms).
 * @return 0 on success, or NimBLE error code (e.g. BLE_HS_ENOTSYNCED if not ready yet).
 */
int zm_scanner_start(uint32_t duration_ms);

/** Cancel an active scan (returns 0 on success or if not scanning). */
int zm_scanner_stop(void);

/** Return true if a BLE discovery scan is currently active. */
bool zm_scanner_is_scanning(void);

/**
 * Pop the next decoded sensor sample from the queue.
 * Safe to call from an LVGL timer (with timeout_ms = 0) or a worker task.
 */
bool zm_scanner_pop(zm_scanner_sample_t *out, uint32_t timeout_ms);

/** Update RSSI filter threshold at runtime without restarting NimBLE. */
void zm_scanner_set_min_rssi(int8_t min_rssi);

/** Format a 6-byte MSB-first MAC into "AA:BB:CC:DD:EE:FF". */
void zm_scanner_format_mac(const uint8_t mac[6], char out[18]);

#ifdef __cplusplus
}
#endif
