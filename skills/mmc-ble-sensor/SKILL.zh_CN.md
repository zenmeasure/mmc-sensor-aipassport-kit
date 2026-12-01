---
name: mmc-ble-sensor
description: 在 FoloToy AI Passport（ESP32-C3 / ESP-IDF NimBLE）、其他 ESP32（ESP-IDF）、ARM 单片机（Cortex-M0/M4）或 Python 上位机中集成 MMC 蓝牙环境传感器（独角兽 Pro2 MOT-U202 与 Mini6toB MHO-C122），通过预编译 mmc_sensor SDK 获取广播包中的温湿度、电量等信息。开发 AI Passport 固件时与 passport-develop 配合使用，不替代 AI Passport 仓库原有规范；其他 ESP32、ARM 与 Python 工程可独立使用。
---

<p align="right"><strong>简体中文</strong> · <a href="SKILL.md">English</a></p>

# 集成 MMC 蓝牙环境传感器

本 Skill 覆盖 **FoloToy AI Passport**、**其他 ESP32（ESP-IDF）**、**ARM 单片机（Cortex-M0 / M4）**与 **Python 上位机** 4 类开发场景。下方“支持的传感器”与字段校验规则对**所有平台通用**；实施时按目标平台选择对应工作流（A / B / C / D）。

## 支持的传感器（SDK v1.0.0，全平台通用）

| 型号枚举 / 名称 | 产品名 | 可用字段（以 `valid_mask` / 字段判空为准） | 扫描模式 |
| --- | --- | --- | --- |
| `MOT-U202` | 独角兽 Pro2 | 温度（`0.01 °C`）、电量（`%`） | 被动扫描（Passive） |
| `MHO-C122` | Mini6toB | 温度（`0.01 °C`）、湿度（`0.01 %RH`）、电量（`%`） | 被动扫描（Passive） |

全平台通用红线：
- **禁止猜测或手写广播字节解析逻辑**，一律调用公开 API（C 端 `mmc_sensor.h` / `mmc_scanner.h`，Python 端 `python/mmc_sensor.py`）。
- 读取任何数值前**必须先校验字段是否有效**：C 端判断 `reading.valid_mask`（`MMC_SENSOR_HAS_TEMPERATURE`、`MMC_SENSOR_HAS_HUMIDITY`、`MMC_SENSOR_HAS_BATTERY_PCT`），Python 端判断对应属性非 `None`；严禁假定 `MOT-U202` 包含湿度字段。

## 选择目标平台（路由规则）

开始动手前，先根据用户的描述与当前工作区判断目标平台：
- **明确可判断时直接执行**：如工作区为 `FoloToy/ai-passport` 工程则走 **A**；普通 ESP-IDF 工程走 **B**；ARM 单片机工程走 **C**；用户明确要在电脑/树莓派运行 Python 则走 **D**。
- **无法判断时，必须先向用户确认**（不要猜测），请用户从以下 4 项中选择：
  - **A**：FoloToy AI Passport 固件（`ESP32-C3` / ESP-IDF NimBLE）
  - **B**：其他 ESP32 芯片（ESP-IDF，独立使用）
  - **C**：ARM 单片机（Cortex-M0 / M4，独立使用）
  - **D**：Python 上位机（Windows / macOS / Linux / 树莓派，独立使用）

## 确认硬件与模拟模式（全平台通用）

确认平台（A / B / C / D）与场景参数时，若用户尚未说明手头是否有硬件，顺带询问：
> **手头有实体传感器（`MOT-U202` / `MHO-C122`）吗？**
> 1. **有**：直接连接真实蓝牙
> 2. **没有，先模拟**：用模拟数据预览界面/告警（会标注“模拟数据”，拿到硬件可切换）
> 3. **没有，先占位**：不造假数据，直接做 `--.- °C` / 等待信号占位

执行约束：
- 用户已明确说明有硬件或要求模拟时直接跳过不问。
- 仅在用户选 **2** 时提供模拟数据：仅在**应用层**（如固件 `main/` 数据源适配层或 Python `--mock` 参数）生成与真机一致的读数结构并遵守型号字段约束（`MOT-U202` 无湿度），**不修改底层 SDK**。
- 界面与日志必须显式标注 `模拟数据` / `DEMO`，且**绝不在真实扫描失败时自动切回模拟模式**。

## 集成工作流 A：FoloToy AI Passport 固件（`ESP32-C3` / ESP-IDF NimBLE）

> 与 FoloToy AI Passport 的 5 个官方核心 Skill（`passport-develop`、`passport-setup`、`passport-build`、`passport-device-test`、`passport-debug`）协同使用。严格遵守目标仓库的 `AGENTS.md`（独立 UI 设计、无 PSRAM 内存约束、LVGL 线程锁、中文字库检查、分项汇报与烧录前授权），不要覆盖官方工程规则。

1. **确认场景关键参数**（仅在用户未说明且影响设计时询问，否则明确列出合理默认值）：
   - 设备发现策略：按 RSSI 就近发现（默认阈值 `-85 dBm`）、绑定单个 MAC、或绑定多个传感器（最多 8 个 MAC，如多房间看板）。
   - 型号过滤：同时支持 `MOT-U202` 与 `MHO-C122`（默认），或限定单一型号。
   - 扫描策略：**省电间歇扫描**（如每 5 分钟扫 30~60 秒，收到数据即停）或 **实时持续扫描**（桌面仪表盘/即时告警）。
   - 数据过期与告警：数据过期时间（默认 30 分钟）、温湿度阈值告警、低电量提醒阈值（默认 `<= 15%`）。

2. **引入预编译 `mmc_sensor` 组件**：
   - 本 Skill 为**自包含目录**：直接从本 Skill 目录下的 `assets/mmc_sensor/` 复制到目标固件工程的 `components/mmc_sensor/`（如本地克隆了完整仓库，也可从 `mmc-sensor-aipassport-kit/components/mmc_sensor/` 复制，二者完全一致）。
   - 保留 `components/mmc_sensor/lib/${IDF_TARGET}/libmmc_sensor.a`，组件 `CMakeLists.txt` 会按目标芯片自动链接。

3. **配置 `sdkconfig.defaults` 开启 NimBLE Observer（ESP32-C3 无 PSRAM 必做）**：
   - AI Passport 上游 `main` 默认仅开启蓝牙广播演示，**未开启 Observer 扫描角色**。
   - 请确保 `sdkconfig.defaults` 包含以下精简配置（关闭无用角色以省出 SRAM）：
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
   - 如应用同时需要 Wi-Fi 上报或深度睡眠，请先阅读 `references/integration-guide.zh_CN.md`。

4. **严守线程安全与 AI Passport 边界**：
   - **严禁在 NimBLE 扫描回调中调用 LVGL、写 NVS、播音频或执行阻塞操作**。
   - 通过 `mmc_scanner_pop(&sample, 0)` 在 LVGL 定时器或应用任务中消费数据；在 LVGL 任务外操作界面必须持有 `bsp_lvgl_lock()`。
   - 把阈值判断、过期状态、多设备缓存、防抖滞回等业务逻辑抽离为纯 C 模块放入 `main/` 并编写 Host 单元测试。
   - 遵守 AI Passport 独立 UI 重设计规范，禁止复用官方 `demo_*.c` 菜单或视觉壳。

5. **验证与交付**：
   - 运行黑盒集成自检（`tests/test_blackbox.c`）以及应用层纯逻辑单测。
   - 运行 AI Passport 门禁验证（`./tools/validate.sh --static` 与 `./tools/validate.sh --firmware`）。
   - 分开汇报 `Build`、`Host tests`、`Device tests` 与 `Unverified`；烧录真机前必须获得用户明确授权。

## 集成工作流 B：其他 ESP32 芯片（ESP-IDF，独立使用）

> **不依赖** `FoloToy/ai-passport` 仓库或 5 个官方 `passport-*` Skill，无需套用 `bsp_lvgl_lock()`、`AGENTS.md` 或 `./tools/validate.sh`。

1. **引入组件并核对目标芯片**：
   - 将本 Skill 目录下的 `assets/mmc_sensor/`（或完整仓库的 `components/mmc_sensor/`）复制到目标 ESP-IDF 工程的 `components/mmc_sensor/`。
   - 确认 `components/mmc_sensor/lib/${IDF_TARGET}/libmmc_sensor.a` 已存在（当前预编译包含 `esp32c2`、`esp32c3`、`esp32c6`、`esp32h2`）。

2. **配置 NimBLE Observer**：
   - 在工程的 `sdkconfig.defaults`（或 `idf.py menuconfig`）中启用 `CONFIG_BT_ENABLED=y`、`CONFIG_BT_NIMBLE_ENABLED=y`、`CONFIG_BT_NIMBLE_ROLE_OBSERVER=y`；若芯片无 PSRAM，同样建议参考工作流 A 关闭不需要的蓝牙角色以节省 RAM。
   - 若目标芯片不带蓝牙（例如通过串口/网关接收原始广播字节），无需开启 NimBLE，直接调用 `mmc_sensor.h` 解析接口即可。

3. **集成扫描与业务消费**：
   - 调用 `mmc_scanner_default_config()` / `mmc_scanner_init()` / `mmc_scanner_start()` 启动被动扫描，在应用 FreeRTOS 任务中通过 `mmc_scanner_pop()` 消费解析结果。
   - 不要在 NimBLE GAP 回调中执行阻塞、写 Flash/NVS 或 UI 操作；若需 BLE + Wi-Fi 共存，参阅 `references/integration-guide.zh_CN.md`。

4. **编译与验证**：
   - 在目标工程中运行 `idf.py build` 与对应的 Host/板端测试，并按项目自身流程交付。

## 集成工作流 C：ARM 单片机（Cortex-M0 / M4，独立使用）

> **不依赖** AI Passport、ESP-IDF 或 NimBLE。

1. **获取头文件与目标架构静态库**：
   - `skills/mmc-ble-sensor/assets/` 仅内置 ESP-IDF 组件；ARM 单片机需使用完整仓库（`https://github.com/zenmeasure/mmc-sensor-aipassport-kit`）中的：
     - 头文件：`components/mmc_sensor/include/mmc_sensor.h`
     - 预编译静态库：`lib/mcu/<cortex-m0|cortex-m4-soft|cortex-m4-hard>/libmmc_sensor.a`（按芯片内核与硬件浮点 ABI 选择）。

2. **链接静态库（零外部依赖）**：
   - `libmmc_sensor.a` 不依赖 FreeRTOS、`malloc`、`printf` 或浮点运行库，可直接加入 ARM-GCC / CMake / Makefile / IDE 链接参数。

3. **对接自有 BLE 协议栈**：
   - 使用目标单片机自带的 BLE 栈执行被动扫描，初始化 `mmc_sensor_decoder_t`（`mmc_sensor_decoder_init()`），收到广播包后将原始 AD 字节（及可选 7 字节地址和毫秒时间戳）传入 `mmc_sensor_decoder_feed()`（或直接调用无状态 `mmc_sensor_parse_adv()`）。

4. **验证**：
   - 按 `reading.valid_mask` 读取字段，可参考完整仓库中的 `tests/test_blackbox.c` 用标准广播测试向量核对链接与解析正确性。

## 集成工作流 D：Python 上位机（Windows / macOS / Linux / 树莓派，独立使用）

> 完全独立运行，**不依赖** ESP-IDF、`FoloToy/ai-passport` 仓库或任何 `passport-*` Skill。

1. **检查并引导安装 Python 环境**：
   - 先检查本机是否已安装 **64 位 Python 3.10+**（运行 `python --version` 或 `python3 --version`，并核对位数 `python -c "import struct; print(struct.calcsize('P')*8)"`；Windows 必须使用 64 位 Python 以匹配 `win-x64/mmc_sensor.dll`）。
   - 若未安装或版本过低，先向用户说明需要安装的原因，并在**征得用户同意后**按系统引导安装：
     - **Windows**：`winget install -e --id Python.Python.3.12`（或从 https://www.python.org/downloads/ 下载安装包，勾选 `Add python.exe to PATH`）。
     - **macOS**：`brew install python@3.12`（或使用官方安装包）。
     - **Linux / 树莓派**：`sudo apt update && sudo apt install -y python3 python3-venv python3-pip`。

2. **创建虚拟环境并按需安装蓝牙扫描依赖**：
   - 建议在项目目录中创建隔离环境（`python -m venv .venv`），避免污染系统 Python。
   - 仅做离线广播包解析时 `python/mmc_sensor.py` **零第三方依赖**；若需调用本机蓝牙实时扫描，在征得用户同意后安装 `bleak`（`pip install bleak`）。
   - 检查本机蓝牙开关与权限：Windows/macOS 需开启系统蓝牙（macOS 需在“系统设置 → 隐私与安全性 → 蓝牙”中允许终端/IDE 访问蓝牙）；Linux/树莓派需确保 BlueZ 正常（`bluetoothctl show`）。

3. **获取上位机 SDK 文件并调用公开 API**：
   - `skills/mmc-ble-sensor/assets/` 仅内置 ESP-IDF 组件；Python 上位机需要完整仓库中的 `python/mmc_sensor.py` 与 `lib/host/<os>-<arch>/` 动态库（若本地只安装了 Skill 目录，请先克隆或下载 `https://github.com/zenmeasure/mmc-sensor-aipassport-kit`，也可用环境变量 `MMC_SENSOR_LIB_PATH` 显式指定动态库路径）。
   - 一律调用 `MmcSensorDecoder` / `parse_advertisement` / `parse_service_data`，读取 `reading.humidity_pct` 前务必判空（`MOT-U202` 无湿度字段）。

4. **验证与运行**：
   - 先运行 `python tests/test_python.py` 确认动态库加载和黑盒解析向量全部通过；
   - 再运行或参考 `python/examples/scan_bleak.py` 验证本机实时蓝牙扫描并基于其扩展业务功能。

## 参考文档

- `references/integration-guide.zh_CN.md` — `sdkconfig.defaults` 细节、ESP32-C3 无 PSRAM 内存控制、BLE+Wi-Fi 时分复用及 LVGL 集成注意事项。
- `references/scenarios.zh_CN.md` — 单传感器、多房间看板、阈值音频告警与间歇省电扫描的推荐架构模式。
