/*
 * Open-source black-box integration test for prebuilt libmmc_sensor.
 * Verifies ABI version, model names, valid/invalid samples, and struct layout
 * without exposing protocol internals.
 */
#include "mmc_sensor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            exit(1);                                                             \
        }                                                                        \
    } while (0)

int main(void)
{
    CHECK(mmc_sensor_api_version() == MMC_SENSOR_API_VERSION);
    CHECK(sizeof(mmc_sensor_reading_t) == 16u);
    CHECK(strcmp(mmc_sensor_model_name(MMC_MODEL_MOT_U202), "MOT-U202") == 0);
    CHECK(strcmp(mmc_sensor_model_name(MMC_MODEL_MHO_C122), "MHO-C122") == 0);

    mmc_sensor_decoder_t dec;
    mmc_sensor_decoder_init(&dec);
    mmc_sensor_reading_t r;

    /* Sample 1: MOT-U202 (Unicorn Pro2) desensitized capture -> 17.62 C, 100% battery. */
    const uint8_t sample_u202[31] = {
        0x02, 0x01, 0x06, 0x03, 0x02, 0x09, 0x18, 0x17,
        0x16, 0xC4, 0xC1, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x01, 0xEE, 0x0B, 0xE2, 0x06, 0x00, 0x00, 0x00,
        0x00, 0x03, 0x64, 0xE2, 0x06, 0xA0, 0x00
    };
    CHECK(mmc_sensor_decoder_feed(&dec, NULL, sample_u202, sizeof(sample_u202), 1000, &r));
    CHECK(r.model == MMC_MODEL_MOT_U202);
    CHECK((r.valid_mask & MMC_SENSOR_HAS_TEMPERATURE) != 0);
    CHECK((r.valid_mask & MMC_SENSOR_HAS_HUMIDITY) == 0);
    CHECK((r.valid_mask & MMC_SENSOR_HAS_BATTERY_PCT) != 0);
    CHECK(r.temperature_centi == 1762);
    CHECK(r.battery_pct == 100);

    /* Sample 2: MHO-C122 (Mini6toB) desensitized capture -> 19.90 C, 25.00% RH, 100% battery. */
    const uint8_t sample_c122[26] = {
        0x02, 0x01, 0x06, 0x04, 0x08, 0x4D, 0x4D, 0x43,
        0x11, 0x16, 0xFE, 0x95, 0xFF, 0xFF, 0x46, 0x14,
        0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0xC7, 0x00,
        0x19, 0x64
    };
    CHECK(mmc_sensor_parse_adv(sample_c122, sizeof(sample_c122), &r));
    CHECK(r.model == MMC_MODEL_MHO_C122);
    CHECK((r.valid_mask & MMC_SENSOR_HAS_TEMPERATURE) != 0);
    CHECK((r.valid_mask & MMC_SENSOR_HAS_HUMIDITY) != 0);
    CHECK((r.valid_mask & MMC_SENSOR_HAS_BATTERY_PCT) != 0);
    CHECK(r.temperature_centi == 1990);
    CHECK(r.humidity_centi == 2500);
    CHECK(r.battery_pct == 100);

    /* Sample 3: Unrelated BLE advertisement must return false cleanly. */
    const uint8_t unrelated[10] = { 0x02, 0x01, 0x06, 0x06, 0x09, 'O', 'T', 'H', 'E', 'R' };
    CHECK(!mmc_sensor_parse_adv(unrelated, sizeof(unrelated), &r));

    printf("mmc_sensor C black-box test: PASS\n");
    return 0;
}
