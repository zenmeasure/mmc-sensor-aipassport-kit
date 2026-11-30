---
name: mmc-ble-sensor
description: Integrate MMC BLE environmental sensors (MOT-U202 Unicorn Pro2 and MHO-C122 Mini6toB) into a FoloToy AI Passport (ESP32-C3 / ESP-IDF NimBLE) firmware application or Python/C host tool using the prebuilt mmc_sensor SDK. Use when reading temperature, humidity, or battery percentage from MMC sensor broadcasts. Complements passport-develop without replacing AI Passport repository rules.
---

<p align="right"><a href="SKILL.zh_CN.md">简体中文</a> · <strong>English</strong></p>

# Integrate MMC BLE Sensors on AI Passport

Use this skill alongside the five core FoloToy AI Passport skills (`passport-develop`, `passport-setup`, `passport-build`, `passport-device-test`, `passport-debug`). Do not override `AGENTS.md` or replace AI Passport's build, flashing, UI redesign, or validation rules.

## Supported sensors (SDK v1.0.0)

| Model | Name | Fields (`valid_mask`) | Scan mode |
| --- | --- | --- | --- |
| `MOT-U202` | Unicorn Pro2 | Temperature (`0.01 °C`), Battery (`%`) | Passive scan |
| `MHO-C122` | Mini6toB | Temperature (`0.01 °C`), Humidity (`0.01 %RH`), Battery (`%`) | Passive scan |

Always inspect `reading.valid_mask` (`MMC_SENSOR_HAS_TEMPERATURE`, `MMC_SENSOR_HAS_HUMIDITY`, `MMC_SENSOR_HAS_BATTERY_PCT`) before displaying or formatting any field. Never assume humidity is present for `MOT-U202`.

## Integration workflow

1. **Clarify scenario parameters** (only ask if missing from the user request; state defaults otherwise):
   - Target sensor selection: nearest sensor by RSSI threshold (default `-85 dBm`), single bound MAC, or multi-device room list (up to 8 bound MACs).
   - Model scope: accept both `MOT-U202` and `MHO-C122` (default) or filter to one model.
   - Scan schedule: **power-saving interval scan** (e.g. scan up to 30–60 s every 5 min, stop once updated) vs **continuous live scan** (for desktop dashboards / live alarms).
   - Data freshness & alerts: reading expiry timeout (default 30 min), temperature/humidity alarm thresholds, and low-battery warning threshold (default `<= 15%`).

2. **Add the prebuilt `mmc_sensor` ESP-IDF component**:
   - This skill is **self-contained**: copy `assets/mmc_sensor/` directly from this skill's directory into the target firmware's `components/mmc_sensor/` (or from `mmc-sensor-aipassport-kit/components/mmc_sensor/` if working from a full kit checkout).
   - Never hand-write or reverse-engineer raw BLE byte offsets. Always call the public API in `mmc_sensor.h` (`mmc_sensor_decoder_init`, `mmc_sensor_decoder_feed`, `mmc_sensor_model_name`) or the open-source NimBLE wrapper in `mmc_scanner.h`.
   - Keep `components/mmc_sensor/lib/${IDF_TARGET}/libmmc_sensor.a` intact; `CMakeLists.txt` selects the chip library automatically.

3. **Configure `sdkconfig.defaults` for NimBLE Observer (critical for ESP32-C3 no-PSRAM)**:
   - Upstream AI Passport `main` defaults to BLE advertising only and does **not** enable scanning.
   - Ensure `sdkconfig.defaults` contains:
     ```ini
     CONFIG_BT_ENABLED=y
     CONFIG_BT_NIMBLE_ENABLED=y
     CONFIG_BT_NIMBLE_ROLE_OBSERVER=y
     CONFIG_BT_NIMBLE_ROLE_CENTRAL=n
     CONFIG_BT_NIMBLE_ROLE_PERIPHERAL=n
     CONFIG_BT_NIMBLE_ROLE_BROADCASTER=n
     CONFIG_BT_NIMBLE_SM_LEGACY=n
     CONFIG_BT_NIMBLE_SM_SC=n
     CONFIG_BT_NIMBLE_NVS_PERSIST=n
     ```
   - Read `references/integration-guide.md` before combining BLE scanning with Wi-Fi or deep sleep on no-PSRAM boards.

4. **Enforce thread safety and AI Passport boundaries**:
   - Never call LVGL APIs, NVS writes, audio playback, or blocking operations inside a NimBLE GAP callback.
   - Use `mmc_scanner_pop(&sample, 0)` from an LVGL timer or application worker task (holding `bsp_lvgl_lock()` whenever updating LVGL outside the LVGL task).
   - Keep application logic (threshold checks, freshness expiry, multi-sensor state, alert hysteresis) in pure C modules under `main/` with host unit tests.
   - Design an original application UI per AI Passport's mandatory UI redesign rule; do not reuse the baseline `demo_*.c` menu or visual shell.

5. **Validate cleanly**:
   - Verify the prebuilt host library / black-box test vectors (`tests/test_blackbox.c` or `tests/test_python.py` for host tools) and your application's pure logic host tests.
   - Run AI Passport's validation gate (`./tools/validate.sh --static` and `./tools/validate.sh --firmware`).
   - Report `Build`, `Host tests`, `Device tests`, and `Unverified` separately, and ask for explicit user approval before flashing.

## Reference documents

- `references/integration-guide.md` — `sdkconfig.defaults`, ESP32-C3 RAM budgeting, BLE + Wi-Fi time-slicing, and LVGL integration details.
- `references/scenarios.md` — Reusable patterns for single-sensor, multi-room dashboards, threshold alarms, and power-saving interval scans.
