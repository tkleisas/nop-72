package com.tkleisas.nop72

import java.util.Locale

/** Stable text form for the eight user snapshots (16 normalized values). */
internal object PresetCodec {
    const val kValues = 16

    fun encode(values: FloatArray): String {
        require(values.size == kValues) { "snapshot must have 16 values" }
        return values.joinToString(",") {
            String.format(Locale.US, "%.6f", it.coerceIn(0f, 1f))
        }
    }

    fun decode(text: String?): FloatArray? {
        if (text.isNullOrBlank()) return null
        val parts = text.split(',')
        if (parts.size != kValues) return null
        val out = FloatArray(kValues)
        for (i in 0 until kValues) {
            val value = parts[i].trim().toFloatOrNull() ?: return null
            out[i] = value.coerceIn(0f, 1f)
        }
        return out
    }
}
