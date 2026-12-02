#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(ZM_SENSOR_SHARED)
  #ifdef ZM_SENSOR_EXPORTS
    #define ZM_SENSOR_API __declspec(dllexport)
  #else
    #define ZM_SENSOR_API __declspec(dllimport)
  #endif
#elif defined(__GNUC__) && __GNUC__ >= 4
  #define ZM_SENSOR_API __attribute__((visibility("default")))
#else
  #define ZM_SENSOR_API
#endif

/** Semantic API version packed as 0xMMmmpp (v1.0.0 = 0x010000). */
#define ZM_SENSOR_API_VERSION 0x010000u

/** Supported ZenMeasure (ZM) sensor models. */
typedef enum {
    ZM_MODEL_UNKNOWN  = 0,
    ZM_MODEL_MOT_U202 = 1, /**< Unicorn Pro2 (temperature + battery) */
    ZM_MODEL_MHO_C122 = 2, /**< Mini6toB (temperature + humidity + battery) */
} zm_sensor_model_t;

/** Bitmask flags for zm_sensor_reading_t.valid_mask. */
enum {
    ZM_SENSOR_HAS_TEMPERATURE = 1u << 0,
    ZM_SENSOR_HAS_HUMIDITY    = 1u << 1,
    ZM_SENSOR_HAS_BATTERY_PCT = 1u << 2,
    ZM_SENSOR_HAS_BATTERY_MV  = 1u << 3, /**< Reserved for future models */
};

/**
 * Fixed-layout, naturally aligned sensor reading (16 bytes, no floating-point ABI).
 * Always check valid_mask before using a field.
 */
typedef struct {
    uint32_t valid_mask;        /**< Bitmask of ZM_SENSOR_HAS_* flags */
    uint16_t model;             /**< zm_sensor_model_t value */
    int16_t  temperature_centi; /**< 0.01 deg C (e.g. 2350 = 23.50 C, -500 = -5.00 C) */
    uint16_t humidity_centi;    /**< 0.01 %RH   (e.g. 5200 = 52.00 %RH, range 0..10000) */
    uint16_t battery_mv;        /**< Reserved for future models reporting millivolts */
    uint8_t  battery_pct;       /**< Battery percentage (0..100) */
    uint8_t  reserved[3];       /**< Zero-filled; reserved for future ABI extensions */
} zm_sensor_reading_t;

/**
 * Caller-allocated opaque decoder context (256 bytes, 8-byte aligned).
 * Zero heap allocation. Safe across threads if each thread uses its own instance.
 */
typedef struct {
    uint64_t opaque[32];
} zm_sensor_decoder_t;

/** Return ZM_SENSOR_API_VERSION compiled into the library. */
ZM_SENSOR_API uint32_t zm_sensor_api_version(void);

/** Return a stable ASCII model string (e.g. "MOT-U202", "MHO-C122", "UNKNOWN"). */
ZM_SENSOR_API const char *zm_sensor_model_name(uint16_t model);

/**
 * Parse a single raw BLE advertising payload (AD structures).
 * Returns true and fills *out when a supported sensor packet is decoded.
 */
ZM_SENSOR_API bool zm_sensor_parse_adv(
    const uint8_t *ad_data,
    size_t ad_len,
    zm_sensor_reading_t *out
);

/** Initialize or reset a caller-allocated decoder context. */
ZM_SENSOR_API void zm_sensor_decoder_init(zm_sensor_decoder_t *ctx);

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
ZM_SENSOR_API bool zm_sensor_decoder_feed(
    zm_sensor_decoder_t *ctx,
    const uint8_t addr7[7],
    const uint8_t *ad_data,
    size_t ad_len,
    uint64_t now_ms,
    zm_sensor_reading_t *out
);

#ifdef __cplusplus
}
#endif
