<p align="right"><a href="prompts.zh_CN.md">简体中文</a> · <strong>English</strong></p>

# Copy-and-Paste Prompts for AI Passport + ZenMeasure (ZM) Sensors

Use these prompts in your AI coding tool inside a `FoloToy/ai-passport` checkout after installing `zm-ble-sensor` alongside the five official `passport-*` skills.

## 1. Desk Comfort Pet (Temperature, Humidity & Low-Battery Mood)
```text
Use $passport-develop and $zm-ble-sensor to build an offline desk comfort companion on a new feature/comfort-pet branch.
Scan nearby MHO-C122 and MOT-U202 sensors (RSSI > -80 dBm, interval scan every 3 minutes, up to 30 seconds per round).
Design an original pixel-art pet UI on the 240x320 screen: happy when 20-26 C and 40-60% RH, shivering when cold, sweating when hot, thirsty when dry, and sleepy/warning when sensor battery <= 15%.
For MOT-U202 (no humidity), base the pet mood on temperature and battery only.
Use UP/DOWN to toggle sensor details (model, MAC last 4 hex, RSSI, battery, last update age) and OK to force an immediate scan.
```

## 2. Multi-Room Monitor (Bind up to 4 Sensors)
```text
Use $passport-develop and $zm-ble-sensor to build a multi-room monitor on a new feature/multi-room branch.
Include a "Discover & Bind" page that scans nearby MOT-U202 and MHO-C122 sensors and lets me bind up to 4 MAC addresses to labels (Living Room, Bedroom, Nursery, Fridge) saved in NVS.
Show one room card per screen (UP/DOWN cycles rooms, OK switches between card view and 4-room overview).
Highlight any room whose reading expired (> 30 min) or whose battery <= 15%.
```

## 3. Dry Box / Guitar Case / 3D Filament Cabinet Alarm
```text
Use $passport-develop and $zm-ble-sensor to build a humidity & temperature guard for my 3D filament dry box using an MHO-C122 sensor on feature/drybox-guard.
Allow setting max humidity threshold (default 35% RH) and low-battery threshold (default 15%) persisted in NVS.
Use hysteresis (clear alert at threshold - 3% RH) and play a gentle audio chime through AI Passport's speaker when triggered; OK mutes the current alarm.
```

## 4. Cold-Chain / Fridge Precision Probe Monitor (MOT-U202)
```text
Use $passport-develop and $zm-ble-sensor to build a fridge/cold-chain monitor specifically filtered to MOT-U202 on feature/fridge-monitor.
Track today's min and max temperature in RAM/NVS, alert if temperature rises above 8.0 C or drops below 2.0 C, and display battery percentage and signal age clearly in a clean high-contrast medical-style UI.
```

## 5. Study / Pomodoro Environment Assistant
```text
Use $passport-develop and $zm-ble-sensor to build a 25/5 Pomodoro focus timer with live desk environment telemetry on feature/env-pomodoro.
Display countdown prominently, with temperature, humidity (if supported by the sensor), and sensor battery along the footer.
Show a subtle dry/hot reminder badge when desk humidity < 35% or temperature > 28 C without interrupting the timer.
```

## 6. 24-Hour Environment Trend Logger (Min/Max & Line Chart)
```text
Use $passport-develop and $zm-ble-sensor to build an offline environment trend logger on a new feature/env-logger branch.
Run an interval scan every 10 minutes to sample nearby sensors' temperature, humidity (if supported), and battery, keeping the last 24 hours of samples in memory/NVS.
Render a clean temperature trend line chart with 24-hour min/max stats on the 240x320 screen, and use UP/DOWN to switch between temperature chart, humidity chart (when supported by the sensor), and sensor status details.
```
