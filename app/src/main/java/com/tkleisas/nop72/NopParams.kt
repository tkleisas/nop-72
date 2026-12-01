package com.tkleisas.nop72

import kotlin.math.pow
import kotlin.math.roundToInt

/** Normalized encoder (0..1) to display/engine values. */
internal object NopParams {
    fun fmAmount(v: Float): Float = v.coerceIn(0f, 1f)

    fun fmRatio(v: Float): Float =
        0.25f * 32f.pow(v.coerceIn(0f, 1f))

    fun fmTopology(v: Float): Int =
        (v.coerceIn(0f, 1f) * 3f).roundToInt()

    fun fmDetune(v: Float): Float =
        (v.coerceIn(0f, 1f) * 2f - 1f) * 0.25f

    fun attack(v: Float): Float =
        0.001f * 2000f.pow(v.coerceIn(0f, 1f))

    fun decay(v: Float): Float =
        0.005f * 400f.pow(v.coerceIn(0f, 1f))

    fun sustain(v: Float): Float = v.coerceIn(0f, 1f)

    fun release(v: Float): Float =
        0.005f * 800f.pow(v.coerceIn(0f, 1f))

    fun fxTime(v: Float): Float =
        0.02f * 50f.pow(v.coerceIn(0f, 1f))

    fun fxFeedback(v: Float): Float = v.coerceIn(0f, 1f) * 0.95f

    fun fxTone(v: Float): Float =
        200f * 60f.pow(v.coerceIn(0f, 1f))

    fun fxMix(v: Float): Float = v.coerceIn(0f, 1f)

    fun lfoRate(v: Float): Float =
        0.05f * 400f.pow(v.coerceIn(0f, 1f))

    fun lfoDepth(v: Float): Float = v.coerceIn(0f, 1f)

    fun lfoShape(v: Float): Int = (v.coerceIn(0f, 1f) * 3f).roundToInt()

    fun lfoDest(v: Float): Int = (v.coerceIn(0f, 1f) * 3f).roundToInt()

    fun fxChorusRate(v: Float): Float =
        0.05f * 100f.pow(v.coerceIn(0f, 1f))

    fun fxDrive(v: Float): Float = v.coerceIn(0f, 1f)

    fun fxCrushBits(v: Float): Float =
        16f - 12f * v.coerceIn(0f, 1f)

    fun fxCrushHold(v: Float): Float =
        1f + 31f * v.coerceIn(0f, 1f)

    fun fxCrushRateHz(v: Float): Float =
        48000f / fxCrushHold(v)

    fun fxAsym(v: Float): Float = v.coerceIn(0f, 1f)

    fun pulseWidth(v: Float): Float = 0.05f + 0.9f * v.coerceIn(0f, 1f)

    fun pulseDetune(v: Float): Float =
        (v.coerceIn(0f, 1f) * 2f - 1f) * 0.35f

    fun pulseSub(v: Float): Float = v.coerceIn(0f, 1f)

    fun pulseTone(v: Float): Float =
        200f * 60f.pow(v.coerceIn(0f, 1f))

    fun stringDamp(v: Float): Float = v.coerceIn(0f, 1f)

    fun stringBright(v: Float): Float = v.coerceIn(0f, 1f)

    fun stringDetune(v: Float): Float =
        (v.coerceIn(0f, 1f) * 2f - 1f) * 0.2f

    fun stringDecay(v: Float): Float =
        0.3f + 5f * v.coerceIn(0f, 1f)

    fun waveShape(v: Float): Float = v.coerceIn(0f, 1f)

    fun waveDetune(v: Float): Float =
        (v.coerceIn(0f, 1f) * 2f - 1f) * 0.35f

    fun waveSub(v: Float): Float = v.coerceIn(0f, 1f)

    fun waveTone(v: Float): Float =
        200f * 60f.pow(v.coerceIn(0f, 1f))

    fun clusterSpread(v: Float): Float = v.coerceIn(0f, 1f)

    fun clusterFifth(v: Float): Float = v.coerceIn(0f, 1f)

    fun clusterTone(v: Float): Float =
        200f * 60f.pow(v.coerceIn(0f, 1f))

    fun clusterOct(v: Float): Float = v.coerceIn(0f, 1f)

    fun noiseColor(v: Float): Float = v.coerceIn(0f, 1f)

    fun noiseCrackle(v: Float): Float = v.coerceIn(0f, 1f)

    fun noiseTone(v: Float): Float =
        200f * 60f.pow(v.coerceIn(0f, 1f))

    fun noiseLevel(v: Float): Float =
        0.1f + 0.9f * v.coerceIn(0f, 1f)

    fun vaShape(v: Float): Float = v.coerceIn(0f, 1f)

    fun vaDetune(v: Float): Float =
        (v.coerceIn(0f, 1f) * 2f - 1f) * 0.5f

    fun vaCutoff(v: Float): Float =
        40f * 450f.pow(v.coerceIn(0f, 1f))

    fun vaRes(v: Float): Float = v.coerceIn(0f, 1f)

    fun drumTune(v: Float): Float = 0.5f + 1.5f * v.coerceIn(0f, 1f)

    fun drumDecay(v: Float): Float =
        0.02f * 75f.pow(v.coerceIn(0f, 1f))

    fun drumTone(v: Float): Float =
        200f * 60f.pow(v.coerceIn(0f, 1f))

    fun drumNoise(v: Float): Float = v.coerceIn(0f, 1f)

    fun seqBpm(v: Float): Float = 40f + 200f * v.coerceIn(0f, 1f)

    fun seqBars(v: Float): Int =
        1 + (v.coerceIn(0f, 1f) * 3f).roundToInt()

    fun seqRateIndex(v: Float): Int =
        (v.coerceIn(0f, 1f) * 3f).roundToInt().coerceIn(0, 3)

    fun seqOctaves(v: Float): Int =
        1 + (v.coerceIn(0f, 1f) * 3f).roundToInt()

    fun seqVelocity(v: Float): Float =
        0.1f + 0.9f * v.coerceIn(0f, 1f)

    fun seqGate(v: Float): Float =
        0.05f + 0.95f * v.coerceIn(0f, 1f)

    fun seqSwing(v: Float): Float = 0.6f * v.coerceIn(0f, 1f)

    fun seqDensity(v: Float): Float =
        0.05f + 0.95f * v.coerceIn(0f, 1f)

    fun drumValue(page: Int, index: Int, v: Float): Float {
        val n = v.coerceIn(0f, 1f)
        return when (page) {
            0 -> when (index) {
                0 -> drumTune(n)
                1 -> drumDecay(n)
                2 -> drumTone(n)
                3 -> drumNoise(n)
                else -> 0f
            }
            1 -> when (index) {
                0 -> attack(n)
                1 -> decay(n)
                2 -> sustain(n)
                3 -> release(n)
                else -> 0f
            }
            2 -> when (index) {
                0 -> fxTime(n)
                1 -> fxFeedback(n)
                2 -> fxTone(n)
                3 -> fxMix(n)
                else -> 0f
            }
            else -> when (index) {
                0 -> lfoRate(n)
                1 -> lfoDepth(n)
                2 -> lfoShape(n).toFloat()
                3 -> lfoDest(n).toFloat()
                else -> 0f
            }
        }
    }

    fun value(page: Int, index: Int, v: Float): Float {
        val n = v.coerceIn(0f, 1f)
        return when (page) {
            0 -> when (index) {
                0 -> fmAmount(n)
                1 -> fmRatio(n)
                2 -> fmTopology(n).toFloat()
                3 -> fmDetune(n)
                else -> 0f
            }
            1 -> when (index) {
                0 -> attack(n)
                1 -> decay(n)
                2 -> sustain(n)
                3 -> release(n)
                else -> 0f
            }
            2 -> when (index) {
                0 -> fxTime(n)
                1 -> fxFeedback(n)
                2 -> fxTone(n)
                3 -> fxMix(n)
                else -> 0f
            }
            3 -> when (index) {
                0 -> lfoRate(n)
                1 -> lfoDepth(n)
                2 -> lfoShape(n).toFloat()
                3 -> lfoDest(n).toFloat()
                else -> 0f
            }
            else -> 0f
        }
    }

    fun attackMs(v: Float): Float = attack(v) * 1000f

    fun decayMs(v: Float): Float = decay(v) * 1000f

    fun releaseMs(v: Float): Float = release(v) * 1000f

    fun fxTimeMs(v: Float): Float = fxTime(v) * 1000f
}
