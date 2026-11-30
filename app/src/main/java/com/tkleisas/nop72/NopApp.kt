package com.tkleisas.nop72

import android.graphics.Bitmap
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
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive

internal class NopUiState {
    val knobs = mutableStateListOf(0.5f, 0.70f, 0.18f, 0.51f)
    var activePreset by mutableStateOf(2)
    var pressedNotes by mutableStateOf<Set<Int>>(emptySet())
    var playing by mutableStateOf(false)
    var shift by mutableStateOf(false)
    var demoNote by mutableIntStateOf(-1)
    var screenTick by mutableLongStateOf(0L)
}

private val DefaultKnobs = floatArrayOf(0.5f, 0.70f, 0.18f, 0.51f)

private val FactoryPresets = arrayOf(
    floatArrayOf(0.50f, 0.70f, 0.18f, 0.51f),
    floatArrayOf(0.42f, 0.85f, 0.08f, 0.30f),
    floatArrayOf(0.58f, 0.62f, 0.30f, 0.62f),
    floatArrayOf(0.50f, 0.50f, 0.50f, 0.50f),
    floatArrayOf(0.35f, 0.75f, 0.12f, 0.40f),
    floatArrayOf(0.65f, 0.55f, 0.40f, 0.70f),
    floatArrayOf(0.50f, 0.90f, 0.05f, 0.20f),
    floatArrayOf(0.55f, 0.45f, 0.22f, 0.55f),
)

@Composable
fun NopApp() {
    val context = LocalContext.current
    val native = remember { Native() }
    val bitmap = remember { Bitmap.createBitmap(640, 320, Bitmap.Config.ARGB_8888) }
    val ui = remember { NopUiState() }
    val lifecycleOwner = LocalLifecycleOwner.current
    var resumed by remember { mutableStateOf(false) }

    fun applyKnob(index: Int) {
        if (index !in 0..3) return
        val v = ui.knobs[index].coerceIn(0f, 1f)
        when (index) {
            0 -> native.setParam(0, NopParams.pitch(v))
            1 -> native.setParam(1, NopParams.level(v))
            2 -> native.setParam(2, NopParams.attack(v))
            3 -> native.setParam(3, NopParams.release(v))
        }
    }

    fun applyAll() {
        for (i in 0..3) applyKnob(i)
    }

    fun loadPreset(index: Int) {
        if (index !in FactoryPresets.indices) return
        val preset = FactoryPresets[index]
        for (i in 0..3) ui.knobs[i] = preset[i]
        ui.activePreset = index
        applyAll()
    }

    LaunchedEffect(Unit) { applyAll() }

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
                    ui.demoNote = -1
                    ui.pressedNotes = emptySet()
                    native.allNotesOff()
                    native.stop()
                }
                else -> Unit
            }
        }
        lifecycleOwner.lifecycle.addObserver(observer)
        if (lifecycleOwner.lifecycle.currentState.isAtLeast(Lifecycle.State.RESUMED)) {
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
            }
        }
    }

    LaunchedEffect(ui.playing) {
        if (!ui.playing) {
            ui.demoNote = -1
            return@LaunchedEffect
        }
        val notes = intArrayOf(57, 60, 64, 67, 64, 60)
        var step = 0
        while (isActive) {
            val note = notes[step % notes.size]
            ui.demoNote = note
            native.noteOn(note, 0.8f)
            delay(240)
            native.noteOff(note)
            ui.demoNote = -1
            step++
            delay(80)
        }
    }

    NopPanel(
        native = native,
        bitmap = bitmap,
        ui = ui,
        onApplyKnob = { applyKnob(it) },
        onLoadPreset = { loadPreset(it) },
        onTogglePlay = {
            if (ui.playing) {
                ui.playing = false
                native.allNotesOff()
            } else {
                ui.playing = true
            }
        },
        onStop = {
            ui.playing = false
            native.allNotesOff()
        },
        onMessage = { message ->
            Toast.makeText(context, message, Toast.LENGTH_SHORT).show()
        },
    )
}

internal fun defaultKnob(index: Int): Float =
    DefaultKnobs[index.coerceIn(0, DefaultKnobs.size - 1)]
