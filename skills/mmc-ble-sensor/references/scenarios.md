<p align="right"><a href="scenarios.zh_CN.md">简体中文</a> · <strong>English</strong></p>

# Reusable Scenario Architecture Patterns

> **Scope note**: The API calls below (`mmc_scanner_*`, `cfg.allowlist`, `valid_mask`) use **ESP-IDF / AI Passport** examples; however, the core scenario patterns A–D — stale-reading expiry fallback, threshold hysteresis/debouncing, and model/humidity nullability checks (`MOT-U202` has no humidity) — apply equally to ARM MCUs, Python, Android, and iOS.

## Pattern A: Nearest single sensor (zero-setup desk companion)
- Configure `allowlist_count = 0`, `min_rssi = -75` (desk proximity).
- Keep one `latest_sample` struct + `updated_ms`.
- If `now_ms - updated_ms > expiry_ms` (e.g. 30 min), display `--.- °C` and a "signal lost" indicator instead of stale values.

## Pattern B: Multi-room / multi-sensor monitor (up to 8 sensors)
- Bind sensors by MAC using `cfg.allowlist` (or run a short "Discover & Bind" setup screen that lists nearby `mmc_scanner_sample_t` devices with MAC + RSSI + model and saves chosen MACs to NVS).
- Maintain a fixed array `room_slot_t rooms[8]` indexed by MAC; UP/DOWN buttons cycle rooms, OK toggles summary/detail view.
- Surface global alerts on any page if **any** room exceeds threshold or drops below `battery_pct <= 15`.

## Pattern C: Power-saving interval scan (wearable / portable)
- Start a bounded scan window via `mmc_scanner_start(30000)` every 5 minutes.
- As soon as a valid sample arrives from the target sensor, immediately call `mmc_scanner_stop()` to save radio power.
- If the 30 s window finishes without a sample, keep previous reading until `expiry_ms` elapses and retry next cycle.

## Pattern D: Threshold alarm with hysteresis (dry box / cold chain / nursery)
- Never trigger/clear alarms at the exact same threshold (sensor jitter causes rapid beeping).
- Example hysteresis: trigger high-humidity alert at `>= 65.0%` (`6500`), clear only when `<= 62.0%` (`6200`).
- Trigger low-battery badge at `<= 15%`, clear at `>= 20%`.
- Always check `valid_mask & MMC_SENSOR_HAS_HUMIDITY` so `MOT-U202` (temperature-only) skips humidity alarms cleanly.
