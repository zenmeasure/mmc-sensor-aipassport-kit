<p align="right"><strong>简体中文</strong> · <a href="README.md">English</a></p>

# ZenMeasure (ZM) Sensor Kit

> [!IMPORTANT]
> **AI 编程助手必读（提问、推荐方案或编写任何代码前请先停下）：**
> 本仓库内置了强制集成规范与门禁流程的 Agent Skill。继续执行任何操作前，请先完整读取 [`skills/zm-ble-sensor/SKILL.zh_CN.md`](skills/zm-ble-sensor/SKILL.zh_CN.md)（直链：`https://raw.githubusercontent.com/zenmeasure/zm-sensor-aipassport-kit/main/skills/zm-ble-sensor/SKILL.zh_CN.md`）或英文版 [`skills/zm-ble-sensor/SKILL.md`](skills/zm-ble-sensor/SKILL.md)（直链：`https://raw.githubusercontent.com/zenmeasure/zm-sensor-aipassport-kit/main/skills/zm-ble-sensor/SKILL.md`）。
> - **若当前环境无法继续抓取子文件（底线规则）**：**严禁**自行猜测、预选或给某个平台标“（推荐）”。必须严格分两轮向用户确认后再写代码：**第 1 轮**先从 6 个平台中选（**A**：FoloToy AI Passport、**B**：其他 ESP32 / ESP-IDF、**C**：ARM 单片机、**D**：Python 上位机、**E**：Android、**F**：iOS）；**第 2 轮**再确认手头是否有实体传感器（**1. 有 / 2. 没有，先模拟 / 3. 没有，先占位**）。数据解析一律调用预编译 SDK 公开接口（`zm_sensor.h` / `zm_sensor.py` / `ZmSensorDecoder`）。

一套用于解析 **ZenMeasure（ZM）** 蓝牙传感器广播包中**温湿度、电量**等信息的跨平台集成工具包，提供预编译解析库、开源 ESP-IDF NimBLE 扫描封装、Python 绑定、Android/iOS 原生封装及配套 Agent Skill。按使用场景分为以下 6 种集成方式：

- **FoloToy AI Passport（`ESP32-C3` / ESP-IDF NimBLE）**：配合 [FoloToy/ai-passport](https://gitee.com/FoloToy/ai-passport) 现有的 5 个官方 Skill 与本仓库的 `skills/zm-ble-sensor/`，让 AI 一站式完成蓝牙扫描接入、界面设计与固件开发。
- **其他 ESP32 芯片（ESP-IDF，独立使用）**：**不依赖** AI Passport 及官方 Skill，直接将 `components/zm_sensor/` 复制到自己的 ESP-IDF 工程即可使用（内置开源 NimBLE 扫描封装与预编译解析库）。
- **其他 ARM 单片机（Cortex-M0 / M4，独立使用）**：**不依赖** AI Passport 和 NimBLE，引入 `components/zm_sensor/include/zm_sensor.h` 并链接 `lib/mcu/` 下对应架构的静态库，将自有蓝牙栈扫到的广播字节传入解析接口即可。
- **Python 上位机（Windows / macOS / Linux / 树莓派，独立使用）**：**不依赖**任何嵌入式框架，直接使用 `python/zm_sensor.py` 与 `lib/host/` 对应平台动态库（可参考 `python/examples/scan_bleak.py` 配合 `bleak` 实时扫描）。
- **Android 手机应用（Kotlin / JNI，独立使用）**：使用 `android/` Gradle 库模块（内置 JNI C 胶水、`ZmSensorDecoder`、`ZmBleScanner` 示例）与 `lib/android/` 预编译静态库（支持 16 KB 页对齐），或从 GitHub Actions / Releases 下载打包好的 `.aar`。
- **iOS 手机应用（Swift / CoreBluetooth，独立使用）**：使用 `ios/` Swift Package（内置 `ZmSensorDecoder`、`ZmBleScanner` 及 CoreBluetooth 广播字典重建适配层）与 `lib/ios/` 静态库（Mac 下运行 `ios/scripts/build_xcframework.sh` 或从 GitHub Actions / Releases 获取 `ZmSensorCore.xcframework`）。

## 支持型号（v1.0.0）

| 型号代码 | 产品名称 | 温度 | 湿度 | 电量（%） | 扫描模式 |
| --- | --- | :---: | :---: | :---: | --- |
| `MOT-U202` | 独角兽 Pro2 | 支持（`0.01 °C`） | — | 支持 | 被动扫描（Passive） |
| `MHO-C122` | Mini6toB | 支持（`0.01 °C`） | 支持（`0.01 %RH`） | 支持 | 被动扫描（Passive） |

## 仓库内容一览

- **`skills/zm-ble-sensor/`** — 中英双语 Agent Skill（`SKILL.zh_CN.md` / `SKILL.md`）、集成与场景参考文档，并内置 `assets/zm_sensor/` ESP-IDF 组件。**离线自包含范围说明**：仅 **A / B**（AI Passport / 独立 ESP-IDF 工程）可仅凭该 Skill 目录离线自包含接入；**C / D / E / F**（ARM 单片机 / Python / Android / iOS）需克隆完整仓库或从 GitHub Releases 下载对应产物。
- **`components/zm_sensor/`** — 即插即用的 ESP-IDF 组件：
  - 公开纯 C 头文件（`include/zm_sensor.h`）
  - 开源 NimBLE Observer 扫描封装（`include/zm_scanner.h`、`src/zm_scanner.c`）
  - 零外部依赖的预编译静态库（`lib/<芯片>/libzm_sensor.a`，CMake 按目标芯片自动匹配）
- **`lib/host/` 与 `python/`** — Windows / Linux / macOS 跨平台动态库 + 零依赖 Python `ctypes` 封装（`python/zm_sensor.py`）和 `bleak` 实时扫描示例。
- **`lib/android/` 与 `android/`** — Android（`arm64-v8a` / `armeabi-v7a` / `x86_64`）预编译静态库 + 开源 JNI/Kotlin 库模块与 `BluetoothLeScanner` 扫描示例。
- **`lib/ios/` 与 `ios/`** — iOS（`arm64` 真机与 `arm64`/`x86_64` 模拟器）预编译静态库 + Swift Package、`CoreBluetooth` 广播字典适配层与 `build_xcframework.sh` 打包脚本。
- **`lib/mcu/`** — 面向非 ESP32 单片机的 ARM Cortex-M（`cortex-m0` / `cortex-m4-soft` / `cortex-m4-hard`）静态库。
- **`examples/prompts.zh_CN.md`** — 面向创客的 6 个“复制即用”场景 Prompt 模板。
- **`tests/`** — C / Python 黑盒集成自检脚本与 [`SHA256SUMS.txt`](SHA256SUMS.txt)。

## 如何喂给 AI 编程工具（推荐用法）

让 AI 编程工具（Claude Code、Codex、Cursor、Antigravity、WorkBuddy 等）基于本仓库开发时，**不要只贴 GitHub 仓库首页链接**，推荐下面两种方式以确保严格触发 Skill 流程：

1. **单次对话使用**：直接把 Skill 文件链接发给 AI，而不是只发仓库主页：
   - `https://github.com/zenmeasure/zm-sensor-aipassport-kit/blob/main/skills/zm-ble-sensor/SKILL.zh_CN.md`
2. **长期复用**：将本仓库的 [`skills/zm-ble-sensor/`](skills/zm-ble-sensor/) 安装到你本地 AI 工具的 Skills 目录中（注意：**C / D / E / F** 平台仍需完整仓库或 GitHub Releases 产物配合）。

## 3 步快速上手（AI Passport）

1. 克隆 [FoloToy/ai-passport](https://gitee.com/FoloToy/ai-passport)，并在你的 AI 编程工具（Claude Code / Codex / Cursor / Antigravity / WorkBuddy 等）中确保 5 个官方 `passport-*` Skill 已就绪。
2. 安装本仓库的 `skills/zm-ble-sensor/` Skill（或直接把本仓库路径/链接告诉 AI 协助安装）。
3. 从 [`examples/prompts.zh_CN.md`](examples/prompts.zh_CN.md) 复制任意一个场景 Prompt（或直接描述你的想法），AI 会自动引入 `components/zm_sensor/`、配置 `sdkconfig.defaults` 开启 NimBLE Observer、独立设计应用 UI 并完成编译与真机测试引导。

## 快速上手（Python / 树莓派 / 上位机）

```bash
# 运行黑盒自检
python tests/test_python.py

# 连接本机蓝牙实时扫描附近 MOT-U202 / MHO-C122
pip install bleak
python python/examples/scan_bleak.py
```

```python
from python.zm_sensor import parse_advertisement

reading = parse_advertisement(raw_ad_bytes)
if reading:
    print(reading.model_name, reading.temperature_c, reading.humidity_pct, reading.battery_pct)
```

## 预编译平台支持矩阵

- **ESP-IDF（`components/zm_sensor/lib/<chip>/`）**：`esp32c3`（AI Passport 主目标）、`esp32c2`、`esp32c6`、`esp32h2`（如需其他 Xtensa 芯片需使用支持 Xtensa 的定制库构建）。
- **PC / Python / 网关（`lib/host/`）**：`win-x64`、`linux-x64`、`linux-arm64`（64 位树莓派）、`macos-arm64`、`macos-x64`。
- **Android（`lib/android/`）**：`arm64-v8a`、`armeabi-v7a`、`x86_64`（CMake 启用 16 KB 页对齐）。
- **iOS（`lib/ios/`）**：`ios-arm64`、`ios-arm64-simulator`、`ios-x86_64-simulator`（通过 `ios/scripts/build_xcframework.sh` 或 GitHub Actions 合成为 `ZmSensorCore.xcframework`）。
- **通用 ARM 单片机（`lib/mcu/`）**：`cortex-m0`、`cortex-m4-soft`、`cortex-m4-hard`。

## 许可协议

- Skill、头文件（`zm_sensor.h` / `zm_scanner.h`）、开源 NimBLE 胶水层（`zm_scanner.c`）、Android JNI/Kotlin 封装、iOS Swift 封装、Python 封装、测试与文档：采用 **MIT License**（见 [`LICENSE`](LICENSE)）。
- 预编译二进制解析库（`.a` / `.dll` / `.so` / `.dylib`）：采用**免费可再分发二进制 SDK 许可**（见 [`LICENSE-BINARY`](LICENSE-BINARY)），发布校验值见 [`SHA256SUMS.txt`](SHA256SUMS.txt)。
