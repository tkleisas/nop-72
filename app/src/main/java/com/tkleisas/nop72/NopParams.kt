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
