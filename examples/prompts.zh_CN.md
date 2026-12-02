<p align="right"><strong>简体中文</strong> · <a href="prompts.md">English</a></p>

# 开箱即用的场景 Prompt 模板（AI Passport + ZenMeasure 传感器）

在 `FoloToy/ai-passport` 仓库中，确保官方 5 个 `passport-*` Skill 和本仓库的 `zm-ble-sensor` Skill 都已安装，复制下面任意一段 Prompt 发给 AI 即可开始开发。

## 1. 桌面舒适度电子宠物（温湿度 + 低电量表情联动）
```text
请配合 $passport-develop 和 $zm-ble-sensor，在新的 feature/comfort-pet 分支上做一个离线桌面舒适度电子宠物应用。
自动就近扫描附近的 MHO-C122 和 MOT-U202 传感器（RSSI > -80 dBm，每 3 分钟间歇扫描一次、单次最多 30 秒，收到数据即停）。
在 240×320 屏幕上独立设计一套可爱的电子宠物 UI：
- 温度 20~26°C 且湿度 40~60% 时宠物开心；过冷发抖、过热冒汗、过干口渴；传感器电量 <= 15% 时提示“快给传感器换电池”；
- 若扫到的是纯温度型号 MOT-U202（无湿度），则仅依据温度和电量切换表情，不显示假湿度；
- 短按 UP/DOWN 查看传感器详情（型号、MAC 后 4 位、RSSI、电量、上次更新时间），短按 OK 立即手动扫描一次。
```

## 2. 多房间温湿度看板（最多绑定 4 个传感器）
```text
请配合 $passport-develop 和 $zm-ble-sensor，在新的 feature/multi-room 分支上做一个多房间监控看板。
提供一个“扫描与绑定”页面，列出附近发现的 MOT-U202 / MHO-C122 传感器（显示型号、MAC 后 4 位、信号强度），允许我绑定最多 4 个传感器并分配房间名（客厅、卧室、婴儿房、冰箱）持久化到 NVS。
主界面支持 UP/DOWN 切换单个房间卡片，短按 OK 切换四宫格总览；任意房间超过 30 分钟无更新或电量 <= 15% 时高亮提醒。
```

## 3. 防潮箱 / 3D 打印耗材箱 / 乐器箱超湿语音告警器
```text
请配合 $passport-develop 和 $zm-ble-sensor，在 feature/drybox-guard 分支上基于 MHO-C122 做一个耗材干燥箱监控告警器。
支持按键设置最高湿度阈值（默认 35% RH）和低电阈值（默认 15%）并保存到 NVS。
采用滞回防抖（回落到阈值 - 3% 才解除告警），超湿时亮屏并通过 AI Passport 扬声器播放提示音，短按 OK 静音当前告警。
```

## 4. 冰箱 / 药品冷链温度监控（专配 MOT-U202 独角兽 Pro2）
```text
请配合 $passport-develop 和 $zm-ble-sensor，在 feature/fridge-monitor 分支上做一个仅过滤 MOT-U202 的冰箱/药品冷藏温度监控仪。
实时显示当前温度（保留两位小数）、电池电量、信号新鲜度以及今日最高/最低温度记录；当温度高于 8.0°C 或低于 2.0°C 时触发醒目视觉+声音告警。
```

## 5. 专注番茄钟 + 桌面环境伴侣
```text
请配合 $passport-develop 和 $zm-ble-sensor，在 feature/env-pomodoro 分支上做一个 25/5 分钟番茄钟，并在底部状态栏展示附近 ZenMeasure 传感器的实时温湿度与电量。
当桌面湿度低于 35% 或温度高于 28°C 时显示柔和的环境提醒徽章，不打断倒计时；支持自定义时长持久化到 NVS。
```

## 6. 极简环境趋势记录仪（24 小时极值与折线图）
```text
请配合 $passport-develop 和 $zm-ble-sensor，在 feature/env-logger 分支上做一个离线环境记录仪。
每 10 分钟间歇采集一次附近传感器的温湿度和电量，保留最近 24 小时的采样点并在屏幕上绘制简洁的温度趋势折线图与最高/最低值统计，短按 UP/DOWN 切换温度图、湿度图（若传感器支持）与传感器状态页。
```
