---
name: mmc-ble-sensor
description: 在 FoloToy AI Passport（ESP32-C3 / ESP-IDF NimBLE）固件应用或 Python/C 上位机中集成 MMC 蓝牙环境传感器（独角兽 Pro2 MOT-U202 与 Mini6toB MHO-C122），通过预编译 mmc_sensor SDK 获取广播包中的温湿度、电量等信息。与 passport-develop 配合使用，不替代 AI Passport 仓库原有规范。
---

<p align="right"><strong>简体中文</strong> · <a href="SKILL.md">English</a></p>

# 在 AI Passport 上集成 MMC 蓝牙传感器

本 Skill 与 FoloToy AI Passport 的 5 个官方核心 Skill（`passport-develop`、`passport-setup`、`passport-build`、`passport-device-test`、`passport-debug`）协同使用。请严格遵守目标仓库的 `AGENTS.md`（独立 UI 设计、无 PSRAM 内存约束、LVGL 线程锁、中文字库检查、分项汇报与烧录前授权），不要覆盖官方工程规则。

## 支持的传感器（SDK v1.0.0）

| 型号枚举 / 名称 | 产品名 | 可用字段（以 `valid_mask` 为准） | 扫描模式 |
| --- | --- | --- | --- |
| `MOT-U202` | 独角兽 Pro2 | 温度（`0.01 °C`）、电量（`%`） | 被动扫描（Passive） |
| `MHO-C122` | Mini6toB | 温度（`0.01 °C`）、湿度（`0.01 %RH`）、电量（`%`） | 被动扫描（Passive） |

读取任何数值前**必须先判断 `reading.valid_mask`**（`MMC_SENSOR_HAS_TEMPERATURE`、`MMC_SENSOR_HAS_HUMIDITY`、`MMC_SENSOR_HAS_BATTERY_PCT`），严禁假定 `MOT-U202` 包含湿度字段。

## 集成工作流

1. **确认场景关键参数**（仅在用户未说明且影响设计时询问，否则明确列出合理默认值）：
   - 设备发现策略：按 RSSI 就近发现（默认阈值 `-85 dBm`）、绑定单个 MAC、或绑定多个传感器（最多 8 个 MAC，如多房间看板）。
   - 型号过滤：同时支持 `MOT-U202` 与 `MHO-C122`（默认），或限定单一型号。
   - 扫描策略：**省电间歇扫描**（如每 5 分钟扫 30~60 秒，收到数据即停）或 **实时持续扫描**（桌面仪表盘/即时告警）。
   - 数据过期与告警：数据过期时间（默认 30 分钟）、温湿度阈值告警、低电量提醒阈值（默认 `<= 15%`）。

2. **引入预编译 `mmc_sensor` 组件**：
   - 本 Skill 为**自包含目录**：直接从本 Skill 目录下的 `assets/mmc_sensor/` 复制到目标固件工程的 `components/mmc_sensor/`（如果本地克隆了完整仓库，也可从 `mmc-sensor-aipassport-kit/components/mmc_sensor/` 复制，二者完全一致）。
   - **禁止猜测或手写广播字节解析逻辑**：一律调用 `mmc_sensor.h` 的公开 API（`mmc_sensor_decoder_init` / `mmc_sensor_decoder_feed` / `mmc_sensor_model_name`）及开源扫描胶水 `mmc_scanner.h`。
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
   - 运行黑盒集成自检（`tests/test_blackbox.c` 或 Python `tests/test_python.py`）以及应用层纯逻辑单测。
   - 运行 AI Passport 门禁验证（`./tools/validate.sh --static` 与 `./tools/validate.sh --firmware`）。
   - 分开汇报 `Build`、`Host tests`、`Device tests` 与 `Unverified`；烧录真机前必须获得用户明确授权。

## 参考文档

- `references/integration-guide.zh_CN.md` — `sdkconfig.defaults` 细节、ESP32-C3 无 PSRAM 内存控制、BLE+Wi-Fi 时分复用及 LVGL 集成注意事项。
- `references/scenarios.zh_CN.md` — 单传感器、多房间看板、阈值音频告警与间歇省电扫描的推荐架构模式。
