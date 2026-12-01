package com.tkleisas.nop72

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class MidiMessageParserTest {
    private class Events : MidiMessageParser.Listener {
        val log = mutableListOf<String>()
        override fun noteOn(note: Int, velocity: Float) {
            log += "on:$note:${(velocity * 127f).toInt()}"
        }
        override fun noteOff(note: Int) {
            log += "off:$note"
        }
        override fun allNotesOff() {
            log += "all"
        }
    }

    private fun bytes(vararg values: Int) =
        ByteArray(values.size) { values[it].toByte() }

    @Test
    fun parsesNotesAndRunningStatus() {
        val events = Events()
        val parser = MidiMessageParser(events)
        parser.feed(bytes(0x90, 60, 100, 64, 80))
        assertEquals(listOf("on:60:100", "on:64:80"), events.log)

        parser.feed(bytes(0x80, 60, 0, 64, 0))
        assertEquals(
            listOf("on:60:100", "on:64:80", "off:60", "off:64"),
            events.log)
    }

    @Test
    fun noteOnVelocityZeroIsNoteOff() {
        val events = Events()
        val parser = MidiMessageParser(events)
        parser.feed(bytes(0x90, 67, 90, 67, 0))
        assertEquals(listOf("on:67:90", "off:67"), events.log)
    }

    @Test
    fun sustainPedalHoldsAndReleasesNotes() {
        val events = Events()
        val parser = MidiMessageParser(events)
        parser.feed(bytes(0x90, 60, 100))
        parser.feed(bytes(0xb0, 64, 127))
        parser.feed(bytes(0x80, 60, 0))
        assertEquals(listOf("on:60:100"), events.log)

        parser.feed(bytes(0xb0, 64, 0))
        assertEquals(listOf("on:60:100", "off:60"), events.log)
    }

    @Test
    fun ignoresRealtimeAndHandlesSplitPackets() {
        val events = Events()
        val parser = MidiMessageParser(events)
        parser.feed(bytes(0x90, 60))
        parser.feed(bytes(0xf8))
        parser.feed(bytes(100))
        assertEquals(listOf("on:60:100"), events.log)
    }

    @Test
    fun allNotesOffClearsTheParser() {
        val events = Events()
        val parser = MidiMessageParser(events)
        parser.feed(bytes(0x90, 60, 100, 64, 100))
        parser.feed(bytes(0xb0, 123, 0))
        assertTrue(events.log.contains("all"))
        assertEquals(2, events.log.count { it.startsWith("off:") })
    }

    @Test
    fun releaseAllSendsEveryHeldNote() {
        val events = Events()
        val parser = MidiMessageParser(events)
        parser.feed(bytes(0x90, 60, 100))
        parser.feed(bytes(0xb0, 64, 127))
        parser.feed(bytes(0x80, 60, 0))
        parser.releaseAll()
        assertTrue(events.log.contains("off:60"))
        assertTrue(events.log.contains("all"))
    }
}
