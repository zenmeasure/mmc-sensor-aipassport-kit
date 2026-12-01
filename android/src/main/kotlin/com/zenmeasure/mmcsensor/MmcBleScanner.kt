package com.zenmeasure.mmcsensor

import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings

/**
 * Lightweight passive BLE scanner helper for Android.
 * Caller must ensure BLUETOOTH_SCAN (API 31+) or ACCESS_FINE_LOCATION (API <= 30) is granted.
 */
class MmcBleScanner(
    private val adapter: BluetoothAdapter,
    private val onReading: (deviceAddress: String, rssi: Int, reading: MmcReading) -> Unit,
) {
    private val decoder = MmcSensorDecoder()
    private var scanning = false

    private val callback = object : ScanCallback() {
        override fun onScanResult(callbackType: Int, result: ScanResult) {
            val rawBytes = result.scanRecord?.bytes ?: return
            val addr = result.device?.address ?: return
            val reading = decoder.feed(
                adData = rawBytes,
                addr7 = MmcSensorDecoder.macToAddr7(addr, 0),
                nowMs = System.currentTimeMillis(),
            ) ?: return
            onReading(addr, result.rssi, reading)
        }
    }

    @SuppressLint("MissingPermission")
    fun start(lowLatency: Boolean = false) {
        if (scanning) return
        val scanner = adapter.bluetoothLeScanner ?: return
        val mode = if (lowLatency) ScanSettings.SCAN_MODE_LOW_LATENCY else ScanSettings.SCAN_MODE_LOW_POWER
        val settings = ScanSettings.Builder()
            .setScanMode(mode)
            .build()
        scanner.startScan(null, settings, callback)
        scanning = true
    }

    @SuppressLint("MissingPermission")
    fun stop() {
        if (!scanning) return
        adapter.bluetoothLeScanner?.stopScan(callback)
        scanning = false
    }
}
