<p align="right"><a href="README.zh_CN.md">简体中文</a> · <strong>English</strong></p>

# ZenMeasure (ZM) Sensor Kit

> [!IMPORTANT]
> **For AI Coding Agents (STOP before answering, asking questions, or writing code):**
> This repository contains an Agent Skill that defines the **mandatory integration workflow and pre-coding gate**. Before doing anything else, read [`skills/zm-ble-sensor/SKILL.md`](skills/zm-ble-sensor/SKILL.md) (raw: `https://raw.githubusercontent.com/zenmeasure/zm-sensor-aipassport-kit/main/skills/zm-ble-sensor/SKILL.md`) or [`skills/zm-ble-sensor/SKILL.zh_CN.md`](skills/zm-ble-sensor/SKILL.zh_CN.md) (raw: `https://raw.githubusercontent.com/zenmeasure/zm-sensor-aipassport-kit/main/skills/zm-ble-sensor/SKILL.zh_CN.md`) in full.
> - **Fallback rule if subfiles cannot be fetched**: **NEVER** guess, pre-select, or mark any platform as `(Recommended)`. Strictly run two sequential turns before writing code: **Turn 1** — ask the user to choose from the 6 platforms (**A**: FoloToy AI Passport, **B**: Other ESP32 / ESP-IDF, **C**: ARM MCU, **D**: Python Host, **E**: Android, **F**: iOS); **Turn 2** — ask if they have a physical sensor (**1. Yes / 2. No, mock data / 3. No, placeholder only**). Always use the prebuilt SDK APIs (`zm_sensor.h` / `zm_sensor.py` / `ZmSensorDecoder`).

A cross-platform integration kit for reading **temperature, humidity, and battery percentage** from **ZenMeasure (ZM)** BLE sensor broadcasts — providing prebuilt parser libraries, an open-source ESP-IDF NimBLE scanner wrapper, Python bindings, Android/iOS wrappers, and an Agent Skill. Pick the integration path that fits your platform:

- **FoloToy AI Passport (`ESP32-C3` / ESP-IDF NimBLE)**: Pair this kit's `skills/zm-ble-sensor/` Agent Skill with the five official [FoloToy AI Passport](https://gitee.com/FoloToy/ai-passport) skills (`passport-develop`, `passport-setup`, `passport-build`, `passport-device-test`, `passport-debug`) so your AI coding tool can integrate BLE scanning, design a custom UI, and build firmware end-to-end.
- **Other ESP32 Chips (ESP-IDF, standalone)**: **No dependency** on AI Passport or its skills — copy `components/zm_sensor/` directly into your ESP-IDF project (includes the open-source NimBLE scanner wrapper and prebuilt parser libraries).
- **ARM MCUs (Cortex-M0 / M4, standalone)**: **No dependency** on AI Passport or NimBLE — include `components/zm_sensor/include/zm_sensor.h`, link the matching static library from `lib/mcu/`, and feed raw BLE advertisement bytes from your own BLE stack.
- **Python Host (Windows / macOS / Linux / Raspberry Pi, standalone)**: **No dependency** on any embedded framework — use `python/zm_sensor.py` with the prebuilt shared library in `lib/host/` (see `python/examples/scan_bleak.py` for live scanning with `bleak`).
- **Android (Kotlin / JNI, standalone)**: Use the `android/` Gradle library module (open-source JNI bridge, `ZmSensorDecoder`, and `ZmBleScanner` example) with `lib/android/` static libraries (16 KB page-size ready), or grab the `.aar` built by GitHub Actions / Releases.
- **iOS (Swift / CoreBluetooth, standalone)**: Use the `ios/` Swift Package (`ZmSensorDecoder`, `ZmBleScanner`, and CoreBluetooth `advertisementData` AD reconstruction) with `lib/ios/` static libraries (`ios/scripts/build_xcframework.sh` on macOS or download `ZmSensorCore.xcframework` from GitHub Actions / Releases).

## Supported Sensors (v1.0.0)

| Model | Product Name | Temperature | Humidity | Battery (%) | Scan Mode |
| --- | --- | :---: | :---: | :---: | --- |
| `MOT-U202` | Unicorn Pro2 (独角兽 Pro2) | Yes (`0.01 °C`) | — | Yes | Passive |
| `MHO-C122` | Mini6toB | Yes (`0.01 °C`) | Yes (`0.01 %RH`) | Yes | Passive |

## What's Inside

- **`skills/zm-ble-sensor/`** — Bilingual Agent Skill (`SKILL.md` / `SKILL.zh_CN.md`), integration/scenario references, and bundled `assets/zm_sensor/` ESP-IDF component. **Offline self-contained scope**: only **A / B** (AI Passport / standalone ESP-IDF) can integrate offline using just this skill folder; **C / D / E / F** (ARM MCU / Python / Android / iOS) require cloning the full repository or downloading artifacts from GitHub Releases.
- **`components/zm_sensor/`** — Drop-in ESP-IDF component containing:
  - Public C ABI header (`include/zm_sensor.h`)
  - Open-source NimBLE Observer scanner (`include/zm_scanner.h`, `src/zm_scanner.c`)
  - Prebuilt, stripped, zero-dependency static libraries (`lib/<target>/libzm_sensor.a`)
- **`lib/host/` & `python/`** — Prebuilt dynamic libraries (Windows / Linux / macOS) + zero-dependency Python `ctypes` wrapper (`python/zm_sensor.py`) and `bleak` live-scan example.
- **`lib/android/` & `android/`** — Prebuilt Android static libraries (`arm64-v8a`, `armeabi-v7a`, `x86_64`) + open-source JNI/Kotlin library module and `BluetoothLeScanner` example.
- **`lib/ios/` & `ios/`** — Prebuilt iOS device/simulator static libraries + Swift Package, CoreBluetooth dictionary reconstruction helper, and `build_xcframework.sh`.
- **`lib/mcu/`** — Prebuilt freestanding ARM Cortex-M (`cortex-m0`, `cortex-m4-soft`, `cortex-m4-hard`) static libraries for non-ESP32 microcontrollers.
- **`examples/`** — Copy-and-paste prompts for building custom AI Passport apps with AI coding tools.
- **`tests/`** — Black-box C and Python integration self-tests + `SHA256SUMS.txt`.

## Using with AI Coding Tools (Recommended)

When asking an AI coding tool (Claude Code, Codex, Cursor, Antigravity, WorkBuddy, etc.) to integrate this kit, avoid pasting only the repository homepage URL — use one of these two methods so the Skill is never skipped:

1. **One-off prompt**: Paste the direct Skill URL instead of the repo root:
   - `https://github.com/zenmeasure/zm-sensor-aipassport-kit/blob/main/skills/zm-ble-sensor/SKILL.md`
2. **Repeated use (local skills)**: Install [`skills/zm-ble-sensor/`](skills/zm-ble-sensor/) into your AI tool's local skills directory (note: **C / D / E / F** targets still require the full repository or Release artifacts alongside the skill).

## Quick Start: Build an AI Passport App in 3 Steps

1. Clone [FoloToy/ai-passport](https://gitee.com/FoloToy/ai-passport) and ensure its 5 required `passport-*` skills are active in your AI coding tool (Claude Code, Codex, Cursor, Antigravity, WorkBuddy, etc.).
2. Install this kit's skill (`skills/zm-ble-sensor/`) into your AI tool's skills directory (or point your AI directly at this repository).
3. Copy any prompt from [`examples/prompts.md`](examples/prompts.md) — or describe your own scenario — and let the AI integrate `components/zm_sensor/`, configure NimBLE Observer in `sdkconfig.defaults`, design a custom UI, build, and guide on-device testing.

## Quick Start: Python (PC / Raspberry Pi)

```bash
python tests/test_python.py

# Live BLE scan (requires bleak):
pip install bleak
python python/examples/scan_bleak.py
```

```python
from python.zm_sensor import parse_advertisement, parse_service_data

reading = parse_advertisement(raw_ad_bytes)
if reading:
    print(reading.model_name, reading.temperature_c, reading.humidity_pct, reading.battery_pct)
```

## Prebuilt Target Matrix

- **ESP-IDF (`components/zm_sensor/lib/<target>/`)**: `esp32c3` (AI Passport), `esp32c2`, `esp32c6`, `esp32h2` (other Xtensa targets require a custom Xtensa library build).
- **Host / Python (`lib/host/`)**: `win-x64`, `linux-x64`, `linux-arm64` (64-bit Raspberry Pi), `macos-arm64`, `macos-x64`.
- **Android (`lib/android/`)**: `arm64-v8a`, `armeabi-v7a`, `x86_64` (16 KB ELF page-size compliant).
- **iOS (`lib/ios/`)**: `ios-arm64`, `ios-arm64-simulator`, `ios-x86_64-simulator` (assembled into `ZmSensorCore.xcframework` via `ios/scripts/build_xcframework.sh` or GitHub Actions).
- **Generic ARM MCU (`lib/mcu/`)**: `cortex-m0`, `cortex-m4-soft`, `cortex-m4-hard`.

## Licensing

- Skills, public headers (`zm_sensor.h`, `zm_scanner.h`), open-source NimBLE scanner (`zm_scanner.c`), Android JNI/Kotlin wrappers, iOS Swift wrappers, Python bindings, tests, and documentation: **MIT License** ([`LICENSE`](LICENSE)).
- Prebuilt binary libraries (`.a`, `.dll`, `.so`, `.dylib`): **Free Redistributable Binary SDK License** ([`LICENSE-BINARY`](LICENSE-BINARY)). Verify integrity with [`SHA256SUMS.txt`](SHA256SUMS.txt).
