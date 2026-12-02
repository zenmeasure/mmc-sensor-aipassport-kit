"""Example: live BLE scan on Windows / macOS / Linux / Raspberry Pi using bleak + zm_sensor.

Install bleak first:
    pip install bleak

Run:
    python python/examples/scan_bleak.py
"""
from __future__ import annotations

import asyncio
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from bleak import BleakScanner  # type: ignore
from zm_sensor import ZmSensorDecoder


def uuid_str_to_16(uuid_str: str) -> int | None:
    s = uuid_str.lower().strip()
    if len(s) == 4:
        return int(s, 16)
    if len(s) == 36 and s.startswith("0000") and s.endswith("-0000-1000-8000-00805f9b34fb"):
        return int(s[4:8], 16)
    return None


async def main() -> None:
    decoder = ZmSensorDecoder()

    def on_detect(device, adv_data) -> None:
        for uuid_str, payload in (adv_data.service_data or {}).items():
            uuid16 = uuid_str_to_16(uuid_str)
            if uuid16 is None:
                continue
            reading = decoder.feed_service_data(uuid16, payload)
            if reading is not None:
                temp = f"{reading.temperature_c:.2f} C" if reading.temperature_c is not None else "N/A"
                hum = f"{reading.humidity_pct:.1f}%RH" if reading.humidity_pct is not None else "N/A"
                batt = f"{reading.battery_pct}%" if reading.battery_pct is not None else "N/A"
                print(
                    f"[{reading.model_name}] {device.address} "
                    f"RSSI={adv_data.rssi} dBm | "
                    f"Temp={temp} | "
                    f"Humidity={hum} | "
                    f"Battery={batt}"
                )

    print("Scanning for ZenMeasure BLE sensors (MOT-U202 / MHO-C122)... Press Ctrl+C to stop.")
    async with BleakScanner(detection_callback=on_detect):
        while True:
            await asyncio.sleep(1.0)


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        pass
