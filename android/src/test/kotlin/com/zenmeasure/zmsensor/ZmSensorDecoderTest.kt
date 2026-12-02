package com.zenmeasure.zmsensor

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Test

class ZmSensorDecoderTest {
    private fun hex(s: String): ByteArray =
        s.chunked(2).map { it.toInt(16).toByte() }.toByteArray()

    private fun hasNativeBridge(): Boolean =
        try {
            ZmSensorBridge.nativeApiVersion() == ZmSensorBridge.API_VERSION
        } catch (_: Throwable) {
            false
        }

    @Test
    fun readingConversionsWorkWithoutNative() {
        val u202 = ZmReading(
            model = ZmModel.MOT_U202,
            modelName = "MOT-U202",
            validMask = ZmSensorBridge.HAS_TEMPERATURE or ZmSensorBridge.HAS_BATTERY_PCT,
            temperatureCenti = 1762,
            humidityCenti = null,
            batteryPct = 100,
            batteryMv = null,
        )
        assertEquals(17.62, u202.temperatureC!!, 0.001)
        assertNull(u202.humidityPct)
        assertEquals(7, ZmSensorDecoder.macToAddr7("AA:BB:CC:DD:EE:FF")?.size)
        assertNull(ZmSensorDecoder.macToAddr7("A:BB:CC:DD:EE:FF"))
        assertNull(ZmSensorDecoder.macToAddr7("+1:BB:CC:DD:EE:FF"))
        assertNull(ZmSensorDecoder.macToAddr7("-1:BB:CC:DD:EE:FF"))
        assertNull(ZmSensorDecoder.macToAddr7("1FF:BB:CC:DD:EE:FF"))
        assertNull(ZmSensorDecoder.macToAddr7("GG:BB:CC:DD:EE:FF"))
    }

    @Test
    fun nativeBlackBoxVectorsDecodeWhenHostJniPresent() {
        val jniReady = hasNativeBridge()
        if (System.getenv("ZM_REQUIRE_JNI") == "1") {
            assertTrue("ZM_REQUIRE_JNI=1 set, but host JNI library failed to load", jniReady)
        } else {
            assumeTrue("Host JNI library not loaded on java.library.path", jniReady)
        }

        val u202 = ZmSensorDecoder.parseAdvertisement(
            hex("020106030209181716c4c1000000000001ee0be206000000000364e206a000")
        )
        assertNotNull(u202)
        assertEquals(ZmModel.MOT_U202, u202!!.model)
        assertEquals("MOT-U202", u202.modelName)
        assertEquals(1762, u202.temperatureCenti)
        assertNull(u202.humidityCenti)
        assertEquals(100, u202.batteryPct)

        val decoder = ZmSensorDecoder()
        val c122 = decoder.feed(
            hex("02010603085a4d1116fe95ffff4614112233445566c7001964")
        )
        assertNotNull(c122)
        assertEquals(ZmModel.MHO_C122, c122!!.model)
        assertEquals(1990, c122.temperatureCenti)
        assertEquals(2500, c122.humidityCenti)
        assertEquals(100, c122.batteryPct)

        assertNull(decoder.feed(hex("0201060509466f6c6f")))
    }
}
