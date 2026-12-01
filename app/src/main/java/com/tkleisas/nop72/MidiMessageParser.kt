package com.tkleisas.nop72

/**
 * Channel-voice MIDI parser with running status and sustain-pedal handling.
 * Deliberately platform-free so it can be unit tested on the JVM.
 */
class MidiMessageParser(private val listener: Listener) {
    interface Listener {
        fun noteOn(note: Int, velocity: Float)
        fun noteOff(note: Int)
        fun allNotesOff()
    }

    private var runningStatus = 0
    private var needed = 0
    private var have = 0
    private val data = IntArray(2)
    private var sustain = false
    private val held = mutableSetOf<Int>()
    private val sustained = mutableSetOf<Int>()

    fun reset() {
        runningStatus = 0
        needed = 0
        have = 0
        sustain = false
        held.clear()
        sustained.clear()
    }

    fun releaseAll() {
        for (note in held) listener.noteOff(note)
        for (note in sustained) listener.noteOff(note)
        held.clear()
        sustained.clear()
        listener.allNotesOff()
    }

    fun feed(bytes: ByteArray, offset: Int = 0, count: Int = bytes.size) {
        val end = (offset + count).coerceAtMost(bytes.size)
        for (i in offset until end) feedByte(bytes[i].toInt() and 0xff)
    }

    private fun feedByte(value: Int) {
        if (value >= 0xf8) return  // real-time clock/active sensing

        if (value and 0x80 != 0) {
            runningStatus = 0
            have = 0
            if (value >= 0xf0) {
                needed = 0
                return
            }
            runningStatus = value
            needed = when (value and 0xf0) {
                0x80, 0x90, 0xa0, 0xb0, 0xe0 -> 2
                0xc0, 0xd0 -> 1
                else -> 0
            }
            return
        }

        if (runningStatus == 0 || needed == 0) return
        data[have++] = value
        if (have == needed) {
            dispatch(runningStatus, data)
            have = 0
        }
    }

    private fun dispatch(status: Int, payload: IntArray) {
        when (status and 0xf0) {
            0x90 -> {
                if (payload[1] == 0) {
                    noteOff(payload[0])
                } else {
                    noteOn(payload[0], payload[1])
                }
            }
            0x80 -> noteOff(payload[0])
            0xb0 -> controlChange(payload[0], payload[1])
            else -> Unit
        }
    }

    private fun noteOn(note: Int, velocity: Int) {
        if (note !in 0..127) return
        if (!held.add(note)) return
        sustained.remove(note)
        listener.noteOn(note, (velocity.coerceIn(1, 127) / 127.0f))
    }

    private fun noteOff(note: Int) {
        if (!held.remove(note)) return
        if (sustain) {
            sustained.add(note)
        } else {
            listener.noteOff(note)
        }
    }

    private fun controlChange(controller: Int, value: Int) {
        when (controller) {
            64 -> {
                val down = value >= 64
                if (!down && sustain) {
                    for (note in sustained) listener.noteOff(note)
                    sustained.clear()
                }
                sustain = down
            }
            120, 123 -> {
                releaseAll()
            }
        }
    }
}
