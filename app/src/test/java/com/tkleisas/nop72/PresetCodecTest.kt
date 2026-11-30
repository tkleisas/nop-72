package com.tkleisas.nop72

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class PresetCodecTest {
    @Test
    fun roundTripsSixteenNormalizedValues() {
        val values = FloatArray(16) { it / 15f }
        val decoded = PresetCodec.decode(PresetCodec.encode(values))
        assertEquals(16, decoded?.size)
        assertArrayEquals(values, decoded, 1e-5f)
    }

    @Test
    fun rejectsMalformedSnapshots() {
        assertNull(PresetCodec.decode(null))
        assertNull(PresetCodec.decode(""))
        assertNull(PresetCodec.decode("0.1,0.2"))
        assertNull(PresetCodec.decode("not a snapshot"))
    }

    @Test
    fun clampsOutOfRangeValues() {
        val values = FloatArray(16) { if (it == 0) -1f else 2f }
        val decoded = PresetCodec.decode(PresetCodec.encode(values))
        assertEquals(0f, decoded!![0], 1e-6f)
        assertEquals(1f, decoded[1], 1e-6f)
    }
}
