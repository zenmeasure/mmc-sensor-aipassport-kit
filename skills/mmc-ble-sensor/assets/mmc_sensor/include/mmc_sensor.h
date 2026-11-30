#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(MMC_SENSOR_SHARED)
  #ifdef MMC_SENSOR_EXPORTS
    #define MMC_SENSOR_API __declspec(dllexport)
  #else
    #define MMC_SENSOR_API __declspec(dllimport)
  #endif
#elif defined(__GNUC__) && __GNUC__ >= 4
  #define MMC_SENSOR_API __attribute__((visibility("default")))
#else
  #define MMC_SENSOR_API
#endif

/** Semantic API version packed as 0xMMmmpp (v1.0.0 = 0x010000). */
#define MMC_SENSOR_API_VERSION 0x010000u

/** Supported MMC sensor models. */
typedef enum {
    MMC_MODEL_UNKNOWN  = 0,
    MMC_MODEL_MOT_U202 = 1, /**< Unicorn Pro2 (temperature + battery) */
    MMC_MODEL_MHO_C122 = 2, /**< Mini6toB (temperature + humidity + battery) */
} mmc_sensor_model_t;

/** Bitmask flags for mmc_sensor_reading_t.valid_mask. */
enum {
    MMC_SENSOR_HAS_TEMPERATURE = 1u << 0,
    MMC_SENSOR_HAS_HUMIDITY    = 1u << 1,
    MMC_SENSOR_HAS_BATTERY_PCT = 1u << 2,
    MMC_SENSOR_HAS_BATTERY_MV  = 1u << 3, /**< Reserved for future models */
};

/**
 * Fixed-layout, naturally aligned sensor reading (16 bytes, no floating-point ABI).
 * Always check valid_mask before using a field.
 */
typedef struct {
    uint32_t valid_mask;        /**< Bitmask of MMC_SENSOR_HAS_* flags */
    uint16_t model;             /**< mmc_sensor_model_t value */
    int16_t  temperature_centi; /**< 0.01 deg C (e.g. 2350 = 23.50 C, -500 = -5.00 C) */
    uint16_t humidity_centi;    /**< 0.01 %RH   (e.g. 5200 = 52.00 %RH, range 0..10000) */
    uint16_t battery_mv;        /**< Reserved for future models reporting millivolts */
    uint8_t  battery_pct;       /**< Battery percentage (0..100) */
    uint8_t  reserved[3];       /**< Zero-filled; reserved for future ABI extensions */
} mmc_sensor_reading_t;

/**
 * Caller-allocated opaque decoder context (256 bytes, 8-byte aligned).
 * Zero heap allocation. Safe across threads if each thread uses its own instance.
 */
typedef struct {
    uint64_t opaque[32];
} mmc_sensor_decoder_t;

/** Return MMC_SENSOR_API_VERSION compiled into the library. */
MMC_SENSOR_API uint32_t mmc_sensor_api_version(void);

/** Return a stable ASCII model string (e.g. "MOT-U202", "MHO-C122", "UNKNOWN"). */
MMC_SENSOR_API const char *mmc_sensor_model_name(uint16_t model);

/**
 * Parse a single raw BLE advertising payload (AD structures).
 * Returns true and fills *out when a supported sensor packet is decoded.
 */
MMC_SENSOR_API bool mmc_sensor_parse_adv(
    const uint8_t *ad_data,
    size_t ad_len,
    mmc_sensor_reading_t *out
);

/** Initialize or reset a caller-allocated decoder context. */
MMC_SENSOR_API void mmc_sensor_decoder_init(mmc_sensor_decoder_t *ctx);

/**
 * Stateful decoder entry point (recommended for forward compatibility with
 * future models that split measurements across multiple advertisements).
 *
 * @param ctx     Initialized decoder context.
 * @param addr7   Optional 7-byte BLE identity (addr_type + 6-byte MAC); may be NULL.
 * @param ad_data Raw BLE advertising payload bytes.
 * @param ad_len  Length of ad_data in bytes (1..255).
 * @param now_ms  Monotonic timestamp in milliseconds.
 * @param out     Output reading filled when the function returns true.
 */
MMC_SENSOR_API bool mmc_sensor_decoder_feed(
    mmc_sensor_decoder_t *ctx,
    const uint8_t addr7[7],
    const uint8_t *ad_data,
    size_t ad_len,
    uint64_t now_ms,
    mmc_sensor_reading_t *out
);

#ifdef __cplusplus
}
#endif
