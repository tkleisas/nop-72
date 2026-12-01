package com.tkleisas.nop72

/**
 * Strips BLE-MIDI timestamp headers and forwards channel-voice messages to a
 * MidiMessageParser. Packet header: 10xxxxxx, followed by 1xxxxxxx timestamp
 * bytes and MIDI status/data. Running status uses the last status.
 */
class BleMidiPacketParser(private val midi: MidiMessageParser) {
    private var lastStatus = 0

    fun feed(packet: ByteArray) {
        if (packet.isEmpty()) return
        val header = packet[0].toInt() and 0xff
        if (header and 0x80 == 0 || header and 0x40 != 0) return

        var index = 1
        while (index < packet.size) {
            val byte = packet[index].toInt() and 0xff
            var status = lastStatus
            if (byte and 0x80 != 0) {
                if (index + 1 >= packet.size) break
                val next = packet[index + 1].toInt() and 0xff
                if (next and 0x80 != 0) {
                    index++  // timestamp
                    status = packet[index].toInt() and 0xff
                    index++
                    if (status >= 0xf0) {
                        if (status == 0xf0) return  // SysEx: ignore rest
                        if (status >= 0xf8) {
                            midi.feed(byteArrayOf(status.toByte()))
                        }
                        continue
                    }
                    lastStatus = status
                } else {
                    index++  // timestamp before running-status data
                    if (status == 0) break
                }
            } else if (status == 0) {
                index++
                continue
            }

            val dataLength = when (status and 0xf0) {
                0x80, 0x90, 0xa0, 0xb0, 0xe0 -> 2
                0xc0, 0xd0 -> 1
                else -> 0
            }
            if (dataLength == 0 || index + dataLength > packet.size) break
            val message = ByteArray(dataLength + 1)
            message[0] = status.toByte()
            for (i in 0 until dataLength) {
                message[i + 1] = packet[index + i]
            }
            midi.feed(message)
            index += dataLength
        }
    }

    fun reset() {
        lastStatus = 0
        midi.reset()
    }
}
