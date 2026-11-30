"""Black-box integration test for Python ctypes binding + prebuilt host library."""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "python"))

from mmc_sensor import (
    MmcModel,
    MmcSensorDecoder,
    parse_advertisement,
    parse_service_data,
)


def main() -> None:
    # Desensitized MOT-U202 raw advertisement -> 17.62 C, 100% battery (no humidity)
    u202_raw = bytes.fromhex(
        "020106030209181716c4c1000000000001ee0be206000000000364e206a000"
    )
    r1 = parse_advertisement(u202_raw)
    assert r1 is not None
    assert r1.model == MmcModel.MOT_U202
    assert r1.model_name == "MOT-U202"
    assert r1.temperature_centi == 1762
    assert r1.temperature_c == 17.62
    assert r1.humidity_centi is None
    assert r1.humidity_pct is None
    assert r1.battery_pct == 100

    # Desensitized MHO-C122 raw advertisement -> 19.90 C, 25.00% RH, 100% battery
    c122_raw = bytes.fromhex(
        "02010604084d4d431116fe95ffff4614112233445566c7001964"
    )
    dec = MmcSensorDecoder()
    r2 = dec.feed(c122_raw)
    assert r2 is not None
    assert r2.model == MmcModel.MHO_C122
    assert r2.model_name == "MHO-C122"
    assert r2.temperature_centi == 1990
    assert r2.humidity_centi == 2500
    assert r2.humidity_pct == 25.0
    assert r2.battery_pct == 100

    # Bleak-style service_data convenience path
    r3 = parse_service_data(0x95FE, bytes.fromhex("ffff4614112233445566c9ff582a"))
    assert r3 is not None
    assert r3.model == MmcModel.MHO_C122
    assert r3.temperature_c == -5.5
    assert r3.humidity_pct == 88.0
    assert r3.battery_pct == 42

    # Unrelated BLE advertisement must return None
    assert parse_advertisement(bytes.fromhex("0201060509466f6c6f")) is None

    print("mmc_sensor Python black-box test: PASS")


if __name__ == "__main__":
    main()
