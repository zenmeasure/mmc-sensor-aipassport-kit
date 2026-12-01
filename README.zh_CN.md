<p align="right"><strong>简体中文</strong> · <a href="README.md">English</a></p>

# MMC Sensor Kit for FoloToy AI Passport

一套用于解析 MMC 蓝牙传感器广播包中**温湿度、电量**等信息的跨平台集成工具包，提供预编译解析库、开源 ESP-IDF NimBLE 扫描封装、Python 绑定及配套 Agent Skill。按使用场景分为以下 4 种集成方式：

- **FoloToy AI Passport（`ESP32-C3` / ESP-IDF NimBLE）**：配合 [FoloToy/ai-passport](https://gitee.com/FoloToy/ai-passport) 现有的 5 个官方 Skill 与本仓库的 `skills/mmc-ble-sensor/`，让 AI 一站式完成蓝牙扫描接入、界面设计与固件开发。
- **其他 ESP32 芯片（ESP-IDF，独立使用）**：**不依赖** AI Passport 及官方 Skill，直接将 `components/mmc_sensor/` 复制到自己的 ESP-IDF 工程即可使用（内置开源 NimBLE 扫描封装与预编译解析库）。
- **其他 ARM 单片机（Cortex-M0 / M4，独立使用）**：**不依赖** AI Passport 和 NimBLE，引入 `components/mmc_sensor/include/mmc_sensor.h` 并链接 `lib/mcu/` 下对应架构的静态库，将自有蓝牙栈扫到的广播字节传入解析接口即可。
- **Python 上位机（Windows / macOS / Linux / 树莓派，独立使用）**：**不依赖**任何嵌入式框架，直接使用 `python/mmc_sensor.py` 与 `lib/host/` 对应平台动态库（可参考 `python/examples/scan_bleak.py` 配合 `bleak` 实时扫描）。

## 支持型号（v1.0.0）

| 型号代码 | 产品名称 | 温度 | 湿度 | 电量（%） | 扫描模式 |
| --- | --- | :---: | :---: | :---: | --- |
| `MOT-U202` | 独角兽 Pro2 | 支持（`0.01 °C`） | — | 支持 | 被动扫描（Passive） |
| `MHO-C122` | Mini6toB | 支持（`0.01 °C`） | 支持（`0.01 %RH`） | 支持 | 被动扫描（Passive） |

## 仓库内容一览

- **`skills/mmc-ble-sensor/`** — **完全自包含**的中英双语 Agent Skill（`SKILL.zh_CN.md` / `SKILL.md`）、集成与场景参考文档，并内置 `assets/mmc_sensor/` 组件——用户只需安装这一个 Skill 目录，无需克隆整个仓库即可让 AI 离线完成集成。
- **`components/mmc_sensor/`** — 即插即用的 ESP-IDF 组件：
  - 公开纯 C 头文件（`include/mmc_sensor.h`）
  - 开源 NimBLE Observer 扫描封装（`include/mmc_scanner.h`、`src/mmc_scanner.c`）
  - 零外部依赖的预编译静态库（`lib/<芯片>/libmmc_sensor.a`，CMake 按目标芯片自动匹配）
- **`lib/host/` 与 `python/`** — Windows / Linux / macOS 跨平台动态库 + 零依赖 Python `ctypes` 封装（`python/mmc_sensor.py`）和 `bleak` 实时扫描示例。
- **`lib/mcu/`** — 面向非 ESP32 单片机的 ARM Cortex-M（`cortex-m0` / `cortex-m4-soft` / `cortex-m4-hard`）静态库。
- **`examples/prompts.zh_CN.md`** — 面向创客的 6 个“复制即用”场景 Prompt 模板。
- **`tests/`** — C / Python 黑盒集成自检脚本与 [`SHA256SUMS.txt`](SHA256SUMS.txt)。

## 3 步快速上手（AI Passport）

1. 克隆 [FoloToy/ai-passport](https://gitee.com/FoloToy/ai-passport)，并在你的 AI 编程工具（Claude Code / Codex / Cursor / Antigravity 等）中确保 5 个官方 `passport-*` Skill 已就绪。
2. 安装本仓库的 `skills/mmc-ble-sensor/` Skill（或直接把本仓库路径/链接告诉 AI 协助安装）。
3. 从 [`examples/prompts.zh_CN.md`](examples/prompts.zh_CN.md) 复制任意一个场景 Prompt（或直接描述你的想法），AI 会自动引入 `components/mmc_sensor/`、配置 `sdkconfig.defaults` 开启 NimBLE Observer、独立设计应用 UI 并完成编译与真机测试引导。

## 快速上手（Python / 树莓派 / 上位机）

```bash
# 运行黑盒自检
python tests/test_python.py

# 连接本机蓝牙实时扫描附近 MOT-U202 / MHO-C122
pip install bleak
python python/examples/scan_bleak.py
```

```python
from python.mmc_sensor import parse_advertisement

reading = parse_advertisement(raw_ad_bytes)
if reading:
    print(reading.model_name, reading.temperature_c, reading.humidity_pct, reading.battery_pct)
```

## 预编译平台支持矩阵

- **ESP-IDF（`components/mmc_sensor/lib/<chip>/`）**：`esp32c3`（AI Passport 主目标）、`esp32c2`、`esp32c6`、`esp32h2`（如需 `esp32` / `esp32s2` / `esp32s3` 可通过官方 ESP-IDF Xtensa 工具链一键补编）。
- **PC / Python / 网关（`lib/host/`）**：`win-x64`、`linux-x64`、`linux-arm64`（树莓派）、`macos-arm64`、`macos-x64`。
- **通用 ARM 单片机（`lib/mcu/`）**：`cortex-m0`、`cortex-m4-soft`、`cortex-m4-hard`。

## 许可协议

- Skill、头文件（`mmc_sensor.h` / `mmc_scanner.h`）、开源 NimBLE 胶水层（`mmc_scanner.c`）、Python 封装、测试与文档：采用 **MIT License**（见 [`LICENSE`](LICENSE)）。
- 预编译二进制解析库（`.a` / `.dll` / `.so` / `.dylib`）：采用**免费可再分发二进制 SDK 许可**（见 [`LICENSE-BINARY`](LICENSE-BINARY)），发布校验值见 [`SHA256SUMS.txt`](SHA256SUMS.txt)。
