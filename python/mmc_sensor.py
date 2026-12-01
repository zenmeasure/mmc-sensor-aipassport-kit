"""Python ctypes wrapper for the prebuilt mmc_sensor BLE advertisement parser.

Zero third-party dependencies for decoding; works alongside `bleak` or raw HCI/AD captures.
"""
from __future__ import annotations

import ctypes
import os
import platform
import time
from dataclasses import dataclass
from enum import IntEnum
from pathlib import Path
from typing import Optional

MMC_SENSOR_API_VERSION = 0x010000

MMC_SENSOR_HAS_TEMPERATURE = 1 << 0
MMC_SENSOR_HAS_HUMIDITY = 1 << 1
MMC_SENSOR_HAS_BATTERY_PCT = 1 << 2
MMC_SENSOR_HAS_BATTERY_MV = 1 << 3


class MmcModel(IntEnum):
    UNKNOWN = 0
    MOT_U202 = 1  # Unicorn Pro2 (temperature + battery)
    MHO_C122 = 2  # Mini6toB (temperature + humidity + battery)


class _CReading(ctypes.Structure):
    _fields_ = [
        ("valid_mask", ctypes.c_uint32),
        ("model", ctypes.c_uint16),
        ("temperature_centi", ctypes.c_int16),
        ("humidity_centi", ctypes.c_uint16),
        ("battery_mv", ctypes.c_uint16),
        ("battery_pct", ctypes.c_uint8),
        ("reserved", ctypes.c_uint8 * 3),
    ]


class _CDecoder(ctypes.Structure):
    _fields_ = [("opaque", ctypes.c_uint64 * 32)]


@dataclass(frozen=True)
class MmcReading:
    model: MmcModel
    model_name: str
    valid_mask: int
    temperature_centi: Optional[int]
    humidity_centi: Optional[int]
    battery_pct: Optional[int]
    battery_mv: Optional[int]

    @property
    def temperature_c(self) -> Optional[float]:
        return None if self.temperature_centi is None else self.temperature_centi / 100.0

    @property
    def humidity_pct(self) -> Optional[float]:
        return None if self.humidity_centi is None else self.humidity_centi / 100.0


def _default_lib_path() -> Path:
    env_path = os.environ.get("MMC_SENSOR_LIB_PATH")
    if env_path:
        return Path(env_path)

    system = platform.system().lower()
    machine = platform.machine().lower()
    if machine in ("amd64", "x86_64"):
        arch = "x64"
    elif machine in ("arm64", "aarch64"):
        arch = "arm64"
    else:
        raise RuntimeError(f"Unsupported CPU architecture: {machine}")

    if system == "windows":
        subdir, filename = f"win-{arch}", "mmc_sensor.dll"
    elif system == "linux":
        subdir, filename = f"linux-{arch}", "libmmc_sensor.so"
    elif system == "darwin":
        subdir, filename = f"macos-{arch}", "libmmc_sensor.dylib"
    else:
        raise RuntimeError(f"Unsupported OS: {system}")

    return Path(__file__).resolve().parent.parent / "lib" / "host" / subdir / filename


_LIB_CACHE: Optional[ctypes.CDLL] = None


def load_library(lib_path: Optional[str | Path] = None) -> ctypes.CDLL:
    global _LIB_CACHE
    if lib_path is None and _LIB_CACHE is not None:
        return _LIB_CACHE

    path = Path(lib_path) if lib_path is not None else _default_lib_path()
    if not path.is_file():
        raise FileNotFoundError(
            f"Prebuilt mmc_sensor library not found at {path}. "
            "Verify lib/host/<os>-<arch>/ exists or set the MMC_SENSOR_LIB_PATH environment variable."
        )

    lib = ctypes.CDLL(str(path))
    lib.mmc_sensor_api_version.argtypes = []
    lib.mmc_sensor_api_version.restype = ctypes.c_uint32

    lib.mmc_sensor_model_name.argtypes = [ctypes.c_uint16]
    lib.mmc_sensor_model_name.restype = ctypes.c_char_p

    lib.mmc_sensor_parse_adv.argtypes = [
        ctypes.POINTER(ctypes.c_uint8),
        ctypes.c_size_t,
        ctypes.POINTER(_CReading),
    ]
    lib.mmc_sensor_parse_adv.restype = ctypes.c_bool

    lib.mmc_sensor_decoder_init.argtypes = [ctypes.POINTER(_CDecoder)]
    lib.mmc_sensor_decoder_init.restype = None

    lib.mmc_sensor_decoder_feed.argtypes = [
        ctypes.POINTER(_CDecoder),
        ctypes.POINTER(ctypes.c_uint8),
        ctypes.POINTER(ctypes.c_uint8),
        ctypes.c_size_t,
        ctypes.c_uint64,
        ctypes.POINTER(_CReading),
    ]
    lib.mmc_sensor_decoder_feed.restype = ctypes.c_bool

    ver = lib.mmc_sensor_api_version()
    if (ver >> 16) != (MMC_SENSOR_API_VERSION >> 16):
        raise RuntimeError(f"Incompatible mmc_sensor library major ABI: 0x{ver:06x}")

    if lib_path is None:
        _LIB_CACHE = lib
    return lib


def _to_reading(lib: ctypes.CDLL, raw: _CReading) -> MmcReading:
    mask = int(raw.valid_mask)
    try:
        model = MmcModel(raw.model)
    except ValueError:
        model = MmcModel.UNKNOWN
    name = lib.mmc_sensor_model_name(raw.model).decode("ascii", errors="replace")
    return MmcReading(
        model=model,
        model_name=name,
        valid_mask=mask,
        temperature_centi=int(raw.temperature_centi) if (mask & MMC_SENSOR_HAS_TEMPERATURE) else None,
        humidity_centi=int(raw.humidity_centi) if (mask & MMC_SENSOR_HAS_HUMIDITY) else None,
        battery_pct=int(raw.battery_pct) if (mask & MMC_SENSOR_HAS_BATTERY_PCT) else None,
        battery_mv=int(raw.battery_mv) if (mask & MMC_SENSOR_HAS_BATTERY_MV) else None,
    )


def build_service_data_ad(uuid16: int, payload: bytes | bytearray) -> bytes:
    """Wrap a Bluetooth SIG 16-bit Service Data entry (AD Type 0x16) for libraries like bleak."""
    if not (0 <= uuid16 <= 0xFFFF):
        raise ValueError("uuid16 must be 0..0xFFFF")
    length = 1 + 2 + len(payload)
    if length > 255:
        raise ValueError("Service Data payload too large for BLE AD structure")
    return bytes([length, 0x16, uuid16 & 0xFF, (uuid16 >> 8) & 0xFF]) + bytes(payload)


def parse_advertisement(ad_data: bytes | bytearray, lib_path: Optional[str | Path] = None) -> Optional[MmcReading]:
    """Parse raw BLE advertising AD bytes and return MmcReading or None."""
    if not ad_data:
        return None
    lib = load_library(lib_path)
    buf = (ctypes.c_uint8 * len(ad_data)).from_buffer_copy(ad_data)
    out = _CReading()
    if not lib.mmc_sensor_parse_adv(buf, len(ad_data), ctypes.byref(out)):
        return None
    return _to_reading(lib, out)


def parse_service_data(
    uuid16: int,
    payload: bytes | bytearray,
    lib_path: Optional[str | Path] = None,
) -> Optional[MmcReading]:
    """Convenience helper for bleak `advertisement_data.service_data` entries."""
    return parse_advertisement(build_service_data_ad(uuid16, payload), lib_path=lib_path)


class MmcSensorDecoder:
    """Stateful decoder wrapper recommended for long-running BLE scanners."""

    def __init__(self, lib_path: Optional[str | Path] = None) -> None:
        self._lib = load_library(lib_path)
        self._ctx = _CDecoder()
        self._lib.mmc_sensor_decoder_init(ctypes.byref(self._ctx))

    def reset(self) -> None:
        self._lib.mmc_sensor_decoder_init(ctypes.byref(self._ctx))

    def feed(
        self,
        ad_data: bytes | bytearray,
        addr7: Optional[bytes | bytearray] = None,
        now_ms: Optional[int] = None,
    ) -> Optional[MmcReading]:
        if not ad_data:
            return None
        ad_buf = (ctypes.c_uint8 * len(ad_data)).from_buffer_copy(ad_data)
        addr_ptr = None
        if addr7 is not None:
            if len(addr7) != 7:
                raise ValueError("addr7 must be exactly 7 bytes (addr_type + 6-byte MAC)")
            addr_buf = (ctypes.c_uint8 * 7).from_buffer_copy(addr7)
            addr_ptr = addr_buf
        ts = int(time.monotonic() * 1000) if now_ms is None else int(now_ms)
        out = _CReading()
        if not self._lib.mmc_sensor_decoder_feed(
            ctypes.byref(self._ctx), addr_ptr, ad_buf, len(ad_data), ts, ctypes.byref(out)
        ):
            return None
        return _to_reading(self._lib, out)

    def feed_service_data(
        self,
        uuid16: int,
        payload: bytes | bytearray,
        addr7: Optional[bytes | bytearray] = None,
        now_ms: Optional[int] = None,
    ) -> Optional[MmcReading]:
        return self.feed(build_service_data_ad(uuid16, payload), addr7=addr7, now_ms=now_ms)
