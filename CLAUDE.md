# Claude Code Instructions

Follow [`AGENTS.md`](AGENTS.md) strictly before answering, asking questions, or writing code:

1. Read [`skills/zm-ble-sensor/SKILL.md`](skills/zm-ble-sensor/SKILL.md) (or [`skills/zm-ble-sensor/SKILL.zh_CN.md`](skills/zm-ble-sensor/SKILL.zh_CN.md) for Chinese requests) in full first.
2. Enforce the sequential **two-step pre-coding gate** without platform bias: confirm platform (**A–F**) first, then confirm physical hardware / mock / placeholder (**1–3**) in a separate turn before writing any code.
3. Always use the prebuilt `zm_sensor` SDK APIs (`zm_sensor.h`, `python/zm_sensor.py`, `ZmSensorDecoder`) and verify field validity (`MOT-U202` has no humidity).
