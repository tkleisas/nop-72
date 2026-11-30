package com.tkleisas.nop72

import org.junit.Assert.assertEquals
import org.junit.Test

class NopParamsTest {
    @Test
    fun pitchIsCenteredAtZero() {
        assertEquals(0f, NopParams.pitch(0.5f), 1e-5f)
        assertEquals(-24f, NopParams.pitch(0f), 1e-5f)
        assertEquals(24f, NopParams.pitch(1f), 1e-5f)
    }

    @Test
    fun levelIsClamped() {
        assertEquals(0f, NopParams.level(-1f), 1e-6f)
        assertEquals(1f, NopParams.level(2f), 1e-6f)
        assertEquals(0.37f, NopParams.level(0.37f), 1e-6f)
    }

    @Test
    fun attackCoversTheEngineRange() {
        assertEquals(0.001f, NopParams.attack(0f), 1e-7f)
        assertEquals(2.0f, NopParams.attack(1f), 1e-4f)
        assertEquals(400f, NopParams.attackMs(0.5f), 420f)
    }

    @Test
    fun releaseCoversTheEngineRange() {
        assertEquals(0.005f, NopParams.release(0f), 1e-7f)
        assertEquals(4.0f, NopParams.release(1f), 1e-3f)
    }

    @Test
    fun engineValueDispatchesAndClamps() {
        assertEquals(NopParams.pitch(0.5f), NopParams.value(0, 0.5f), 1e-6f)
        assertEquals(NopParams.attack(0.2f), NopParams.value(2, 0.2f), 1e-6f)
        assertEquals(0f, NopParams.value(9, 0.5f), 1e-6f)
        assertEquals(-24f, NopParams.value(0, -10f), 1e-6f)
    }
}
