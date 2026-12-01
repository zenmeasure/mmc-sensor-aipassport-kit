package com.zenmeasure.mmcsensor

enum class MmcModel(val code: Int) {
    UNKNOWN(0),
    MOT_U202(1),
    MHO_C122(2);

    companion object {
        fun fromCode(code: Int): MmcModel = entries.firstOrNull { it.code == code } ?: UNKNOWN
    }
}

data class MmcReading(
    val model: MmcModel,
    val modelName: String,
    val validMask: Int,
    val temperatureCenti: Int?,
    val humidityCenti: Int?,
    val batteryPct: Int?,
    val batteryMv: Int?,
) {
    val temperatureC: Double?
        get() = temperatureCenti?.let { it / 100.0 }

    val humidityPct: Double?
        get() = humidityCenti?.let { it / 100.0 }
}

internal object MmcSensorBridge {
    const val API_VERSION = 0x010000
    const val HAS_TEMPERATURE = 1 shl 0
    const val HAS_HUMIDITY = 1 shl 1
    const val HAS_BATTERY_PCT = 1 shl 2
    const val HAS_BATTERY_MV = 1 shl 3

    init {
        System.loadLibrary("mmc_sensor_jni")
        val ver = nativeApiVersion()
        check((ver ushr 16) == (API_VERSION ushr 16)) {
            "Incompatible mmc_sensor native ABI: 0x${ver.toString(16)}"
        }
    }

    @JvmStatic external fun nativeApiVersion(): Int
    @JvmStatic external fun nativeModelName(model: Int): String
    @JvmStatic external fun nativeDecoderSize(): Int
    @JvmStatic external fun nativeDecoderInit(ctxBytes: ByteArray)
    @JvmStatic external fun nativeParseAdv(adData: ByteArray, outFields: IntArray): Boolean
    @JvmStatic external fun nativeDecoderFeed(
        ctxBytes: ByteArray,
        addr7Bytes: ByteArray?,
        adData: ByteArray,
        nowMs: Long,
        outFields: IntArray,
    ): Boolean

    fun toReading(fields: IntArray): MmcReading {
        val mask = fields[0]
        val modelCode = fields[1]
        return MmcReading(
            model = MmcModel.fromCode(modelCode),
            modelName = nativeModelName(modelCode),
            validMask = mask,
            temperatureCenti = if ((mask and HAS_TEMPERATURE) != 0) fields[2] else null,
            humidityCenti = if ((mask and HAS_HUMIDITY) != 0) fields[3] else null,
            batteryMv = if ((mask and HAS_BATTERY_MV) != 0) fields[4] else null,
            batteryPct = if ((mask and HAS_BATTERY_PCT) != 0) fields[5] else null,
        )
    }
}

/**
 * Stateful decoder wrapper recommended for long-running Android BLE scanners.
 * Not thread-safe on a single instance; use one instance per scanner thread/coroutine.
 */
class MmcSensorDecoder {
    private val ctx = ByteArray(MmcSensorBridge.nativeDecoderSize())
    private val fields = IntArray(6)

    init {
        MmcSensorBridge.nativeDecoderInit(ctx)
    }

    fun reset() {
        MmcSensorBridge.nativeDecoderInit(ctx)
    }

    fun feed(
        adData: ByteArray,
        addr7: ByteArray? = null,
        nowMs: Long = System.currentTimeMillis(),
    ): MmcReading? {
        if (adData.isEmpty()) return null
        if (addr7 != null && addr7.size != 7) {
            throw IllegalArgumentException("addr7 must be exactly 7 bytes (addrType + 6-byte MAC)")
        }
        val ok = MmcSensorBridge.nativeDecoderFeed(ctx, addr7, adData, nowMs, fields)
        return if (ok) MmcSensorBridge.toReading(fields) else null
    }

    companion object {
        @JvmStatic
        fun parseAdvertisement(adData: ByteArray): MmcReading? {
            if (adData.isEmpty()) return null
            val out = IntArray(6)
            val ok = MmcSensorBridge.nativeParseAdv(adData, out)
            return if (ok) MmcSensorBridge.toReading(out) else null
        }

        /** Convert a "AA:BB:CC:DD:EE:FF" MAC string + address type into 7-byte addr7. */
        @JvmStatic
        fun macToAddr7(mac: String, addrType: Int = 0): ByteArray? {
            val parts = mac.split(':')
            if (parts.size != 6) return null
            val out = ByteArray(7)
            out[0] = addrType.toByte()
            for (i in 0 until 6) {
                val part = parts[i]
                if (part.length != 2) return null
                if (!part.all { it in '0'..'9' || it in 'a'..'f' || it in 'A'..'F' }) return null
                val b = part.toIntOrNull(16) ?: return null
                if (b !in 0..255) return null
                out[i + 1] = b.toByte()
            }
            return out
        }
    }
}
