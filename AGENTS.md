# Agent Instructions (`zm-sensor-aipassport-kit`)

**STOP before asking questions, recommending a platform, or writing code.**

1. **Mandatory Skill First**: Read [`skills/zm-ble-sensor/SKILL.md`](skills/zm-ble-sensor/SKILL.md) (or [`skills/zm-ble-sensor/SKILL.zh_CN.md`](skills/zm-ble-sensor/SKILL.zh_CN.md) for Chinese requests) **in full** before doing anything else.
2. **Non-negotiable Two-Step Pre-Coding Gate (No Platform Bias)**:
   - **Step 1 (Platform A–F)**: If the target platform is not explicitly confirmed, ask **only** for the platform first (**A**: FoloToy AI Passport, **B**: Standalone ESP-IDF, **C**: ARM MCU, **D**: Python Host, **E**: Android, **F**: iOS) — never pre-select or mark any option as "(Recommended)".
   - **Step 2 (Hardware Check)**: After the platform is locked, if hardware availability is unstated, ask in a **separate turn** (**1. Yes, live BLE / 2. No, mock data labeled DEMO / 3. No, placeholder only**) — never assume a physical sensor is present.
3. **Prebuilt SDK Only**: Never reverse-engineer or hand-parse raw BLE payloads; always use the prebuilt SDK APIs (`zm_sensor.h`, `zm_scanner.h`, `python/zm_sensor.py`, or `ZmSensorDecoder`), and always check field validity (`MOT-U202` has no humidity).
4. **Offline Self-Contained Scope**: Only **A / B** can integrate offline from `skills/zm-ble-sensor/` alone (`assets/zm_sensor/`); **C / D / E / F** require the full repository or GitHub Releases artifacts.
