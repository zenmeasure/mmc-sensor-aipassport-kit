---
name: mmc-ble-sensor
description: Integrate MMC BLE environmental sensors (MOT-U202 Unicorn Pro2 and MHO-C122 Mini6toB) into FoloToy AI Passport (ESP32-C3 / ESP-IDF NimBLE), standalone ESP32 (ESP-IDF), ARM MCUs (Cortex-M0/M4), Python hosts, Android (Kotlin/JNI), or iOS (Swift/CoreBluetooth) using the prebuilt mmc_sensor SDK. Complements passport-develop when targeting AI Passport; standalone for all other platforms.
---

<p align="right"><a href="SKILL.zh_CN.md">简体中文</a> · <strong>English</strong></p>

# Integrate MMC BLE Environmental Sensors

This skill covers six integration targets: **FoloToy AI Passport**, **other ESP32 chips (ESP-IDF)**, **ARM MCUs (Cortex-M0 / M4)**, **Python hosts**, **Android**, and **iOS**. The supported sensor table and field-validity rules below apply to **all platforms**; follow Workflow A, B, C, D, E, or F based on your target platform.

> **Offline self-contained scope**: Only **A / B** (AI Passport / standalone ESP-IDF) can integrate offline using just `skills/mmc-ble-sensor/` (`assets/mmc_sensor/` bundles the ESP-IDF component). Targets **C / D / E / F** require the full `mmc-sensor-aipassport-kit` repository or prebuilt artifacts from GitHub Releases.

## Supported sensors (SDK v1.0.0 — all platforms)

| Model | Name | Fields (`valid_mask` / non-`None`) | Scan mode |
| --- | --- | --- | --- |
| `MOT-U202` | Unicorn Pro2 | Temperature (`0.01 °C`), Battery (`%`) | Passive scan |
| `MHO-C122` | Mini6toB | Temperature (`0.01 °C`), Humidity (`0.01 %RH`), Battery (`%`) | Passive scan |

Cross-platform rules:
- **Never hand-write or reverse-engineer raw BLE byte offsets**; always call the public API (`mmc_sensor.h` / `mmc_scanner.h` in C, `python/mmc_sensor.py` in Python, `MmcSensorDecoder` in Android/iOS).
- Always check field validity before displaying or formatting any value: inspect `reading.valid_mask` (`MMC_SENSOR_HAS_TEMPERATURE`, `MMC_SENSOR_HAS_HUMIDITY`, `MMC_SENSOR_HAS_BATTERY_PCT`) in C, or check non-`None`/`null`/`nil` in Python/Kotlin/Swift. Never assume humidity is present for `MOT-U202`.

## Mandatory two-step pre-coding gate (platform first, hardware second)

**Hard rule: Before both steps below are confirmed, NEVER write application code, create project files, or assume the user has a physical sensor.**

### Step 1: Confirm target platform (A–F, ask this first)

- **If clear from workspace/message**, lock the platform and proceed immediately to **Step 2** (`FoloToy/ai-passport` -> **A**, standalone ESP-IDF -> **B**, ARM MCU -> **C**, Python on PC/Raspberry Pi -> **D**, Android Gradle -> **E**, iOS Xcode/Swift -> **F**).
- **If ambiguous, ask ONLY for the platform (A–F) in this turn** (do not bundle Step 2 into the same turn):
  - **A**: FoloToy AI Passport firmware (`ESP32-C3` / ESP-IDF NimBLE)
  - **B**: Other ESP32 chips (ESP-IDF, standalone)
  - **C**: ARM MCUs (Cortex-M0 / M4, standalone)
  - **D**: Python Host (Windows / macOS / Linux / Raspberry Pi, standalone)
  - **E**: Android App (Kotlin / JNI, standalone)
  - **F**: iOS App (Swift / CoreBluetooth, standalone)

### Step 2: Confirm hardware & mock mode (mandatory after platform is known, before coding)

Once the platform is chosen, if the user has not explicitly stated whether they have physical hardware (or requested mock/placeholder), **you MUST ask the 3 options below in a dedicated turn before writing any code — NEVER skip this step and NEVER assume "Yes, physical sensor"**:

> **Do you have a physical MMC sensor (`MOT-U202` / `MHO-C122`) on hand?**
> 1. **Yes**: Connect to live BLE directly
> 2. **No, use mock data**: Preview UI/alerts with simulated data (labeled `DEMO`, switchable later)
> 3. **No, placeholder only**: No mock data; show `--.- °C` / waiting placeholder

Rules:
- Skip Step 2 only if the user already stated hardware availability or requested mock/placeholder mode.
- Implement mock data **only** when the user selects **2**: generate standard readings (`mmc_scanner_sample_t` / `mmc_sensor_reading_t` / `MmcReading`) strictly in the **app layer** (e.g. `main/` data source adapter or Python `--mock` flag) matching model capabilities (`MOT-U202` has no humidity) — **never modify the prebuilt SDK**.
- Always display a visible `SIMULATED` / `DEMO` label in UI and logs, and **never auto-fallback to mock data when live scanning finds no sensor**.

## Workflow A: FoloToy AI Passport Firmware (`ESP32-C3` / ESP-IDF NimBLE)

> Use alongside the five core FoloToy AI Passport skills (`passport-develop`, `passport-setup`, `passport-build`, `passport-device-test`, `passport-debug`). Do not override `AGENTS.md` or replace AI Passport's build, flashing, UI redesign, or validation rules.

1. **Clarify scenario parameters** (only ask if missing from the user request; state defaults otherwise):
   - Target sensor selection: nearest sensor by RSSI threshold (default `-85 dBm`), single bound MAC, or multi-device room list (up to 8 bound MACs).
   - Model scope: accept both `MOT-U202` and `MHO-C122` (default) or filter to one model.
   - Scan schedule: **power-saving interval scan** (e.g. scan up to 30–60 s every 5 min, stop once updated) vs **continuous live scan** (for desktop dashboards / live alarms).
   - Data freshness & alerts: reading expiry timeout (default 30 min), temperature/humidity alarm thresholds, and low-battery warning threshold (default `<= 15%`).

2. **Add the prebuilt `mmc_sensor` ESP-IDF component**:
   - This skill is **self-contained**: copy `assets/mmc_sensor/` directly from this skill's directory into the target firmware's `components/mmc_sensor/` (or from `mmc-sensor-aipassport-kit/components/mmc_sensor/` if working from a full kit checkout).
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
   - Run your application's pure logic host tests (and optionally `tests/test_blackbox.c` if a full kit checkout is present).
   - Run AI Passport's validation gate (`./tools/validate.sh --static` and `./tools/validate.sh --firmware`).
   - Report `Build`, `Host tests`, `Device tests`, and `Unverified` separately, and ask for explicit user approval before flashing.

## Workflow B: Other ESP32 Chips (ESP-IDF, Standalone)

> **No dependency** on `FoloToy/ai-passport` or the 5 `passport-*` skills. Do not apply AI Passport-only conventions such as `bsp_lvgl_lock()`, `AGENTS.md`, or `./tools/validate.sh`.

1. **Add the component and verify target support**:
   - Copy `assets/mmc_sensor/` from this skill (or `components/mmc_sensor/` from the full repository) into your ESP-IDF project's `components/mmc_sensor/`.
   - Confirm `components/mmc_sensor/lib/${IDF_TARGET}/libmmc_sensor.a` exists (prebuilt targets are `esp32c3`, `esp32c2`, `esp32c6`, and `esp32h2`; other Xtensa chips require a custom library build with Xtensa toolchain support).

2. **Enable NimBLE Observer**:
   - Enable `CONFIG_BT_ENABLED=y`, `CONFIG_BT_NIMBLE_ENABLED=y`, and `CONFIG_BT_NIMBLE_ROLE_OBSERVER=y` in `sdkconfig.defaults` or `idf.py menuconfig` (on no-PSRAM chips, also disable unused BLE roles as in Workflow A to save SRAM).
   - On chips without BLE hardware (receiving raw AD bytes over UART/Wi-Fi), skip NimBLE and call `mmc_sensor.h` directly.

3. **Scan and consume samples safely**:
   - Use `mmc_scanner_default_config()`, `mmc_scanner_init()`, and `mmc_scanner_start()` for passive scanning, then drain decoded samples via `mmc_scanner_pop()` in an application FreeRTOS task.
   - Avoid blocking calls, Flash/NVS writes, or UI calls inside NimBLE GAP callbacks. For BLE + Wi-Fi coexistence on constrained chips, see `references/integration-guide.md`.

4. **Build and test**:
   - Build with `idf.py build` and run your project's unit/device tests.

## Workflow C: ARM MCUs (Cortex-M0 / M4, Standalone)

> **No dependency** on AI Passport, ESP-IDF, or NimBLE.

1. **Obtain the public header and architecture static library**:
   - `skills/mmc-ble-sensor/assets/` bundles only the ESP-IDF component; ARM projects require files from the full repository (`https://github.com/zenmeasure/mmc-sensor-aipassport-kit`):
     - Public header: `components/mmc_sensor/include/mmc_sensor.h`
     - Prebuilt static library: `lib/mcu/<cortex-m0|cortex-m4-soft|cortex-m4-hard>/libmmc_sensor.a` (choose according to core and FPU ABI).

2. **Link the zero-dependency static library**:
   - `libmmc_sensor.a` is freestanding (no FreeRTOS, `malloc`, `printf`, or floating-point runtime required); add it directly to your ARM-GCC, CMake, Makefile, or IDE linker configuration.

3. **Connect your MCU's BLE stack**:
   - Run passive BLE scanning with your chip vendor's BLE stack, initialize `mmc_sensor_decoder_t` via `mmc_sensor_decoder_init()`, and pass raw AD bytes (plus optional 7-byte address and millisecond timestamp) to `mmc_sensor_decoder_feed()` (or call stateless `mmc_sensor_parse_adv()`).

4. **Verify**:
   - Inspect `reading.valid_mask` before using each field, and validate linkage/decoding against the test vectors in `tests/test_blackbox.c` (when adapting `tests/test_blackbox.c` to a bare-metal firmware project, remove or retarget `<stdio.h>`, `printf`/`fprintf`, and `exit` to your UART/RTT logger).

## Workflow D: Python Host (Windows / macOS / Linux / Raspberry Pi, Standalone)

> Runs completely standalone — **no dependency** on ESP-IDF, `FoloToy/ai-passport`, or any `passport-*` skills.

1. **Check and guide Python installation**:
   - First check whether **64-bit Python 3.10+** is installed (`python --version` or `python3 --version`, and verify bitness via `python -c "import struct; print(struct.calcsize('P')*8)"`; Windows requires 64-bit Python to load `win-x64/mmc_sensor.dll`, and Raspberry Pi must run a **64-bit OS (`aarch64`)** to match `lib/host/linux-arm64/libmmc_sensor.so`).
   - If Python is missing or too old, explain why it is needed and, **with user approval**, guide installation by OS:
     - **Windows**: `winget install -e --id Python.Python.3.12` (or download from https://www.python.org/downloads/ and check `Add python.exe to PATH`).
     - **macOS**: `brew install python@3.12` (or the official macOS installer).
     - **Linux / Raspberry Pi (64-bit `aarch64`)**: `sudo apt update && sudo apt install -y python3 python3-venv python3-pip`.

2. **Set up a virtual environment and optional BLE scanner dependency**:
   - Recommend creating an isolated virtual environment (`python -m venv .venv`).
   - Offline decoding via `python/mmc_sensor.py` has **zero third-party dependencies**; for live BLE scanning, install `bleak` (`pip install bleak`) with user approval.
   - Verify host Bluetooth readiness: Bluetooth enabled on Windows/macOS (on macOS grant Bluetooth permission to the terminal/IDE under System Settings → Privacy & Security → Bluetooth); BlueZ active on Linux/Raspberry Pi (`bluetoothctl show`).

3. **Locate host SDK files and call the public API**:
   - `skills/mmc-ble-sensor/assets/` bundles only the ESP-IDF component; Python host tools require `python/mmc_sensor.py` and the matching shared library under `lib/host/<os>-<arch>/` from the full kit (`https://github.com/zenmeasure/mmc-sensor-aipassport-kit`). In an external Python project, copy both `mmc_sensor.py` and the matching shared library (preserving relative `lib/host/<os>-<arch>/` layout or setting `MMC_SENSOR_LIB_PATH`).
   - Always use `MmcSensorDecoder`, `parse_advertisement`, or `parse_service_data`, and check `reading.humidity_pct is not None` before formatting humidity (`MOT-U202` has no humidity field).

4. **Verify and run**:
   - Run `python tests/test_python.py` first to verify shared library loading and black-box test vectors.
   - Run or adapt `python/examples/scan_bleak.py` to test live BLE scanning on the host machine.

## Workflow E: Android App (Kotlin / JNI, Standalone)

> Runs completely standalone — **no dependency** on AI Passport or ESP-IDF.

1. **Add the Android module or prebuilt `.aar`**:
   - `skills/mmc-ble-sensor/assets/` bundles only the ESP-IDF component; Android requires the full repository (`https://github.com/zenmeasure/mmc-sensor-aipassport-kit`) or the prebuilt `mmc-sensor-android.aar` from GitHub Releases.
   - To integrate from source in your host app's `settings.gradle.kts`, use a Gradle Composite Build via `includeBuild("<path-to-kit>/android")` (then add `implementation("com.zenmeasure:mmc-sensor-android:1.0.0")` in `app/build.gradle.kts`) so it does not clash with your app's AGP/Kotlin plugin versions. **Do not copy the `android/` folder alone into another project**, because `android/src/main/cpp/CMakeLists.txt` references `../components/mmc_sensor/include` and `../lib/android/` via relative paths.
   - `android/src/main/cpp/CMakeLists.txt` configures `-Wl,-z,max-page-size=16384` for Android 15 16 KB page-size compliance.

2. **Declare and request BLE scan permissions**:
   - **Android 12+ (API 31+)**: Declare `BLUETOOTH_SCAN` with `android:usesPermissionFlags="neverForLocation"` in `AndroidManifest.xml` and request runtime permission before scanning.
   - **Android 11 and below (API <= 30)**: Declare and request `BLUETOOTH`, `BLUETOOTH_ADMIN`, and `ACCESS_FINE_LOCATION` (and ensure system Location is enabled).

3. **Scan and decode**:
   - Use `MmcBleScanner` or your own `BluetoothLeScanner`, passing `result.scanRecord?.bytes` to `MmcSensorDecoder.feed(adData, addr7)` or `MmcSensorDecoder.parseAdvertisement(adData)`.
   - **Thread safety**: a single `MmcSensorDecoder` instance is **not thread-safe**; use one instance per scanner thread/coroutine or synchronize externally.
   - Never hand-parse raw BLE bytes, and check `reading.humidityPct != null` before displaying humidity (`MOT-U202` has none).

4. **Verify**:
   - Run `gradle -p android testReleaseUnitTest` and `gradle -p android assembleRelease` to verify unit tests and NDK builds across all 3 ABIs; verify live BLE scanning on a physical Android device.

## Workflow F: iOS App (Swift / CoreBluetooth, Standalone)

> Runs completely standalone — **no dependency** on AI Passport or ESP-IDF. Requires **iOS 14+** (`Package.swift`), and building `.xcframework` / Xcode projects requires macOS.

1. **Prepare `MmcSensorCore.xcframework` and the Swift Package**:
   - Obtain the full repository (`https://github.com/zenmeasure/mmc-sensor-aipassport-kit`), because `Package.swift` lives in the `ios/` subdirectory and the repo does **not** ship a pre-generated `.xcframework`.
   - On macOS, clone the repo and run `bash ios/scripts/build_xcframework.sh` inside the repo (or download `MmcSensorCore.xcframework.zip` from GitHub Releases and unzip it into `ios/`) so `ios/MmcSensorCore.xcframework` exists, then add `ios/` as a local Swift Package dependency (`MmcSensor`) in Xcode.

2. **Declare Bluetooth usage permission**:
   - Add `NSBluetoothAlwaysUsageDescription` to your app's `Info.plist` (and `bluetooth-central` background mode only if background scanning is required).

3. **Use the CoreBluetooth dictionary adapter (critical)**:
   - iOS `CoreBluetooth` **does not expose raw advertising bytes or true hardware MAC addresses** — only `advertisementData` dictionaries and a per-device `UUID`.
   - Always call `MmcSensorDecoder.feedCoreBluetooth(advertisementData:peripheralId:)` (or use `MmcBleScanner`), which reconstructs standard BLE AD structures from `CBAdvertisementDataServiceDataKey` and `CBAdvertisementDataManufacturerDataKey` into a single contiguous AD buffer before calling the C parser. Check `reading.humidityPct != nil` before formatting humidity.

4. **Verify**:
   - On macOS, run `MmcSensorTests` with `xcodebuild test -scheme MmcSensor -destination "platform=iOS Simulator,..."`; test live BLE scanning on a physical iPhone (the iOS Simulator has no BLE hardware).

## Reference documents

- `references/integration-guide.md` — `sdkconfig.defaults`, ESP32-C3 RAM budgeting, BLE + Wi-Fi time-slicing, and LVGL integration details.
- `references/scenarios.md` — Reusable patterns for single-sensor, multi-room dashboards, threshold alarms, and power-saving interval scans.
