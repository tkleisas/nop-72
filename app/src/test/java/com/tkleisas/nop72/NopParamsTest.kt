package com.tkleisas.nop72

import org.junit.Assert.assertEquals
import org.junit.Test

class NopParamsTest {
    @Test
    fun fmRangeIsCenteredAndBounded() {
        assertEquals(0f, NopParams.fmAmount(-1f), 1e-6f)
        assertEquals(1f, NopParams.fmAmount(2f), 1e-6f)
        assertEquals(1.4142135f, NopParams.fmRatio(0.5f), 1e-4f)
        assertEquals(0, NopParams.fmTopology(0.1f))
        assertEquals(3, NopParams.fmTopology(0.9f))
        assertEquals(0f, NopParams.fmDetune(0.5f), 1e-6f)
        assertEquals(-0.25f, NopParams.fmDetune(0f), 1e-6f)
    }

    @Test
    fun envelopeCoversTheEngineRange() {
        assertEquals(0.001f, NopParams.attack(0f), 1e-7f)
        assertEquals(2.0f, NopParams.attack(1f), 1e-4f)
        assertEquals(0.005f, NopParams.decay(0f), 1e-7f)
        assertEquals(2.0f, NopParams.decay(1f), 1e-4f)
        assertEquals(0f, NopParams.sustain(0f), 1e-6f)
        assertEquals(1f, NopParams.sustain(1f), 1e-6f)
        assertEquals(4.0f, NopParams.release(1f), 1e-3f)
    }

    @Test
    fun fxAndLfoUseTheSameRanges() {
        assertEquals(0.02f, NopParams.fxTime(0f), 1e-6f)
        assertEquals(1.0f, NopParams.fxTime(1f), 1e-3f)
        assertEquals(0.95f, NopParams.fxFeedback(1f), 1e-6f)
        assertEquals(0.05f, NopParams.lfoRate(0f), 1e-6f)
        assertEquals(20f, NopParams.lfoRate(1f), 1e-3f)
        assertEquals(3, NopParams.lfoShape(1f))
        assertEquals(3, NopParams.lfoDest(1f))
    }

    @Test
    fun pulseAndStringRangesMatchTheCore() {
        assertEquals(0.5f, NopParams.pulseWidth(0.5f), 1e-6f)
        assertEquals(0f, NopParams.pulseDetune(0.5f), 1e-6f)
        assertEquals(0.35f, NopParams.pulseDetune(1f), 1e-6f)
        assertEquals(200f, NopParams.pulseTone(0f), 1e-4f)
        assertEquals(12000f, NopParams.pulseTone(1f), 2f)
        assertEquals(0.3f, NopParams.stringDecay(0f), 1e-6f)
        assertEquals(5.3f, NopParams.stringDecay(1f), 1e-5f)
        assertEquals(0.2f, NopParams.stringDetune(1f), 1e-6f)
    }

    @Test
    fun waveClusterNoiseRangesMatchTheCore() {
        assertEquals(0.35f, NopParams.waveDetune(1f), 1e-6f)
        assertEquals(0.5f, NopParams.waveShape(0.5f), 1e-6f)
        assertEquals(200f, NopParams.noiseTone(0f), 1e-4f)
        assertEquals(0.1f, NopParams.noiseLevel(0f), 1e-6f)
        assertEquals(1f, NopParams.noiseLevel(1f), 1e-6f)
        assertEquals(0.5f, NopParams.clusterSpread(0.5f), 1e-6f)
        assertEquals(1f, NopParams.clusterOct(1f), 1e-6f)
    }

    @Test
    fun voltRangesMatchTheCore() {
        assertEquals(0.25f, NopParams.vaShape(0.25f), 1e-6f)
        assertEquals(0.5f, NopParams.vaDetune(1f), 1e-6f)
        assertEquals(-0.5f, NopParams.vaDetune(0f), 1e-6f)
        assertEquals(40f, NopParams.vaCutoff(0f), 1e-4f)
        assertEquals(18000f, NopParams.vaCutoff(1f), 1e-2f)
        assertEquals(0.7f, NopParams.vaRes(0.7f), 1e-6f)
    }

    @Test
    fun insertFxRangesMatchTheCore() {
        assertEquals(0.05f, NopParams.fxChorusRate(0f), 1e-6f)
        assertEquals(5f, NopParams.fxChorusRate(1f), 1e-4f)
        assertEquals(0.4f, NopParams.fxDrive(0.4f), 1e-6f)
        assertEquals(0.7f, NopParams.fxAsym(0.7f), 1e-6f)
    }

    @Test
    fun sequencerRangesMatchTheCore() {
        assertEquals(120f, NopParams.seqBpm(0.4f), 1e-5f)
        assertEquals(40f, NopParams.seqBpm(0f), 1e-5f)
        assertEquals(4, NopParams.seqBars(1f))
        assertEquals(1, NopParams.seqBars(0f))
        assertEquals(1, NopParams.seqRateIndex(0.33f))
        assertEquals(3, NopParams.seqRateIndex(1f))
        assertEquals(2, NopParams.seqOctaves(0.34f))
        assertEquals(0.82f, NopParams.seqVelocity(0.8f), 1e-5f)
        assertEquals(0.525f, NopParams.seqGate(0.5f), 1e-5f)
        assertEquals(0.3f, NopParams.seqSwing(0.5f), 1e-5f)
        assertEquals(0.525f, NopParams.seqDensity(0.5f), 1e-5f)
    }

    @Test
    fun drumRangesMatchTheCore() {
        assertEquals(1.25f, NopParams.drumTune(0.5f), 1e-5f)
        assertEquals(0.02f, NopParams.drumDecay(0f), 1e-6f)
        assertEquals(1.5f, NopParams.drumDecay(1f), 1e-3f)
        assertEquals(200f, NopParams.drumTone(0f), 1e-3f)
        assertEquals(1f, NopParams.drumNoise(1f), 1e-6f)
        assertEquals(NopParams.drumTone(0.5f),
            NopParams.drumValue(0, 2, 0.5f), 1e-6f)
    }

    @Test
    fun pageDispatchAndClamping() {
        assertEquals(NopParams.fmRatio(0.5f), NopParams.value(0, 1, 0.5f), 1e-6f)
        assertEquals(NopParams.attack(0.2f), NopParams.value(1, 0, 0.2f), 1e-6f)
        assertEquals(0f, NopParams.value(9, 0, 0.5f), 1e-6f)
        assertEquals(0f, NopParams.value(0, 0, -10f), 1e-6f)
    }
}
