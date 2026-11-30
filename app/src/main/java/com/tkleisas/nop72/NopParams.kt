package com.tkleisas.nop72

import kotlin.math.pow

/** Normalized encoder (0..1) to engine-parameter mapping. */
internal object NopParams {
    fun pitch(v: Float): Float = -24f + 48f * v.coerceIn(0f, 1f)

    fun level(v: Float): Float = v.coerceIn(0f, 1f)

    fun attack(v: Float): Float = 0.001f * 2000f.pow(v.coerceIn(0f, 1f))

    fun release(v: Float): Float = 0.005f * 800f.pow(v.coerceIn(0f, 1f))

    fun value(index: Int, v: Float): Float = when (index) {
        0 -> pitch(v)
        1 -> level(v)
        2 -> attack(v)
        3 -> release(v)
        else -> 0f
    }

    fun attackMs(v: Float): Float = attack(v) * 1000f

    fun releaseMs(v: Float): Float = release(v) * 1000f
}
