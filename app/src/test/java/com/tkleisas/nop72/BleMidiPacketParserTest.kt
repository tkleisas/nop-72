package com.tkleisas.nop72

import org.junit.Assert.assertEquals
import org.junit.Test

class BleMidiPacketParserTest {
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
    fun parsesFullAndRunningStatusMessages() {
        val events = Events()
        val parser = BleMidiPacketParser(MidiMessageParser(events))
        parser.feed(bytes(0x80, 0x80, 0x90, 60, 100, 0x81, 64, 100))
        assertEquals(listOf("on:60:100", "on:64:100"), events.log)

        parser.feed(bytes(0x80, 0x82, 0x80, 60, 0, 64, 0))
        assertEquals(
            listOf("on:60:100", "on:64:100", "off:60", "off:64"),
            events.log)
    }

    @Test
    fun ignoresInvalidHeadersAndTruncatedPackets() {
        val events = Events()
        val parser = BleMidiPacketParser(MidiMessageParser(events))
        parser.feed(bytes(0x00, 0x80, 0x90, 60, 100))
        parser.feed(bytes(0xc0, 0x80, 0x90, 60, 100))
        parser.feed(bytes(0x80, 0x80, 0x90, 60))
        assertEquals(emptyList<String>(), events.log)
    }

    @Test
    fun parsesControlChangesThroughRunningStatus() {
        val events = Events()
        val parser = BleMidiPacketParser(MidiMessageParser(events))
        parser.feed(bytes(0x80, 0x80, 0x90, 60, 100))
        parser.feed(bytes(0x80, 0x81, 0xb0, 64, 127, 0x82, 0x90, 60, 0))
        parser.feed(bytes(0x80, 0x83, 0xb0, 64, 0))
        assertEquals(listOf("on:60:100", "off:60"), events.log)
    }
}
