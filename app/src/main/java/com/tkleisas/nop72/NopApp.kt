package com.tkleisas.nop72

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.provider.OpenableColumns
import android.widget.Toast
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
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
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalLifecycleOwner
import androidx.core.content.ContextCompat
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.LifecycleEventObserver
import kotlinx.coroutines.isActive
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

internal class NopUiState {
    val pages = (0 until 4).map { page ->
        mutableStateListOf<Float>().apply {
            DefaultPages[page].forEach { add(it) }
        }
    }
    val drumPages = (0 until 4).map { page ->
        mutableStateListOf<Float>().apply {
            DefaultDrumPages[page].forEach { add(it) }
        }
    }
    val seqPages = (0 until 4).map { page ->
        mutableStateListOf<Float>().apply {
            DefaultSeqPages[page].forEach { add(it) }
        }
    }
    val trackLevels = mutableStateListOf(0.8f, 0.8f, 0.8f, 0.8f)
    val trackPans = mutableStateListOf(0f, 0f, 0f, 0f)
    val trackMutes = mutableStateListOf(false, false, false, false)
    val trackSolos = mutableStateListOf(false, false, false, false)
    val trackEq = mutableStateListOf(0.5f, 0.5f, 0.5f, 0.5f)
    var mode by mutableIntStateOf(0)
    var page by mutableIntStateOf(0)
    var synthEngine by mutableIntStateOf(0)
    var fxType by mutableIntStateOf(0)
    var activePreset by mutableStateOf(2)
    var pressedNotes by mutableStateOf<Set<Int>>(emptySet())
    var playing by mutableStateOf(false)
    var recording by mutableStateOf(false)
    var armedTrack by mutableIntStateOf(0)
    var loop by mutableStateOf(false)
    var reverse by mutableStateOf(false)
    var tapeSpeed by mutableStateOf(1f)
    var tapeBits by mutableStateOf(0f)
    var tapeBreak by mutableStateOf(false)
    var masterLevel by mutableStateOf(0.8f)
    var masterDrive by mutableStateOf(0f)
    var compThreshold by mutableStateOf(1f)
    var compRatio by mutableStateOf(0.14f)
    var selectedPad by mutableIntStateOf(0)
    var seqEnabled by mutableStateOf(false)
    var seqRecording by mutableStateOf(false)
    var selectedStep by mutableIntStateOf(0)
    var selectedEndlessStep by mutableIntStateOf(0)
    var shift by mutableStateOf(false)
    var screenTick by mutableLongStateOf(0L)
}

internal val DefaultPages = arrayOf(
    floatArrayOf(0.35f, 0.50f, 0.00f, 0.50f), // FM
    floatArrayOf(0.15f, 0.50f, 0.70f, 0.50f), // ENV
    floatArrayOf(0.30f, 0.30f, 0.60f, 0.20f), // FX
    floatArrayOf(0.40f, 0.00f, 0.00f, 0.00f), // LFO
)

internal val DefaultDrumPages = arrayOf(
    floatArrayOf(0.50f, 0.35f, 0.55f, 0.30f), // TUNE DECAY TONE NOISE
    floatArrayOf(0.05f, 0.35f, 0.00f, 0.20f), // A D S R
    floatArrayOf(0.30f, 0.30f, 0.60f, 0.20f), // FX
    floatArrayOf(0.40f, 0.00f, 0.00f, 0.00f), // LFO
)

internal val DefaultSeqPages = arrayOf(
    floatArrayOf(0.78f, 0.50f, 0.00f, 0.40f), // VEL GATE SWING BPM
    floatArrayOf(0.78f, 0.50f, 1.00f, 0.40f), // VEL GATE BARS BPM
    floatArrayOf(0.33f, 0.00f, 0.00f, 0.50f), // RATE MODE OCT GATE
    floatArrayOf(0.33f, 0.50f, 0.00f, 0.50f), // RATE DENS OCT GATE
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

internal fun defaultDrumPageValue(page: Int, index: Int): Float =
    DefaultDrumPages[page.coerceIn(0, 3)][index.coerceIn(0, 3)]

internal fun defaultSeqPageValue(page: Int, index: Int): Float =
    DefaultSeqPages[page.coerceIn(0, 3)][index.coerceIn(0, 3)]

@Composable
fun NopApp() {
    val context = LocalContext.current
    val native = remember { Native() }
    val midiInput = remember { MidiInput(context, native) }
    val bleMidi = remember { BleMidiInput(context, native) }
    val bitmap = remember {
        android.graphics.Bitmap.createBitmap(
            640, 320, android.graphics.Bitmap.Config.ARGB_8888)
    }
    val ui = remember { NopUiState() }
    val lifecycleOwner = LocalLifecycleOwner.current
    val projectDir = remember {
        File(context.filesDir, "project").absolutePath
    }
    val prefs = remember {
        context.getSharedPreferences("nop72_presets", Context.MODE_PRIVATE)
    }
    val userPresets = remember {
        Array(8) { index ->
            PresetCodec.decode(prefs.getString("preset$index", null))
        }
    }
    var resumed by remember { mutableStateOf(false) }
    var showProjectMenu by remember { mutableStateOf(false) }
    var showMidiMenu by remember { mutableStateOf(false) }
    val blePermissions = remember {
        if (Build.VERSION.SDK_INT >= 31) {
            arrayOf(Manifest.permission.BLUETOOTH_SCAN,
                Manifest.permission.BLUETOOTH_CONNECT)
        } else {
            arrayOf(Manifest.permission.ACCESS_FINE_LOCATION)
        }
    }

    fun applyPage(page: Int) {
        for (i in 0..3) native.setParam(page * 4 + i, ui.pages[page][i])
    }

    fun applyDrumPage(page: Int) {
        for (i in 0..3) {
            native.setDrumParam(page * 4 + i, ui.drumPages[page][i])
        }
    }

    fun applyAllDrumPages() {
        for (page in 0..3) applyDrumPage(page)
    }

    fun applyAllPages() {
        for (page in 0..3) applyPage(page)
    }

    fun applySeqPage(page: Int) {
        for (i in 0..3) {
            native.setSeqParam(page * 4 + i, ui.seqPages[page][i])
        }
    }

    fun applyAllSeqPages() {
        for (page in 0..3) applySeqPage(page)
    }

    fun applyTrackLevels() {
        for (i in 0..3) {
            native.setTrackLevel(i, ui.trackLevels[i])
            native.setTrackPan(i, ui.trackPans[i])
            native.setTrackMute(i, ui.trackMutes[i])
            native.setTrackSolo(i, ui.trackSolos[i])
            native.setTrackEq(i, ui.trackEq[i])
        }
    }

    fun applyMaster() {
        native.setMasterLevel(ui.masterLevel)
        native.setMasterDrive(ui.masterDrive)
        native.setCompressorThreshold(ui.compThreshold)
        native.setCompressorRatio(ui.compRatio)
    }

    fun syncFromEngine() {
        for (page in 0..3) {
            for (i in 0..3) {
                ui.pages[page][i] = native.param(page * 4 + i)
                ui.drumPages[page][i] = native.drumParam(page * 4 + i)
                ui.seqPages[page][i] = native.seqParam(page * 4 + i)
            }
        }
        for (i in 0..3) {
            ui.trackLevels[i] = native.trackLevel(i)
            ui.trackPans[i] = native.trackPan(i)
            ui.trackMutes[i] = native.trackMute(i)
            ui.trackSolos[i] = native.trackSolo(i)
            ui.trackEq[i] = native.trackEq(i)
        }
        ui.masterLevel = native.masterLevel()
        ui.masterDrive = native.masterDrive()
        ui.compThreshold = native.compressorThreshold()
        ui.compRatio = native.compressorRatio()
        ui.armedTrack = native.armedTrack()
        ui.playing = native.tapePlaying()
        ui.recording = native.tapeRecording()
        ui.loop = native.tapeLoop()
        ui.reverse = native.tapeReverse()
        ui.tapeSpeed = native.tapeSpeed()
        ui.tapeBits = native.tapeBits()
        ui.tapeBreak = native.tapeBreak()
        ui.seqEnabled = native.seqEnabled()
        ui.seqRecording = native.seqRecording()
        ui.selectedStep = native.seqSelectedStep()
        ui.selectedEndlessStep = native.seqEndlessSelectedStep()
        ui.synthEngine = native.synthEngine()
        ui.fxType = native.fxType()
    }

    fun applyMixerKnob(index: Int) {
        when (ui.page) {
            0 -> {
                if (ui.shift) {
                    native.setTrackPan(index, ui.trackPans[index])
                } else {
                    native.setTrackLevel(index, ui.trackLevels[index])
                }
            }
            1 -> native.setTrackPan(index, ui.trackPans[index])
            2 -> native.setTrackEq(index, ui.trackEq[index])
            else -> when (index) {
                0 -> native.setMasterLevel(ui.masterLevel)
                1 -> native.setMasterDrive(ui.masterDrive)
                2 -> native.setCompressorThreshold(ui.compThreshold)
                else -> native.setCompressorRatio(ui.compRatio)
            }
        }
    }

    fun applyPageKnob(index: Int) {
        when (ui.mode) {
            2 -> applyMixerKnob(index)
            3 -> native.setDrumParam(ui.page * 4 + index,
                ui.drumPages[ui.page][index])
            4 -> {
                val value = ui.seqPages[ui.page][index]
                if (ui.page <= 1 && index == 3) {
                    ui.seqPages[0][3] = value
                    ui.seqPages[1][3] = value
                }
                native.setSeqParam(ui.page * 4 + index, value)
            }
            else -> native.setParam(ui.page * 4 + index,
                ui.pages[ui.page][index])
        }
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
            6 -> {
                ui.tapeBits = if (native.tapeBits() > 0.01f) 0f else 0.75f
                native.setTapeBits(ui.tapeBits)
                Toast.makeText(context,
                    if (ui.tapeBits > 0f) "BITS 75%" else "BITS OFF",
                    Toast.LENGTH_SHORT).show()
            }
            else -> {
                ui.tapeBreak = !native.tapeBreak()
                native.setTapeBreak(ui.tapeBreak)
                Toast.makeText(context,
                    if (ui.tapeBreak) "BREAK ON" else "BREAK OFF",
                    Toast.LENGTH_SHORT).show()
            }
        }
    }

    fun loadPreset(index: Int) {
        if (ui.mode == 4) {
            if (ui.page == 0) {
                val step = (if (ui.shift) 8 else 0) + index
                if (ui.selectedStep == step) {
                    native.setSeqStep(ui.armedTrack, step, -1)
                } else {
                    ui.selectedStep = step
                    native.selectSeqStep(step)
                }
            } else if (ui.page == 1 && ui.shift && index == 0) {
                native.clearSeqEndless()
                Toast.makeText(context, "ENDLESS CLEARED",
                    Toast.LENGTH_SHORT).show()
            }
            return
        }
        if (ui.mode == 2) {
            if (index < 4) {
                if (ui.shift) {
                    ui.trackSolos[index] = !ui.trackSolos[index]
                    native.setTrackSolo(index, ui.trackSolos[index])
                } else {
                    ui.trackMutes[index] = !ui.trackMutes[index]
                    native.setTrackMute(index, ui.trackMutes[index])
                }
            }
            return
        }
        if (ui.mode == 1) {
            tapeTrick(index)
            return
        }
        if (ui.mode == 3) {
            if (ui.page == 0) ui.selectedPad = index
            return
        }
        if (ui.mode != 0) {
            Toast.makeText(context, "Snapshots are synth presets",
                Toast.LENGTH_SHORT).show()
            return
        }
        if (index !in FactoryPresets.indices) return
        val preset = userPresets[index] ?: FactoryPresets[index]
        for (page in 0..3) {
            for (i in 0..3) ui.pages[page][i] = preset[page * 4 + i]
        }
        ui.activePreset = index
        applyAllPages()
    }

    fun savePreset(index: Int) {
        if (ui.mode != 0) {
            Toast.makeText(context, "Snapshots are synth presets",
                Toast.LENGTH_SHORT).show()
            return
        }
        val values = FloatArray(16)
        for (page in 0..3) {
            for (i in 0..3) values[page * 4 + i] = ui.pages[page][i]
        }
        userPresets[index] = values
        prefs.edit().putString("preset$index", PresetCodec.encode(values))
            .apply()
        ui.activePreset = index
        Toast.makeText(context, "SNAPSHOT ${index + 1} SAVED",
            Toast.LENGTH_SHORT).show()
    }

    fun selectMode(mode: Int) {
        if (mode !in 0..5) return
        if (mode >= 4) {
            val targetPage = if (mode == 5) 2 else 0
            val same = ui.mode == 4 && ui.page == targetPage
            ui.mode = 4
            ui.page = targetPage
            native.setMode(4)
            native.setPage(targetPage)
            native.setSeqType(targetPage)
            val enabled = if (same) !ui.seqEnabled else true
            ui.seqEnabled = enabled
            native.setSeqEnabled(enabled)
            if (enabled) native.selectSeqStep(ui.selectedStep)
            Toast.makeText(context,
                if (enabled) "SEQUENCER ON" else "SEQUENCER OFF",
                Toast.LENGTH_SHORT).show()
            return
        }
        ui.mode = mode
        native.setMode(mode)
        when (mode) {
            0 -> {
                native.setInstrument(ui.synthEngine)
                native.setPage(ui.page)
            }
            3 -> {
                native.setInstrument(7)
                native.setPage(ui.page)
            }
            1 -> native.setArmedTrack(ui.armedTrack)
            2 -> native.setPage(ui.page)
            else -> Unit
        }
    }

    fun selectTab(tab: Int) {
        if (tab !in 0..3) return
        when (ui.mode) {
            0, 3 -> {
                ui.page = tab
                native.setPage(tab)
            }
            1 -> {
                ui.armedTrack = tab
                native.setArmedTrack(tab)
            }
            2 -> {
                ui.page = tab
                native.setPage(tab)
            }
            4 -> {
                ui.page = tab
                native.setPage(tab)
                native.setSeqType(tab)
                ui.seqEnabled = true
                native.setSeqEnabled(true)
            }
            else -> Unit
        }
    }

    fun startRecording() {
        native.setArmedTrack(ui.armedTrack)
        if (ui.mode == 4 && ui.page == 1) {
            native.setSeqRecording(true)
            ui.seqRecording = true
        }
        native.play()
        native.record(true)
        ui.recording = true
        ui.playing = true
    }

    fun stopRecording() {
        native.record(false)
        native.setSeqRecording(false)
        ui.seqRecording = false
        ui.recording = false
        ui.playing = false
    }

    fun stopTransport() {
        native.transportStop()
        ui.playing = false
        ui.recording = false
    }

    fun tapeHasAudibleContent(): Boolean {
        var hasContent = false
        for (i in 0..3) {
            if (native.tapeUsed(i) > 0) {
                hasContent = true
                if (native.trackAudible(i)) return true
            }
        }
        return !hasContent
    }

    fun warnIfTapeSilent() {
        if (!tapeHasAudibleContent()) {
            Toast.makeText(context,
                "NO AUDIBLE TRACK — CHECK MUTE/SOLO IN MIXER",
                Toast.LENGTH_LONG).show()
        }
    }

    fun toggleArp() {
        val on = !(native.seqEnabled() && native.seqType() == 2)
        if (on) native.setSeqType(2)
        native.setSeqEnabled(on)
        ui.seqEnabled = on
        Toast.makeText(context, if (on) "ARP ON" else "ARP OFF",
            Toast.LENGTH_SHORT).show()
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

    fun liftTape() {
        ui.playing = false
        ui.recording = false
        if (ui.shift) {
            if (!native.tapeHasClipboard()) {
                Toast.makeText(context, "LIFT A REGION FIRST",
                    Toast.LENGTH_SHORT).show()
                return
            }
            native.drop()
            Toast.makeText(context, "DROP", Toast.LENGTH_SHORT).show()
        } else {
            val used = native.tapeUsed(ui.armedTrack)
            val loopIn = native.tapeLoopIn()
            val loopOut = native.tapeLoopOut()
            if (loopOut <= loopIn || loopIn >= used || loopOut > used) {
                Toast.makeText(context, "SET LOOP IN/OUT FIRST",
                    Toast.LENGTH_SHORT).show()
                return
            }
            native.lift()
            Toast.makeText(context, "LIFT", Toast.LENGTH_SHORT).show()
        }
    }

    fun splitTape() {
        native.split()
        Toast.makeText(context, "SPLIT AT PLAYHEAD", Toast.LENGTH_SHORT).show()
    }

    fun cycleFx() {
        ui.fxType = (ui.fxType + 1) % 4
        native.setFxType(ui.fxType)
        for (i in 0..3) ui.pages[2][i] = native.param(8 + i)
        val name = when (ui.fxType) {
            1 -> "CHORUS"
            2 -> "DRIVE"
            3 -> "BITCRUSH"
            else -> "DELAY"
        }
        Toast.makeText(context, "INSERT FX: $name", Toast.LENGTH_SHORT).show()
    }

    fun cycleSynthEngine() {
        ui.synthEngine = (ui.synthEngine + 1) % 7
        native.setInstrument(ui.synthEngine)
        for (i in 0..3) ui.pages[0][i] = native.param(i)
        val name = when (ui.synthEngine) {
            1 -> "PULSE"
            2 -> "STRING"
            3 -> "WAVE"
            4 -> "CLUSTER"
            5 -> "NOISE"
            6 -> "VOLT"
            else -> "FM"
        }
        Toast.makeText(context, "ENGINE: $name", Toast.LENGTH_SHORT).show()
    }

    fun defaultArchiveName(): String {
        val stamp = SimpleDateFormat("yyyyMMdd-HHmm", Locale.US).format(Date())
        return "NOP72-$stamp.zip"
    }

    fun exportProject(uri: Uri) {
        val temp = File(context.cacheDir, "nop72-export.zip")
        try {
            native.transportStop()
            native.record(false)
            native.setSeqRecording(false)
            ui.playing = false
            ui.recording = false
            ui.seqRecording = false
            if (!native.saveProject(projectDir)) {
                throw IllegalStateException("save failed")
            }
            ProjectArchive.write(File(projectDir), temp)
            context.contentResolver.openOutputStream(uri)?.use { output ->
                temp.inputStream().use { input -> input.copyTo(output) }
            } ?: throw IllegalStateException("no output stream")
            Toast.makeText(context, "PROJECT EXPORTED", Toast.LENGTH_SHORT)
                .show()
        } catch (e: Exception) {
            Toast.makeText(context, "EXPORT FAILED", Toast.LENGTH_SHORT).show()
        } finally {
            temp.delete()
        }
    }

    fun importProject(uri: Uri) {
        val temp = File(context.cacheDir, "nop72-import.zip")
        val staging = File(context.filesDir, "project-import")
        val backup = File(context.filesDir, "project-backup")
        val project = File(projectDir)
        var stopped = false
        try {
            context.contentResolver.openInputStream(uri)?.use { input ->
                temp.outputStream().use { output -> input.copyTo(output) }
            } ?: throw IllegalStateException("no input stream")
            ProjectArchive.extract(temp, staging)

            native.stop()
            stopped = true
            native.transportStop()
            native.record(false)
            native.setSeqRecording(false)
            ui.playing = false
            ui.recording = false
            ui.seqRecording = false
            native.saveProject(projectDir)

            backup.deleteRecursively()
            if (project.exists() && !project.renameTo(backup)) {
                throw IllegalStateException("cannot back up project")
            }
            if (!staging.renameTo(project)) {
                if (backup.exists()) backup.renameTo(project)
                throw IllegalStateException("cannot install project")
            }
            if (!native.loadProject(projectDir)) {
                throw IllegalStateException("invalid project")
            }
            syncFromEngine()
            native.setMode(ui.mode)
            native.setInstrument(if (ui.mode == 3) 7 else ui.synthEngine)
            native.setPage(ui.page)
            native.setArmedTrack(ui.armedTrack)
            native.setSeqEnabled(ui.seqEnabled)
            native.setDrumPad(ui.selectedPad)
            native.start()
            stopped = false
            backup.deleteRecursively()
            Toast.makeText(context, "PROJECT IMPORTED", Toast.LENGTH_SHORT)
                .show()
        } catch (e: Exception) {
            try {
                project.deleteRecursively()
                if (backup.exists()) backup.renameTo(project)
                if (native.loadProject(projectDir)) syncFromEngine()
            } catch (_: Exception) {
            }
            Toast.makeText(context, "IMPORT FAILED", Toast.LENGTH_SHORT).show()
        } finally {
            if (stopped) native.start()
            temp.delete()
            staging.deleteRecursively()
        }
    }

    fun startBleMidi() {
        val started = bleMidi.start(
            onNote = { note, on ->
                ui.pressedNotes = if (on) {
                    ui.pressedNotes + note
                } else {
                    ui.pressedNotes - note
                }
            },
            onStatus = { message ->
                Toast.makeText(context, message, Toast.LENGTH_SHORT).show()
            },
            onAllNotesOff = { ui.pressedNotes = emptySet() },
        )
        if (!started) {
            Toast.makeText(context, "BLE MIDI UNAVAILABLE",
                Toast.LENGTH_SHORT).show()
        }
    }

    val blePermissionLauncher = rememberLauncherForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions()) { grants ->
        if (grants.isNotEmpty() && grants.values.all { it }) {
            startBleMidi()
        } else {
            Toast.makeText(context, "BLUETOOTH PERMISSION DENIED",
                Toast.LENGTH_SHORT).show()
        }
    }

    fun requestBleMidi() {
        val missing = blePermissions.filter {
            ContextCompat.checkSelfPermission(context, it) !=
                PackageManager.PERMISSION_GRANTED
        }
        if (missing.isEmpty()) {
            startBleMidi()
        } else {
            blePermissionLauncher.launch(missing.toTypedArray())
        }
    }

    LaunchedEffect(Unit) {
        val loaded = native.loadProject(projectDir)
        if (loaded) {
            syncFromEngine()
            if (native.journalRecovered()) {
                Toast.makeText(context, "RECOVERED UNSAVED TAKE",
                    Toast.LENGTH_SHORT).show()
            }
        } else {
            applyAllPages()
        }
        applyAllDrumPages()
        applyAllSeqPages()
        applyTrackLevels()
        applyMaster()
        native.setMode(ui.mode)
        native.setInstrument(if (ui.mode == 3) 7 else ui.synthEngine)
        native.setPage(ui.page)
        native.setArmedTrack(ui.armedTrack)
        native.setDrumPad(ui.selectedPad)
        native.setSeqEnabled(ui.seqEnabled)
    }

    DisposableEffect(lifecycleOwner, native) {
        val observer = LifecycleEventObserver { _, event ->
            when (event) {
                Lifecycle.Event.ON_RESUME -> {
                    resumed = true
                    native.start()
                    midiInput.start(
                        onNote = { note, on ->
                            ui.pressedNotes = if (on) {
                                ui.pressedNotes + note
                            } else {
                                ui.pressedNotes - note
                            }
                        },
                        onStatus = { message ->
                            Toast.makeText(context, message,
                                Toast.LENGTH_SHORT).show()
                        },
                        onAllNotesOff = { ui.pressedNotes = emptySet() },
                    )
                }
                Lifecycle.Event.ON_PAUSE, Lifecycle.Event.ON_STOP -> {
                    resumed = false
                    midiInput.stop()
                    bleMidi.stop()
                    ui.pressedNotes = emptySet()
                    ui.playing = false
                    ui.recording = false
                    ui.pressedNotes = emptySet()
                    native.record(false)
                    native.setSeqRecording(false)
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
            midiInput.start(
                onNote = { note, on ->
                    ui.pressedNotes = if (on) {
                        ui.pressedNotes + note
                    } else {
                        ui.pressedNotes - note
                    }
                },
                onStatus = { message ->
                    Toast.makeText(context, message, Toast.LENGTH_SHORT).show()
                },
                onAllNotesOff = { ui.pressedNotes = emptySet() },
            )
        }
        onDispose {
            lifecycleOwner.lifecycle.removeObserver(observer)
            midiInput.stop()
            bleMidi.stop()
            native.close()
        }
    }

    var pendingSamplePad by remember { mutableIntStateOf(0) }

    fun importSampleFromUri(pad: Int, uri: Uri) {
        val displayName = try {
            context.contentResolver.query(
                uri, arrayOf(OpenableColumns.DISPLAY_NAME),
                null, null, null)?.use { cursor ->
                if (cursor.moveToFirst()) cursor.getString(0) else null
            }
        } catch (e: Exception) {
            null
        } ?: "sample.wav"
        val safeName = displayName.substringAfterLast('/')
            .replace(Regex("[^A-Za-z0-9._-]"), "_")
        val importDir = File(context.cacheDir, "nop-imports")
        importDir.mkdirs()
        val temp = File(importDir, safeName)
        try {
            val stream = context.contentResolver.openInputStream(uri)
                ?: throw IllegalStateException("no stream")
            stream.use { input ->
                temp.outputStream().use { output -> input.copyTo(output) }
            }
            if (native.loadDrumSample(pad, temp.absolutePath)) {
                ui.selectedPad = pad
                native.setDrumPad(pad)
                native.saveProject(projectDir)
                ui.playing = false
                ui.recording = false
                Toast.makeText(context,
                    "PAD ${pad + 1}: ${native.drumSampleName(pad)}",
                    Toast.LENGTH_SHORT).show()
            } else {
                Toast.makeText(context, "NOT A SUPPORTED WAV",
                    Toast.LENGTH_SHORT).show()
            }
        } catch (e: Exception) {
            Toast.makeText(context, "SAMPLE IMPORT FAILED",
                Toast.LENGTH_SHORT).show()
        } finally {
            temp.delete()
        }
    }

    val samplePicker = rememberLauncherForActivityResult(
        ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) importSampleFromUri(pendingSamplePad, uri)
    }

    val exportLauncher = rememberLauncherForActivityResult(
        ActivityResultContracts.CreateDocument("application/zip")) { uri ->
        if (uri != null) exportProject(uri)
    }

    val importLauncher = rememberLauncherForActivityResult(
        ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) importProject(uri)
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
        onLoadPreset = { loadPreset(it) },
        onSavePreset = { savePreset(it) },
        onSelectPad = { pad ->
            ui.selectedPad = pad
            native.setDrumPad(pad)
        },
        onImportSample = { pad ->
            ui.selectedPad = pad
            native.setDrumPad(pad)
            pendingSamplePad = pad
            samplePicker.launch(arrayOf("audio/*", "application/octet-stream"))
        },
        onCycleEngine = { cycleSynthEngine() },
        onCycleFx = { cycleFx() },
        onToggleArp = { toggleArp() },
        onProjectMenu = { showProjectMenu = true },
        onMidiMenu = { showMidiMenu = true },
        onTapeTrick = { tapeTrick(it) },
        onSelectSeqCell = { step, track ->
            if (step == ui.selectedStep && track == ui.armedTrack) {
                native.setSeqStep(track, step, -1)
            } else {
                ui.selectedStep = step
                native.selectSeqStep(step)
                if (track != ui.armedTrack) {
                    ui.armedTrack = track
                    native.setArmedTrack(track)
                }
            }
        },
        onSelectEndlessCell = { step ->
            if (step == ui.selectedEndlessStep) {
                native.setSeqEndlessNote(step, -1)
            } else {
                ui.selectedEndlessStep = step
                native.selectSeqEndlessStep(step)
            }
        },
        onLoop = { toggleLoop() },
        onLoopIn = { setLoopIn() },
        onLoopOut = { setLoopOut() },
        onSelectMode = { selectMode(it) },
        onSelectTab = { selectTab(it) },
        onPlay = {
            if (ui.playing) {
                stopTransport()
            } else {
                warnIfTapeSilent()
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
        onLift = { liftTape() },
        onSplit = { splitTape() },
        onMessage = { message ->
            Toast.makeText(context, message, Toast.LENGTH_SHORT).show()
        },
    )

    if (showMidiMenu) {
        AlertDialog(
            onDismissRequest = { showMidiMenu = false },
            containerColor = Color(0xFF101318),
            titleContentColor = Color(0xFFE9F2F3),
            textContentColor = Color(0xFF7E8B96),
            title = { Text("MIDI") },
            text = {
                Text("USB controllers connect automatically. Scan for a " +
                    "BLE MIDI device advertising the standard service. " +
                    "Bluetooth permissions are needed for the scan.")
            },
            confirmButton = {
                TextButton(
                    colors = ButtonDefaults.textButtonColors(
                        contentColor = Color(0xFF7CFFB2)),
                    onClick = {
                        showMidiMenu = false
                        requestBleMidi()
                    }) { Text("SCAN BLE") }
            },
            dismissButton = {
                TextButton(
                    colors = ButtonDefaults.textButtonColors(
                        contentColor = Color(0xFF7E8B96)),
                    onClick = { showMidiMenu = false }) { Text("CLOSE") }
            },
        )
    }

    if (showProjectMenu) {
        AlertDialog(
            onDismissRequest = { showProjectMenu = false },
            containerColor = Color(0xFF101318),
            titleContentColor = Color(0xFFE9F2F3),
            textContentColor = Color(0xFF7E8B96),
            title = { Text("PROJECT ARCHIVE") },
            text = {
                Text("Export the tape, samples and settings as a zip, or " +
                    "import one. Import replaces the current project.")
            },
            confirmButton = {
                TextButton(
                    colors = ButtonDefaults.textButtonColors(
                        contentColor = Color(0xFF7CFFB2)),
                    onClick = {
                        showProjectMenu = false
                        exportLauncher.launch(defaultArchiveName())
                    }) { Text("EXPORT") }
            },
            dismissButton = {
                TextButton(
                    colors = ButtonDefaults.textButtonColors(
                        contentColor = Color(0xFFFFB15C)),
                    onClick = {
                        showProjectMenu = false
                        importLauncher.launch(
                            arrayOf("application/zip",
                                "application/octet-stream"))
                    }) { Text("IMPORT") }
            },
        )
    }
}
