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

    fun actualParam(index: Int): Float =
        if (handle != 0L) nativeActualParam(handle, index) else 0f

    fun param(index: Int): Float =
        if (handle != 0L) nativeParam(handle, index) else 0f

    fun trackLevel(track: Int): Float =
        if (handle != 0L) nativeTrackLevel(handle, track) else 0f

    fun trackPan(track: Int): Float =
        if (handle != 0L) nativeTrackPan(handle, track) else 0f

    fun armedTrack(): Int =
        if (handle != 0L) nativeArmedTrack(handle) else 0

    fun setMode(mode: Int) {
        if (handle != 0L) nativeSetMode(handle, mode)
    }

    fun setInstrument(instrument: Int) {
        if (handle != 0L) nativeSetInstrument(handle, instrument)
    }

    fun synthEngine(): Int =
        if (handle != 0L) nativeSynthEngine(handle) else 0

    fun setFxType(type: Int) {
        if (handle != 0L) nativeSetFxType(handle, type)
    }

    fun fxType(): Int =
        if (handle != 0L) nativeFxType(handle) else 0

    fun setDrumParam(index: Int, value: Float) {
        if (handle != 0L) nativeSetDrumParam(handle, index, value)
    }

    fun drumParam(index: Int): Float =
        if (handle != 0L) nativeDrumParam(handle, index) else 0f

    fun drumActual(index: Int): Float =
        if (handle != 0L) nativeDrumActual(handle, index) else 0f

    fun setPage(page: Int) {
        if (handle != 0L) nativeSetPage(handle, page)
    }

    fun setTrackLevel(track: Int, value: Float) {
        if (handle != 0L) nativeSetTrackLevel(handle, track, value)
    }

    fun setTrackPan(track: Int, value: Float) {
        if (handle != 0L) nativeSetTrackPan(handle, track, value)
    }

    fun setLiveLevel(value: Float) {
        if (handle != 0L) nativeSetLiveLevel(handle, value)
    }

    fun setMasterLevel(value: Float) {
        if (handle != 0L) nativeSetMasterLevel(handle, value)
    }

    fun masterLevel(): Float =
        if (handle != 0L) nativeMasterLevel(handle) else 0.8f

    fun setArmedTrack(track: Int) {
        if (handle != 0L) nativeSetArmedTrack(handle, track)
    }

    fun play() {
        if (handle != 0L) nativePlay(handle)
    }

    fun transportStop() {
        if (handle != 0L) nativeTransportStop(handle)
    }

    fun record(on: Boolean) {
        if (handle != 0L) nativeRecord(handle, on)
    }

    fun rewind() {
        if (handle != 0L) nativeRewind(handle)
    }

    fun undo() {
        if (handle != 0L) nativeUndo(handle)
    }

    fun tapePosition(): Long =
        if (handle != 0L) nativeTapePosition(handle) else 0L

    fun tapeUsed(track: Int): Long =
        if (handle != 0L) nativeTapeUsed(handle, track) else 0L

    fun tapePlaying(): Boolean =
        handle != 0L && nativeTapePlaying(handle)

    fun tapeRecording(): Boolean =
        handle != 0L && nativeTapeRecording(handle)

    fun setTapeSpeed(value: Float) {
        if (handle != 0L) nativeSetTapeSpeed(handle, value)
    }

    fun tapeSpeed(): Float =
        if (handle != 0L) nativeTapeSpeed(handle) else 1f

    fun setTapeReverse(on: Boolean) {
        if (handle != 0L) nativeSetTapeReverse(handle, on)
    }

    fun tapeReverse(): Boolean =
        handle != 0L && nativeTapeReverse(handle)

    fun setTapeLoop(on: Boolean) {
        if (handle != 0L) nativeSetTapeLoop(handle, on)
    }

    fun tapeLoop(): Boolean =
        handle != 0L && nativeTapeLoop(handle)

    fun setTapeLoopIn(frame: Long) {
        if (handle != 0L) nativeSetTapeLoopIn(handle, frame)
    }

    fun setTapeLoopOut(frame: Long) {
        if (handle != 0L) nativeSetTapeLoopOut(handle, frame)
    }

    fun tapeLoopIn(): Long =
        if (handle != 0L) nativeTapeLoopIn(handle) else 0L

    fun tapeLoopOut(): Long =
        if (handle != 0L) nativeTapeLoopOut(handle) else 0L

    fun tapeStop() {
        if (handle != 0L) nativeTapeStop(handle)
    }

    fun setTapeBits(value: Float) {
        if (handle != 0L) nativeSetTapeBits(handle, value)
    }

    fun tapeBits(): Float =
        if (handle != 0L) nativeTapeBits(handle) else 0f

    fun setTapeBreak(enabled: Boolean) {
        if (handle != 0L) nativeSetTapeBreak(handle, enabled)
    }

    fun tapeBreak(): Boolean =
        handle != 0L && nativeTapeBreak(handle)

    fun lift() {
        if (handle != 0L) nativeLift(handle)
    }

    fun drop() {
        if (handle != 0L) nativeDrop(handle)
    }

    fun split() {
        if (handle != 0L) nativeSplit(handle)
    }

    fun setTrackMute(track: Int, mute: Boolean) {
        if (handle != 0L) nativeSetTrackMute(handle, track, mute)
    }

    fun trackMute(track: Int): Boolean =
        handle != 0L && nativeTrackMute(handle, track)

    fun setTrackSolo(track: Int, solo: Boolean) {
        if (handle != 0L) nativeSetTrackSolo(handle, track, solo)
    }

    fun trackSolo(track: Int): Boolean =
        handle != 0L && nativeTrackSolo(handle, track)

    fun trackAudible(track: Int): Boolean =
        handle != 0L && nativeTrackAudible(handle, track)

    fun setTrackEq(track: Int, value: Float) {
        if (handle != 0L) nativeSetTrackEq(handle, track, value)
    }

    fun trackEq(track: Int): Float =
        if (handle != 0L) nativeTrackEq(handle, track) else 0.5f

    fun setMasterDrive(value: Float) {
        if (handle != 0L) nativeSetMasterDrive(handle, value)
    }

    fun masterDrive(): Float =
        if (handle != 0L) nativeMasterDrive(handle) else 0f

    fun setCompressorThreshold(value: Float) {
        if (handle != 0L) nativeSetCompressorThreshold(handle, value)
    }

    fun compressorThreshold(): Float =
        if (handle != 0L) nativeCompressorThreshold(handle) else 1f

    fun setCompressorRatio(value: Float) {
        if (handle != 0L) nativeSetCompressorRatio(handle, value)
    }

    fun compressorRatio(): Float =
        if (handle != 0L) nativeCompressorRatio(handle) else 0.14f

    fun gainReduction(): Float =
        if (handle != 0L) nativeGainReduction(handle) else 0f

    fun trackMeter(track: Int): Float =
        if (handle != 0L) nativeTrackMeter(handle, track) else 0f

    fun masterMeter(): Float =
        if (handle != 0L) nativeMasterMeter(handle) else 0f

    fun tapeHasClipboard(): Boolean =
        handle != 0L && nativeTapeHasClipboard(handle)

    fun setSeqEnabled(enabled: Boolean) {
        if (handle != 0L) nativeSeqSetEnabled(handle, enabled)
    }

    fun seqEnabled(): Boolean =
        handle != 0L && nativeSeqEnabled(handle)

    fun setSeqType(type: Int) {
        if (handle != 0L) nativeSeqSetType(handle, type)
    }

    fun seqType(): Int =
        if (handle != 0L) nativeSeqType(handle) else 0

    fun setSeqParam(index: Int, value: Float) {
        if (handle != 0L) nativeSeqSetParam(handle, index, value)
    }

    fun seqParam(index: Int): Float =
        if (handle != 0L) nativeSeqParam(handle, index) else 0f

    fun seqBpm(): Float =
        if (handle != 0L) nativeSeqBpm(handle) else 120f

    fun setSeqBpm(bpm: Float) {
        if (handle != 0L) nativeSeqSetBpm(handle, bpm)
    }

    fun setSeqStep(track: Int, step: Int, note: Int) {
        if (handle != 0L) nativeSeqSetStep(handle, track, step, note)
    }

    fun seqStep(track: Int, step: Int): Int =
        if (handle != 0L) nativeSeqStep(handle, track, step) else -1

    fun selectSeqStep(step: Int) {
        if (handle != 0L) nativeSeqSelectStep(handle, step)
    }

    fun seqSelectedStep(): Int =
        if (handle != 0L) nativeSeqSelectedStep(handle) else 0

    fun seqCurrentStep(): Int =
        if (handle != 0L) nativeSeqCurrentStep(handle) else 0

    fun clearSeqPattern(track: Int) {
        if (handle != 0L) nativeSeqClearPattern(handle, track)
    }

    fun setSeqEndlessNote(step: Int, note: Int) {
        if (handle != 0L) nativeSeqSetEndlessNote(handle, step, note)
    }

    fun seqEndlessNote(step: Int): Int =
        if (handle != 0L) nativeSeqEndlessNote(handle, step) else -1

    fun selectSeqEndlessStep(step: Int) {
        if (handle != 0L) nativeSeqSelectEndlessStep(handle, step)
    }

    fun seqEndlessSelectedStep(): Int =
        if (handle != 0L) nativeSeqEndlessSelectedStep(handle) else 0

    fun setSeqRecording(recording: Boolean) {
        if (handle != 0L) nativeSeqSetRecording(handle, recording)
    }

    fun seqRecording(): Boolean =
        handle != 0L && nativeSeqRecording(handle)

    fun clearSeqEndless() {
        if (handle != 0L) nativeSeqClearEndless(handle)
    }

    fun seqHeldCount(): Int =
        if (handle != 0L) nativeSeqHeldCount(handle) else 0

    fun seqHeldNote(index: Int): Int =
        if (handle != 0L) nativeSeqHeldNote(handle, index) else -1

    fun setDrumPad(pad: Int) {
        if (handle != 0L) nativeSetDrumPad(handle, pad)
    }

    fun loadDrumSample(pad: Int, path: String): Boolean =
        handle != 0L && nativeLoadDrumSample(handle, pad, path)

    fun clearDrumSample(pad: Int) {
        if (handle != 0L) nativeClearDrumSample(handle, pad)
    }

    fun drumSampleLoaded(pad: Int): Boolean =
        handle != 0L && nativeDrumSampleLoaded(handle, pad)

    fun drumSampleName(pad: Int): String =
        if (handle != 0L) nativeDrumSampleName(handle, pad) else ""

    fun saveProject(path: String): Boolean =
        handle != 0L && nativeSaveProject(handle, path)

    fun loadProject(path: String): Boolean =
        handle != 0L && nativeLoadProject(handle, path)

    fun journalRecovered(): Boolean =
        handle != 0L && nativeJournalRecovered(handle)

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
    private external fun nativeActualParam(handle: Long, index: Int): Float
    private external fun nativeParam(handle: Long, index: Int): Float
    private external fun nativeTrackLevel(handle: Long, track: Int): Float
    private external fun nativeTrackPan(handle: Long, track: Int): Float
    private external fun nativeArmedTrack(handle: Long): Int
    private external fun nativeSetMode(handle: Long, mode: Int)
    private external fun nativeSetInstrument(handle: Long, instrument: Int)
    private external fun nativeSynthEngine(handle: Long): Int
    private external fun nativeSetFxType(handle: Long, type: Int)
    private external fun nativeFxType(handle: Long): Int
    private external fun nativeSetDrumParam(handle: Long, index: Int, value: Float)
    private external fun nativeDrumParam(handle: Long, index: Int): Float
    private external fun nativeDrumActual(handle: Long, index: Int): Float
    private external fun nativeSetPage(handle: Long, page: Int)
    private external fun nativeSeqSetEnabled(handle: Long, enabled: Boolean)
    private external fun nativeSeqEnabled(handle: Long): Boolean
    private external fun nativeSeqSetType(handle: Long, type: Int)
    private external fun nativeSeqType(handle: Long): Int
    private external fun nativeSeqSetParam(handle: Long, index: Int, value: Float)
    private external fun nativeSeqParam(handle: Long, index: Int): Float
    private external fun nativeSeqBpm(handle: Long): Float
    private external fun nativeSeqSetBpm(handle: Long, bpm: Float)
    private external fun nativeSeqSetStep(handle: Long, track: Int, step: Int, note: Int)
    private external fun nativeSeqStep(handle: Long, track: Int, step: Int): Int
    private external fun nativeSeqSelectStep(handle: Long, step: Int)
    private external fun nativeSeqSelectedStep(handle: Long): Int
    private external fun nativeSeqCurrentStep(handle: Long): Int
    private external fun nativeSeqClearPattern(handle: Long, track: Int)
    private external fun nativeSeqSetEndlessNote(handle: Long, step: Int, note: Int)
    private external fun nativeSeqEndlessNote(handle: Long, step: Int): Int
    private external fun nativeSeqSelectEndlessStep(handle: Long, step: Int)
    private external fun nativeSeqEndlessSelectedStep(handle: Long): Int
    private external fun nativeSeqSetRecording(handle: Long, recording: Boolean)
    private external fun nativeSeqRecording(handle: Long): Boolean
    private external fun nativeSeqClearEndless(handle: Long)
    private external fun nativeSeqHeldCount(handle: Long): Int
    private external fun nativeSeqHeldNote(handle: Long, index: Int): Int
    private external fun nativeSetTrackSolo(handle: Long, track: Int, solo: Boolean)
    private external fun nativeTrackSolo(handle: Long, track: Int): Boolean
    private external fun nativeTrackAudible(handle: Long, track: Int): Boolean
    private external fun nativeSetTrackEq(handle: Long, track: Int, value: Float)
    private external fun nativeTrackEq(handle: Long, track: Int): Float
    private external fun nativeSetMasterDrive(handle: Long, value: Float)
    private external fun nativeMasterDrive(handle: Long): Float
    private external fun nativeSetCompressorThreshold(handle: Long, value: Float)
    private external fun nativeCompressorThreshold(handle: Long): Float
    private external fun nativeSetCompressorRatio(handle: Long, value: Float)
    private external fun nativeCompressorRatio(handle: Long): Float
    private external fun nativeGainReduction(handle: Long): Float
    private external fun nativeTrackMeter(handle: Long, track: Int): Float
    private external fun nativeMasterMeter(handle: Long): Float
    private external fun nativeSetDrumPad(handle: Long, pad: Int)
    private external fun nativeLoadDrumSample(handle: Long, pad: Int, path: String): Boolean
    private external fun nativeClearDrumSample(handle: Long, pad: Int)
    private external fun nativeDrumSampleLoaded(handle: Long, pad: Int): Boolean
    private external fun nativeDrumSampleName(handle: Long, pad: Int): String
    private external fun nativeSetTrackLevel(handle: Long, track: Int, value: Float)
    private external fun nativeSetTrackPan(handle: Long, track: Int, value: Float)
    private external fun nativeSetLiveLevel(handle: Long, value: Float)
    private external fun nativeSetMasterLevel(handle: Long, value: Float)
    private external fun nativeMasterLevel(handle: Long): Float
    private external fun nativeSetArmedTrack(handle: Long, track: Int)
    private external fun nativePlay(handle: Long)
    private external fun nativeTransportStop(handle: Long)
    private external fun nativeRecord(handle: Long, on: Boolean)
    private external fun nativeRewind(handle: Long)
    private external fun nativeUndo(handle: Long)
    private external fun nativeTapePosition(handle: Long): Long
    private external fun nativeTapeUsed(handle: Long, track: Int): Long
    private external fun nativeTapePlaying(handle: Long): Boolean
    private external fun nativeTapeRecording(handle: Long): Boolean
    private external fun nativeSetTapeSpeed(handle: Long, value: Float)
    private external fun nativeTapeSpeed(handle: Long): Float
    private external fun nativeSetTapeReverse(handle: Long, value: Boolean)
    private external fun nativeTapeReverse(handle: Long): Boolean
    private external fun nativeSetTapeLoop(handle: Long, value: Boolean)
    private external fun nativeTapeLoop(handle: Long): Boolean
    private external fun nativeSetTapeLoopIn(handle: Long, value: Long)
    private external fun nativeSetTapeLoopOut(handle: Long, value: Long)
    private external fun nativeTapeLoopIn(handle: Long): Long
    private external fun nativeTapeLoopOut(handle: Long): Long
    private external fun nativeTapeStop(handle: Long)
    private external fun nativeSetTapeBits(handle: Long, value: Float)
    private external fun nativeTapeBits(handle: Long): Float
    private external fun nativeSetTapeBreak(handle: Long, enabled: Boolean)
    private external fun nativeTapeBreak(handle: Long): Boolean
    private external fun nativeLift(handle: Long)
    private external fun nativeDrop(handle: Long)
    private external fun nativeSplit(handle: Long)
    private external fun nativeSetTrackMute(handle: Long, track: Int, mute: Boolean)
    private external fun nativeTrackMute(handle: Long, track: Int): Boolean
    private external fun nativeTapeHasClipboard(handle: Long): Boolean
    private external fun nativeSaveProject(handle: Long, path: String): Boolean
    private external fun nativeLoadProject(handle: Long, path: String): Boolean
    private external fun nativeJournalRecovered(handle: Long): Boolean

    companion object {
        init {
            System.loadLibrary("nop72")
        }
    }
}
