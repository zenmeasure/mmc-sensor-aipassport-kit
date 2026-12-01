package com.zenmeasure.mmcsensor

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Test

class MmcSensorDecoderTest {
    private fun hex(s: String): ByteArray =
        s.chunked(2).map { it.toInt(16).toByte() }.toByteArray()

    private fun hasNativeBridge(): Boolean =
        try {
            MmcSensorBridge.nativeApiVersion() == MmcSensorBridge.API_VERSION
        } catch (_: Throwable) {
            false
        }

    @Test
    fun readingConversionsWorkWithoutNative() {
        val u202 = MmcReading(
            model = MmcModel.MOT_U202,
            modelName = "MOT-U202",
            validMask = MmcSensorBridge.HAS_TEMPERATURE or MmcSensorBridge.HAS_BATTERY_PCT,
            temperatureCenti = 1762,
            humidityCenti = null,
            batteryPct = 100,
            batteryMv = null,
        )
        assertEquals(17.62, u202.temperatureC!!, 0.001)
        assertNull(u202.humidityPct)
        assertEquals(7, MmcSensorDecoder.macToAddr7("AA:BB:CC:DD:EE:FF")?.size)
        assertNull(MmcSensorDecoder.macToAddr7("A:BB:CC:DD:EE:FF"))
        assertNull(MmcSensorDecoder.macToAddr7("+1:BB:CC:DD:EE:FF"))
        assertNull(MmcSensorDecoder.macToAddr7("-1:BB:CC:DD:EE:FF"))
        assertNull(MmcSensorDecoder.macToAddr7("1FF:BB:CC:DD:EE:FF"))
        assertNull(MmcSensorDecoder.macToAddr7("GG:BB:CC:DD:EE:FF"))
    }

    @Test
    fun nativeBlackBoxVectorsDecodeWhenHostJniPresent() {
        val jniReady = hasNativeBridge()
        if (System.getenv("MMC_REQUIRE_JNI") == "1") {
            assertTrue("MMC_REQUIRE_JNI=1 set, but host JNI library failed to load", jniReady)
        } else {
            assumeTrue("Host JNI library not loaded on java.library.path", jniReady)
        }

        val u202 = MmcSensorDecoder.parseAdvertisement(
            hex("020106030209181716c4c1000000000001ee0be206000000000364e206a000")
        )
        assertNotNull(u202)
        assertEquals(MmcModel.MOT_U202, u202!!.model)
        assertEquals("MOT-U202", u202.modelName)
        assertEquals(1762, u202.temperatureCenti)
        assertNull(u202.humidityCenti)
        assertEquals(100, u202.batteryPct)

        val decoder = MmcSensorDecoder()
        val c122 = decoder.feed(
            hex("02010604084d4d431116fe95ffff4614112233445566c7001964")
        )
        assertNotNull(c122)
        assertEquals(MmcModel.MHO_C122, c122!!.model)
        assertEquals(1990, c122.temperatureCenti)
        assertEquals(2500, c122.humidityCenti)
        assertEquals(100, c122.batteryPct)

        assertNull(decoder.feed(hex("0201060509466f6c6f")))
    }
}
