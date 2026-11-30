package com.tkleisas.nop72

import android.widget.Toast
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.runtime.withFrameNanos
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalLifecycleOwner
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.LifecycleEventObserver
import kotlinx.coroutines.isActive
import java.io.File

internal class NopUiState {
    val pages = (0 until 4).map { page ->
        mutableStateListOf<Float>().apply {
            DefaultPages[page].forEach { add(it) }
        }
    }
    val trackLevels = mutableStateListOf(0.8f, 0.8f, 0.8f, 0.8f)
    val trackPans = mutableStateListOf(0f, 0f, 0f, 0f)
    var mode by mutableIntStateOf(0)
    var page by mutableIntStateOf(0)
    var activePreset by mutableStateOf(2)
    var pressedNotes by mutableStateOf<Set<Int>>(emptySet())
    var playing by mutableStateOf(false)
    var recording by mutableStateOf(false)
    var armedTrack by mutableIntStateOf(0)
    var loop by mutableStateOf(false)
    var reverse by mutableStateOf(false)
    var tapeSpeed by mutableStateOf(1f)
    var shift by mutableStateOf(false)
    var screenTick by mutableLongStateOf(0L)
}

internal val DefaultPages = arrayOf(
    floatArrayOf(0.35f, 0.50f, 0.00f, 0.50f), // FM
    floatArrayOf(0.15f, 0.50f, 0.70f, 0.50f), // ENV
    floatArrayOf(0.30f, 0.30f, 0.60f, 0.20f), // FX
    floatArrayOf(0.40f, 0.00f, 0.00f, 0.00f), // LFO
)

private val FactoryPresets: Array<FloatArray> = arrayOf(
    floatArrayOf(
        0.35f, 0.50f, 0.00f, 0.50f,
        0.15f, 0.50f, 0.70f, 0.50f,
        0.30f, 0.30f, 0.60f, 0.20f,
        0.40f, 0.00f, 0.00f, 0.00f,
    ),
    floatArrayOf(
        0.15f, 0.38f, 0.00f, 0.50f,
        0.05f, 0.40f, 0.20f, 0.40f,
        0.20f, 0.20f, 0.50f, 0.10f,
        0.30f, 0.10f, 0.00f, 0.00f,
    ),
    floatArrayOf(
        0.70f, 0.75f, 0.33f, 0.55f,
        0.02f, 0.32f, 0.80f, 0.22f,
        0.35f, 0.45f, 0.62f, 0.35f,
        0.45f, 0.25f, 0.66f, 0.33f,
    ),
    floatArrayOf(
        0.45f, 0.60f, 0.66f, 0.50f,
        0.10f, 0.55f, 0.60f, 0.45f,
        0.40f, 0.50f, 0.70f, 0.30f,
        0.55f, 0.15f, 0.33f, 0.66f,
    ),
    floatArrayOf(
        0.20f, 0.25f, 1.00f, 0.40f,
        0.01f, 0.25f, 0.90f, 0.15f,
        0.15f, 0.15f, 0.40f, 0.10f,
        0.20f, 0.05f, 0.00f, 0.00f,
    ),
    floatArrayOf(
        0.80f, 0.85f, 0.33f, 0.60f,
        0.03f, 0.45f, 0.50f, 0.30f,
        0.45f, 0.55f, 0.75f, 0.45f,
        0.50f, 0.30f, 0.33f, 0.66f,
    ),
    floatArrayOf(
        0.60f, 0.45f, 0.00f, 0.45f,
        0.25f, 0.50f, 0.65f, 0.55f,
        0.55f, 0.35f, 0.50f, 0.55f,
        0.35f, 0.20f, 0.66f, 0.33f,
    ),
    floatArrayOf(
        0.30f, 0.70f, 1.00f, 0.52f,
        0.08f, 0.42f, 0.75f, 0.38f,
        0.25f, 0.40f, 0.58f, 0.28f,
        0.60f, 0.18f, 1.00f, 0.00f,
    ),
)

internal fun defaultPageValue(page: Int, index: Int): Float =
    DefaultPages[page.coerceIn(0, 3)][index.coerceIn(0, 3)]

@Composable
fun NopApp() {
    val context = LocalContext.current
    val native = remember { Native() }
    val bitmap = remember {
        android.graphics.Bitmap.createBitmap(
            640, 320, android.graphics.Bitmap.Config.ARGB_8888)
    }
    val ui = remember { NopUiState() }
    val lifecycleOwner = LocalLifecycleOwner.current
    val projectDir = remember {
        File(context.filesDir, "project").absolutePath
    }
    var resumed by remember { mutableStateOf(false) }

    fun applyPage(page: Int) {
        for (i in 0..3) native.setParam(page * 4 + i, ui.pages[page][i])
    }

    fun applyAllPages() {
        for (page in 0..3) applyPage(page)
    }

    fun applyTrackLevels() {
        for (i in 0..3) {
            native.setTrackLevel(i, ui.trackLevels[i])
            native.setTrackPan(i, ui.trackPans[i])
        }
    }

    fun syncFromEngine() {
        for (page in 0..3) {
            for (i in 0..3) ui.pages[page][i] = native.param(page * 4 + i)
        }
        for (i in 0..3) {
            ui.trackLevels[i] = native.trackLevel(i)
            ui.trackPans[i] = native.trackPan(i)
        }
        ui.armedTrack = native.armedTrack()
        ui.playing = native.tapePlaying()
        ui.recording = native.tapeRecording()
        ui.loop = native.tapeLoop()
        ui.reverse = native.tapeReverse()
        ui.tapeSpeed = native.tapeSpeed()
    }

    fun applyPageKnob(index: Int) {
        native.setParam(ui.page * 4 + index, ui.pages[ui.page][index])
    }

    fun tapeTrick(index: Int) {
        when (index) {
            0 -> {
                ui.reverse = !native.tapeReverse()
                native.setTapeReverse(ui.reverse)
                Toast.makeText(context,
                    if (ui.reverse) "REVERSE ON" else "REVERSE OFF",
                    Toast.LENGTH_SHORT).show()
            }
            1 -> {
                native.tapeStop()
                Toast.makeText(context, "TAPE STOP", Toast.LENGTH_SHORT).show()
            }
            2 -> {
                ui.tapeSpeed = when {
                    ui.tapeSpeed > 1.5f -> 0.5f
                    ui.tapeSpeed < 0.75f -> 1.0f
                    else -> 2.0f
                }
                native.setTapeSpeed(ui.tapeSpeed)
                Toast.makeText(context,
                    String.format(java.util.Locale.US, "SPEED %.2fX",
                        ui.tapeSpeed), Toast.LENGTH_SHORT).show()
            }
            3 -> {
                ui.loop = !native.tapeLoop()
                native.setTapeLoop(ui.loop)
                Toast.makeText(context,
                    if (ui.loop) "LOOP ON" else "LOOP OFF",
                    Toast.LENGTH_SHORT).show()
            }
            4 -> {
                native.rewind()
                ui.playing = false
                ui.recording = false
            }
            5 -> {
                native.undo()
                ui.playing = false
                ui.recording = false
            }
            else -> Toast.makeText(context, "TRICK — SLICE 3",
                Toast.LENGTH_SHORT).show()
        }
    }

    fun loadPreset(index: Int) {
        if (ui.mode == 1) {
            tapeTrick(index)
            return
        }
        if (ui.mode != 0) {
            Toast.makeText(context, "Snapshots are synth presets",
                Toast.LENGTH_SHORT).show()
            return
        }
        if (index !in FactoryPresets.indices) return
        val preset = FactoryPresets[index]
        for (page in 0..3) {
            for (i in 0..3) ui.pages[page][i] = preset[page * 4 + i]
        }
        ui.activePreset = index
        applyAllPages()
    }

    fun selectMode(mode: Int) {
        if (mode !in 0..2) return
        ui.mode = mode
        native.setMode(mode)
        if (mode == 0) native.setPage(ui.page)
        if (mode == 1) native.setArmedTrack(ui.armedTrack)
    }

    fun selectTab(tab: Int) {
        if (tab !in 0..3) return
        when (ui.mode) {
            0 -> {
                ui.page = tab
                native.setPage(tab)
            }
            1 -> {
                ui.armedTrack = tab
                native.setArmedTrack(tab)
            }
            else -> Unit
        }
    }

    fun startRecording() {
        native.setArmedTrack(ui.armedTrack)
        native.record(true)
        ui.recording = true
        ui.playing = true
    }

    fun stopRecording() {
        native.record(false)
        ui.recording = false
        ui.playing = false
    }

    fun stopTransport() {
        native.transportStop()
        ui.playing = false
        ui.recording = false
    }

    fun toggleLoop() {
        ui.loop = !native.tapeLoop()
        native.setTapeLoop(ui.loop)
    }

    fun setLoopIn() {
        native.setTapeLoopIn(native.tapePosition())
    }

    fun setLoopOut() {
        native.setTapeLoopOut(native.tapePosition())
    }

    LaunchedEffect(Unit) {
        val loaded = native.loadProject(projectDir)
        if (loaded) syncFromEngine() else applyAllPages()
        applyTrackLevels()
        native.setMode(ui.mode)
        native.setPage(ui.page)
        native.setArmedTrack(ui.armedTrack)
    }

    DisposableEffect(lifecycleOwner, native) {
        val observer = LifecycleEventObserver { _, event ->
            when (event) {
                Lifecycle.Event.ON_RESUME -> {
                    resumed = true
                    native.start()
                }
                Lifecycle.Event.ON_PAUSE, Lifecycle.Event.ON_STOP -> {
                    resumed = false
                    ui.playing = false
                    ui.recording = false
                    ui.pressedNotes = emptySet()
                    native.record(false)
                    native.transportStop()
                    native.saveProject(projectDir)
                    native.allNotesOff()
                    native.stop()
                }
                else -> Unit
            }
        }
        lifecycleOwner.lifecycle.addObserver(observer)
        if (lifecycleOwner.lifecycle.currentState.isAtLeast(
                Lifecycle.State.RESUMED)) {
            resumed = true
            native.start()
        }
        onDispose {
            lifecycleOwner.lifecycle.removeObserver(observer)
            native.close()
        }
    }

    LaunchedEffect(resumed, native, bitmap) {
        if (!resumed) return@LaunchedEffect
        while (isActive) {
            withFrameNanos { now ->
                native.draw(bitmap)
                ui.screenTick = now
                val playing = native.tapePlaying()
                if (playing != ui.playing) ui.playing = playing
                val recording = native.tapeRecording()
                if (recording != ui.recording) ui.recording = recording
            }
        }
    }

    NopPanel(
        native = native,
        bitmap = bitmap,
        ui = ui,
        onApplyKnob = { applyPageKnob(it) },
        onTrackLevel = { index ->
            native.setTrackLevel(index, ui.trackLevels[index])
        },
        onTrackPan = { index ->
            native.setTrackPan(index, ui.trackPans[index])
        },
        onLoadPreset = { loadPreset(it) },
        onLoop = { toggleLoop() },
        onLoopIn = { setLoopIn() },
        onLoopOut = { setLoopOut() },
        onSelectMode = { selectMode(it) },
        onSelectTab = { selectTab(it) },
        onPlay = {
            if (ui.playing) stopTransport() else {
                native.play()
                ui.playing = true
            }
        },
        onStop = { stopTransport() },
        onRecord = {
            if (ui.recording) stopRecording() else startRecording()
        },
        onRewind = {
            native.rewind()
            ui.playing = false
            ui.recording = false
        },
        onUndo = {
            native.undo()
            ui.playing = false
            ui.recording = false
        },
        onMessage = { message ->
            Toast.makeText(context, message, Toast.LENGTH_SHORT).show()
        },
    )
}
