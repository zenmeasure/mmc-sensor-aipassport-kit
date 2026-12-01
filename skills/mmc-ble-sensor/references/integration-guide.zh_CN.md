<p align="right"><strong>简体中文</strong> · <a href="integration-guide.md">English</a></p>

# ESP-IDF 与 AI Passport 集成指南

> **适用范围说明**：本指南中的代码示例基于 **ESP-IDF / FoloToy AI Passport**（工作流 A 与 B）。ARM 单片机、Python、Android、iOS 平台的接入步骤请参阅 `../SKILL.zh_CN.md` 中的工作流 C–F。

## 1. 引入 `mmc_sensor` 组件

将本 Skill 目录自带的 `assets/mmc_sensor/`（或仓库中的 `components/mmc_sensor/`）复制到你的 AI Passport 固件工程的 `components/mmc_sensor/` 目录中。

组件的 `CMakeLists.txt` 会自动完成以下工作：
- 导出 `include/`（`mmc_sensor.h` 与 `mmc_scanner.h`）；
- 按 `${IDF_TARGET}` 自动链接对应的 `lib/<chip>/libmmc_sensor.a`；
- 仅在开启 `CONFIG_BT_NIMBLE_ENABLED` 且开启 `CONFIG_BT_NIMBLE_ROLE_OBSERVER` 时编译 `src/mmc_scanner.c`（因此若受支持的目标芯片 `esp32c2`/`esp32c3`/`esp32c6`/`esp32h2` 关闭 NimBLE，仍可直接编译 `mmc_sensor.h` + `libmmc_sensor.a` 并通过串口/Wi-Fi 传入原始广播字节调用 `mmc_sensor_parse_adv()`）。

## 2. ESP32-C3（无 PSRAM）最小 `sdkconfig.defaults` 配置

AI Passport 采用无 PSRAM 的 ESP32-C3，RAM 非常宝贵。若应用只需接收传感器广播而不对外广播/建连，请关闭所有不用的 NimBLE 角色：

```ini
CONFIG_BT_ENABLED=y
CONFIG_BT_NIMBLE_ENABLED=y
CONFIG_BT_NIMBLE_ROLE_OBSERVER=y
CONFIG_BT_NIMBLE_ROLE_CENTRAL=n
CONFIG_BT_NIMBLE_ROLE_PERIPHERAL=n
CONFIG_BT_NIMBLE_ROLE_BROADCASTER=n
CONFIG_BT_NIMBLE_SM_LEGACY=n
CONFIG_BT_NIMBLE_SM_SC=n
CONFIG_BT_NIMBLE_MAX_CONNECTIONS=0
CONFIG_BT_NIMBLE_HOST_BASED_PRIVACY=n
CONFIG_BT_NIMBLE_NVS_PERSIST=n
```

> 提示：如果某版 ESP-IDF Kconfig 限制 `CONFIG_BT_NIMBLE_MAX_CONNECTIONS` 最小为 `1`，设为 `1` 即可。

## 3. 最小应用接入模板

```c
#include "mmc_scanner.h"

void app_sensor_start(void) {
    mmc_scanner_config_t cfg = mmc_scanner_default_config();
    cfg.min_rssi = -85;
    cfg.passive  = true; /* MOT-U202 与 MHO-C122 主广播即包含完整数据，无需主动扫描 */
    ESP_ERROR_CHECK(mmc_scanner_init(&cfg));
}

/* 在 LVGL 定时器（例如每 200ms）或独立应用任务中消费队列： */
void app_sensor_poll(void) {
    static bool started = false;
    if (!started && mmc_scanner_ready()) {
        if (mmc_scanner_start(0) == 0) { /* 0=持续扫描；>0=限时扫描（如 30000ms） */
            started = true;
        }
    }

    mmc_scanner_sample_t s;
    while (mmc_scanner_pop(&s, 0)) {
        const char *model = mmc_sensor_model_name(s.reading.model);
        bool has_hum = (s.reading.valid_mask & MMC_SENSOR_HAS_HUMIDITY) != 0;
        /* 此处安全更新 UI（若不在 LVGL 任务中，请先加 bsp_lvgl_lock()） */
        (void)model;
        (void)has_hum;
    }
}
```

## 4. BLE + Wi-Fi 共存建议（无 PSRAM 防 OOM）

在无 PSRAM 的 ESP32-C3 上，同时常驻 LVGL + NimBLE + Wi-Fi + TLS 极易触发连续 Heap 耗尽。如果应用需要将采集到的数据上报云端 / MQTT / Home Assistant，推荐使用**时分复用**：

1. 调用 `mmc_scanner_init()` 扫描 10~30 秒，收齐目标传感器数据；
2. 调用 `mmc_scanner_deinit()` 彻底释放 NimBLE 任务栈与蓝牙协议栈内存；
3. 启动 Wi-Fi 连接并上报数据，完成后关闭并反初始化 Wi-Fi；
4. 进入下一周期。

## 5. 深度睡眠与音频注意事项

- 进入深度睡眠前，先调用 `mmc_scanner_deinit()` 优雅停止扫描并释放蓝牙栈，再按 AI Passport 规范关闭编解码器与屏幕。
- 超温/超湿/低电量声音提醒（`bsp_audio_*`）必须放在独立音频工作任务中播放，切勿在按键回调或 BLE 回调里阻塞写入 PCM。
