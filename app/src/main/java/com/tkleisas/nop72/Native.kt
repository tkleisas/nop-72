package com.tkleisas.nop72

import android.graphics.Bitmap

/**
 * Thin bridge to the shared C++ core. No musical logic lives here: this
 * object forwards gestures and blits the 640x320 screen bitmap.
 */
class Native : AutoCloseable {
    private var handle: Long = nativeCreate()

    fun start() {
        if (handle != 0L) nativeStart(handle)
    }

    fun stop() {
        if (handle != 0L) nativeStop(handle)
    }

    fun draw(bitmap: Bitmap) {
        if (handle != 0L) nativeDraw(handle, bitmap)
    }

    fun noteOn(note: Int, velocity: Float) {
        if (handle != 0L) nativeNoteOn(handle, note, velocity)
    }

    fun noteOff(note: Int) {
        if (handle != 0L) nativeNoteOff(handle, note)
    }

    fun allNotesOff() {
        if (handle != 0L) nativeAllNotesOff(handle)
    }

    fun setParam(index: Int, value: Float) {
        if (handle != 0L) nativeSetParam(handle, index, value)
    }

    fun setMasterGain(value: Float) {
        if (handle != 0L) nativeSetMasterGain(handle, value)
    }

    override fun close() {
        val old = handle
        handle = 0L
        if (old != 0L) nativeDestroy(old)
    }

    private external fun nativeCreate(): Long
    private external fun nativeDestroy(handle: Long)
    private external fun nativeStart(handle: Long)
    private external fun nativeStop(handle: Long)
    private external fun nativeDraw(handle: Long, bitmap: Bitmap)
    private external fun nativeNoteOn(handle: Long, note: Int, velocity: Float)
    private external fun nativeNoteOff(handle: Long, note: Int)
    private external fun nativeAllNotesOff(handle: Long)
    private external fun nativeSetParam(handle: Long, index: Int, value: Float)
    private external fun nativeSetMasterGain(handle: Long, value: Float)

    companion object {
        init {
            System.loadLibrary("nop72")
        }
    }
}
