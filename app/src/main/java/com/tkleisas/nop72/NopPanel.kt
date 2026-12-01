package com.tkleisas.nop72

import android.graphics.Bitmap
import android.graphics.Paint as APaint
import android.graphics.RectF
import android.graphics.Typeface
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.safeDrawing
import androidx.compose.foundation.layout.windowInsetsPadding
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.drawIntoCanvas
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.unit.Density
import androidx.compose.ui.unit.sp
import androidx.core.content.res.ResourcesCompat
import java.util.Locale
import kotlin.math.abs
import kotlin.math.cos
import kotlin.math.min
import kotlin.math.roundToInt
import kotlin.math.sin

// ---------------------------------------------------------------------------
// Palette and type
// ---------------------------------------------------------------------------

private object NopColors {
    val bg = Color(0xFF06090C)
    val body0 = Color(0xFF1B2027)
    val body1 = Color(0xFF101318)
    val line = Color(0xFF2C323B)
    val lineSoft = Color(0xFF20252C)
    val ink = Color(0xFFE9F2F3)
    val dim = Color(0xFF7E8B96)
    val faint = Color(0xFF3A434D)
    val blue = Color(0xFF6FD3FF)
    val mint = Color(0xFF7CFFB2)
    val bone = Color(0xFFEDE9DC)
    val amber = Color(0xFFFFB15C)
    val red = Color(0xFFFF5A5A)
    val keyWhite = Color(0xFFD9DCD8)
    val keyBlack = Color(0xFF0B0D10)
    val keyPressed = Color(0xFF8FE8C0)
    val keyBlackPressed = Color(0xFF2A5A46)
}

private enum class NopFontWeight { Light, Regular, Medium }

private class NopTextSizes(density: Density) {
    val tiny = with(density) { 8.5.sp.toPx() }
    val small = with(density) { 9.5.sp.toPx() }
    val label = with(density) { 10.5.sp.toPx() }
    val value = with(density) { 12.5.sp.toPx() }
    val mode = with(density) { 13.5.sp.toPx() }
    val brand = with(density) { 15.sp.toPx() }
}

private class NopTextPainter(
    light: Typeface,
    regular: Typeface,
    medium: Typeface,
) {
    private val paints = arrayOf(
        APaint(APaint.ANTI_ALIAS_FLAG).apply {
            typeface = light
            letterSpacing = 0.03f
        },
        APaint(APaint.ANTI_ALIAS_FLAG).apply {
            typeface = regular
            letterSpacing = 0.03f
        },
        APaint(APaint.ANTI_ALIAS_FLAG).apply {
            typeface = medium
            letterSpacing = 0.03f
        },
    )

    private fun paint(weight: NopFontWeight): APaint =
        paints[weight.ordinal]

    fun draw(
        scope: DrawScope,
        text: String,
        x: Float,
        y: Float,
        size: Float,
        color: Color,
        align: APaint.Align = APaint.Align.LEFT,
        weight: NopFontWeight = NopFontWeight.Regular,
        spacing: Float = 0.03f,
    ) {
        val p = paint(weight)
        p.textSize = size
        p.color = color.toArgb()
        p.textAlign = align
        p.letterSpacing = spacing
        scope.drawContext.canvas.nativeCanvas.drawText(text, x, y, p)
    }

    fun measure(text: String, size: Float,
                weight: NopFontWeight = NopFontWeight.Regular,
                spacing: Float = 0.03f): Float {
        val p = paint(weight)
        p.textSize = size
        p.letterSpacing = spacing
        return p.measureText(text)
    }
}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------

private val WhiteNotes = intArrayOf(48, 50, 52, 53, 55, 57, 59, 60, 62, 64,
    65, 67, 69, 71)
private val BlackNotes = intArrayOf(49, 51, 54, 56, 58, 61, 63, 66, 68, 70)
private val BlackPositions = floatArrayOf(1f, 2f, 4f, 5f, 6f,
    8f, 9f, 11f, 12f, 13f)

private class PanelGeometry(val w: Float, val h: Float) {
    val body: RectF
    val screen: RectF
    val tKeys: List<RectF>
    val encoders: List<Offset>
    val encoderR: Float
    val labelY: Float
    val presets: List<RectF>
    val presetY: Float
    val keyboard: RectF
    val transport: List<RectF>
    val playRect: RectF
    val stopRect: RectF
    val shiftRect: RectF
    val modes: List<RectF>

    init {
        val margin = min(w, h) * 0.02f
        body = RectF(margin, margin, w - margin, h - margin)

        // Screen on the left, control surface on the right, full-width
        // keyboard along the bottom. This is the layout that buys vertical
        // space for a taller keyboard and larger encoders.
        val screenH = h * 0.515f
        val screenW = screenH * 2f
        val screenX = body.left + w * 0.016f
        val screenY = h * 0.095f
        screen = RectF(screenX, screenY, screenX + screenW,
            screenY + screenH)

        val tY = screen.bottom + h * 0.013f
        val tH = h * 0.050f
        val tGap = screenW * 0.012f
        tKeys = (0 until 4).map { i ->
            val left = screen.left + i * screenW / 4f
            RectF(left + tGap / 2f, tY, left + screenW / 4f - tGap / 2f,
                tY + tH)
        }

        val rightX = screen.right + w * 0.0125f
        val rightW = body.right - rightX - w * 0.01f
        encoderR = min(h * 0.056f, rightW * 0.055f)
        val encoderCy = h * 0.47f
        encoders = (0 until 4).map { i ->
            Offset(rightX + rightW * (i + 0.5f) / 4f, encoderCy)
        }
        labelY = encoderCy + encoderR + h * 0.028f

        presetY = h * 0.62f
        val presetH = h * 0.045f
        val presetGap = rightW * 0.006f
        presets = (0 until 8).map { i ->
            val left = rightX + i * rightW / 8f
            RectF(left + presetGap / 2f, presetY,
                left + rightW / 8f - presetGap / 2f, presetY + presetH)
        }

        val keyboardY = h * 0.695f
        keyboard = RectF(body.left + w * 0.025f, keyboardY,
            body.right - w * 0.025f, body.bottom - h * 0.01f)

        // Transport block on the upper right: three columns, four rows.
        val sideGap = w * 0.006f
        val rowGap = h * 0.009f
        val transportH = h * 0.070f
        val modeGap = w * 0.007f
        val modeW = min(h * 0.195f, rightW * 0.20f)
        val modeH = h * 0.070f
        val modeBlockW = 2f * modeW + modeGap
        val transportAreaW = rightW - modeBlockW - w * 0.012f
        val transportW = min(h * 0.20f,
            (transportAreaW - 2f * sideGap) / 3f)
        val transportBlockW = 3f * transportW + 2f * sideGap
        val transportX = rightX
        val transportY = screen.top
        val rows = listOf(3, 3, 3, 2)
        val rects = mutableListOf<RectF>()
        for (row in rows.indices) {
            val count = rows[row]
            val y = transportY + row * (transportH + rowGap)
            val blockW = count * transportW + (count - 1) * sideGap
            val x0 = transportX + (transportBlockW - blockW) / 2f
            for (col in 0 until count) {
                val x = x0 + col * (transportW + sideGap)
                rects += RectF(x, y, x + transportW, y + transportH)
            }
        }
        transport = rects
        playRect = transport[1]
        stopRect = transport[2]
        shiftRect = transport[5]

        // Mode block to the right of the transport.
        val modeX = transportX + transportBlockW + w * 0.012f
        val modeY = screen.top
        modes = (0 until 6).map { i ->
            val col = i % 2
            val row = i / 2
            val x = modeX + col * (modeW + modeGap)
            val y = modeY + row * (modeH + rowGap)
            RectF(x, y, x + modeW, y + modeH)
        }
    }

    fun encoderAt(p: Offset): Int {
        val touchR = encoderR + h * 0.025f
        for (i in encoders.indices) {
            val dx = p.x - encoders[i].x
            val dy = p.y - encoders[i].y
            if (dx * dx + dy * dy <= touchR * touchR) return i
        }
        return -1
    }

    fun tKeyAt(p: Offset): Int = tKeys.indexOfFirst { it.contains(p.x, p.y) }

    fun presetAt(p: Offset): Int = presets.indexOfFirst { it.contains(p.x, p.y) }

    fun transportAt(p: Offset): Int =
        transport.indexOfFirst { it.contains(p.x, p.y) }

    fun seqCellAt(p: Offset, mode: Int, page: Int): Pair<Int, Int>? {
        if (mode != 4 || page != 0) return null
        if (!screen.contains(p.x, p.y)) return null
        val sx = (p.x - screen.left) / screen.width() * 640f
        val sy = (p.y - screen.top) / screen.height() * 320f
        val step = ((sx - 38f) / 36f).toInt()
        val track = ((sy - 84f) / 28f).toInt()
        if (step !in 0..15 || track !in 0..3) return null
        val x = 38f + step * 36f
        val y = 84f + track * 28f
        return if (sx < x + 32f && sy < y + 24f) Pair(step, track) else null
    }

    fun midiStatusAt(p: Offset): Boolean {
        val left = body.right - 330f
        val top = body.top
        return p.x >= left && p.x <= body.right - 8f &&
            p.y >= top && p.y <= top + 60f
    }

    fun arpChipAt(p: Offset): Boolean {
        if (!screen.contains(p.x, p.y)) return false
        val sx = (p.x - screen.left) / screen.width() * 640f
        val sy = (p.y - screen.top) / screen.height() * 320f
        return sx >= 452f && sx <= 544f && sy >= 6f && sy <= 28f
    }

    fun tapeTrickAt(p: Offset, mode: Int): Int {
        if (mode != 1 || !screen.contains(p.x, p.y)) return -1
        val sx = (p.x - screen.left) / screen.width() * 640f
        val sy = (p.y - screen.top) / screen.height() * 320f
        if (sy < 248f || sy > 270f) return -1
        val index = ((sx - 24f) / 73f).toInt()
        if (index !in 0..7) return -1
        val x = 24f + index * 73f
        return if (sx < x + 69f) index else -1
    }

    fun projectHeaderAt(p: Offset, mode: Int): Boolean {
        if (mode != 1 || !screen.contains(p.x, p.y)) return false
        val sx = (p.x - screen.left) / screen.width() * 640f
        val sy = (p.y - screen.top) / screen.height() * 320f
        return sx >= 70f && sx <= 240f && sy <= 34f
    }

    fun fxBadgeAt(p: Offset, mode: Int, page: Int): Boolean {
        if ((mode != 0 && mode != 3) || page != 2) return false
        if (!screen.contains(p.x, p.y)) return false
        val sx = (p.x - screen.left) / screen.width() * 640f
        val sy = (p.y - screen.top) / screen.height() * 320f
        return sx >= 24f && sx <= 145f && sy >= 78f && sy <= 116f
    }

    fun synthEngineAt(p: Offset, mode: Int, page: Int): Boolean {
        if (mode != 0 || page != 0) return false
        if (!screen.contains(p.x, p.y)) return false
        val sx = (p.x - screen.left) / screen.width() * 640f
        val sy = (p.y - screen.top) / screen.height() * 320f
        return sx >= 24f && sx <= 150f && sy >= 78f && sy <= 120f
    }

    fun seqEndlessCellAt(p: Offset, mode: Int, page: Int): Int? {
        if (mode != 4 || page != 1) return null
        if (!screen.contains(p.x, p.y)) return null
        val sx = (p.x - screen.left) / screen.width() * 640f
        val sy = (p.y - screen.top) / screen.height() * 320f
        val col = ((sx - 24f) / 36f).toInt()
        val row = ((sy - 84f) / 30f).toInt()
        if (col !in 0..15 || row !in 0..3) return null
        val x = 24f + col * 36f
        val y = 84f + row * 30f
        return if (sx < x + 32f && sy < y + 26f) row * 16 + col else null
    }

    fun drumPadAt(p: Offset, mode: Int, page: Int): Int {
        if (mode != 3 || page != 0) return -1
        if (!screen.contains(p.x, p.y)) return -1
        val sx = (p.x - screen.left) / screen.width() * 640f
        val sy = (p.y - screen.top) / screen.height() * 320f
        for (i in 0 until 8) {
            val x = 24f + (i % 4) * 148f
            val y = 88f + (i / 4) * 64f
            if (sx >= x && sx < x + 136f && sy >= y && sy < y + 52f) {
                return i
            }
        }
        return -1
    }

    fun modeAt(p: Offset): Int = modes.indexOfFirst { it.contains(p.x, p.y) }

    fun noteAt(p: Offset): Int? {
        if (!keyboard.contains(p.x, p.y)) return null
        val ww = keyboard.width() / 14f
        val blackW = ww * 0.58f
        val blackH = keyboard.height() * 0.62f
        if (p.y <= keyboard.top + blackH) {
            for (i in BlackPositions.indices) {
                val cx = keyboard.left + BlackPositions[i] * ww
                if (abs(p.x - cx) <= blackW / 2f) return BlackNotes[i]
            }
        }
        val index = ((p.x - keyboard.left) / ww).toInt().coerceIn(0, 13)
        return WhiteNotes[index]
    }
}

// ---------------------------------------------------------------------------
// Render state
// ---------------------------------------------------------------------------

private class NopRender(
    val ui: NopUiState,
    val geometry: PanelGeometry,
    val texts: NopTextSizes,
    val painter: NopTextPainter,
    val screenPaint: APaint,
)

private sealed interface Touch {
    class Encoder(val index: Int, val startY: Float, val startValue: Float) :
        Touch {
        var detents: Int = 0
    }

    class Key(var note: Int) : Touch
    data object Button : Touch
    data object Ignore : Touch
}

// ---------------------------------------------------------------------------
// Composable
// ---------------------------------------------------------------------------

@Composable
internal fun NopPanel(
    native: Native,
    bitmap: Bitmap,
    ui: NopUiState,
    onApplyKnob: (Int) -> Unit,
    onTrackLevel: (Int) -> Unit,
    onLoadPreset: (Int) -> Unit,
    onSavePreset: (Int) -> Unit,
    onSelectPad: (Int) -> Unit,
    onImportSample: (Int) -> Unit,
    onSelectSeqCell: (Int, Int) -> Unit,
    onSelectEndlessCell: (Int) -> Unit,
    onCycleEngine: () -> Unit,
    onProjectMenu: () -> Unit,
    onMidiMenu: () -> Unit,
    onTapeTrick: (Int) -> Unit,
    onCycleFx: () -> Unit,
    onToggleArp: () -> Unit,
    onSelectMode: (Int) -> Unit,
    onSelectTab: (Int) -> Unit,
    onLoop: () -> Unit,
    onLoopIn: () -> Unit,
    onLoopOut: () -> Unit,
    onPlay: () -> Unit,
    onStop: () -> Unit,
    onRecord: () -> Unit,
    onRewind: () -> Unit,
    onUndo: () -> Unit,
    onLift: () -> Unit,
    onSplit: () -> Unit,
    onMessage: (String) -> Unit,
) {
    BoxWithConstraints(
        modifier = Modifier
            .fillMaxSize()
            .background(NopColors.bg)
            .windowInsetsPadding(WindowInsets.safeDrawing),
    ) {
        val density = LocalDensity.current
        val context = LocalContext.current
        val w = constraints.maxWidth.toFloat()
        val h = constraints.maxHeight.toFloat()
        val geometry = remember(w, h) { PanelGeometry(w, h) }
        val texts = remember(density) { NopTextSizes(density) }
        val lightFace = remember(context) {
            ResourcesCompat.getFont(context, R.font.barlow_light)
                ?: Typeface.MONOSPACE
        }
        val regularFace = remember(context) {
            ResourcesCompat.getFont(context, R.font.barlow_regular)
                ?: Typeface.MONOSPACE
        }
        val mediumFace = remember(context) {
            ResourcesCompat.getFont(context, R.font.barlow_medium)
                ?: Typeface.MONOSPACE
        }
        val painter = remember(lightFace, regularFace, mediumFace) {
            NopTextPainter(lightFace, regularFace, mediumFace)
        }
        val screenPaint = remember {
            APaint().apply {
                isFilterBitmap = true
                isDither = true
                isAntiAlias = false
            }
        }
        val render = remember(ui, geometry, texts, painter, screenPaint) {
            NopRender(ui, geometry, texts, painter, screenPaint)
        }
        val haptics = LocalHapticFeedback.current
        val detentPx = h * 0.026f
        val transportLabels = arrayOf("REW", "PLAY", "STOP", "REC", "LOOP",
            "SHIFT", "IN", "OUT", "UNDO", "SPLIT", "LIFT")
        val modeLabels = arrayOf("SYNTH", "DRUM", "TAPE", "MIXER", "SEQ",
            "ARP")

        Canvas(
            modifier = Modifier
                .fillMaxSize()
                .pointerInput(native, geometry) {
                    val active = mutableMapOf<Long, Touch>()
                    val noteCounts = mutableMapOf<Int, Int>()

                    fun haptic() {
                        haptics.performHapticFeedback(
                            HapticFeedbackType.TextHandleMove)
                    }

                    fun pressNote(note: Int) {
                        val count = noteCounts[note] ?: 0
                        if (count == 0) {
                            native.noteOn(note, 0.8f)
                            if (ui.mode == 4 && ui.page == 0 && !ui.playing) {
                                native.setSeqStep(ui.armedTrack,
                                    ui.selectedStep, note)
                            }
                        }
                        noteCounts[note] = count + 1
                        ui.pressedNotes = ui.pressedNotes + note
                    }

                    fun releaseNote(note: Int) {
                        val count = noteCounts[note] ?: 0
                        if (count <= 1) {
                            noteCounts.remove(note)
                            native.noteOff(note)
                            ui.pressedNotes = ui.pressedNotes - note
                        } else {
                            noteCounts[note] = count - 1
                        }
                    }

                    fun releaseAll() {
                        for (touch in active.values) {
                            if (touch is Touch.Key && touch.note >= 0) {
                                releaseNote(touch.note)
                            }
                        }
                        active.clear()
                    }

                    try {
                        awaitPointerEventScope {
                            while (true) {
                                val event = awaitPointerEvent()
                                for (change in event.changes) {
                                    val id = change.id.value
                                    val pos = change.position
                                    if (change.pressed) {
                                        val held = active[id]
                                        if (held == null) {
                                            val note = geometry.noteAt(pos)
                                            if (note != null) {
                                                active[id] = Touch.Key(note)
                                                pressNote(note)
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            if (geometry.midiStatusAt(pos)) {
                                                active[id] = Touch.Button
                                                onMidiMenu()
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            if (geometry.arpChipAt(pos)) {
                                                active[id] = Touch.Button
                                                onToggleArp()
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            val tapeTrick = geometry.tapeTrickAt(
                                                pos, ui.mode)
                                            if (tapeTrick >= 0) {
                                                active[id] = Touch.Button
                                                onTapeTrick(tapeTrick)
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            if (geometry.projectHeaderAt(
                                                    pos, ui.mode)) {
                                                active[id] = Touch.Button
                                                onProjectMenu()
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            if (geometry.fxBadgeAt(
                                                    pos, ui.mode, ui.page)) {
                                                active[id] = Touch.Button
                                                onCycleFx()
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            if (geometry.synthEngineAt(
                                                    pos, ui.mode, ui.page)) {
                                                active[id] = Touch.Button
                                                onCycleEngine()
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            val seqCell = geometry.seqCellAt(
                                                pos, ui.mode, ui.page)
                                            if (seqCell != null) {
                                                active[id] = Touch.Button
                                                onSelectSeqCell(
                                                    seqCell.first,
                                                    seqCell.second)
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            val endlessCell =
                                                geometry.seqEndlessCellAt(
                                                    pos, ui.mode, ui.page)
                                            if (endlessCell != null) {
                                                active[id] = Touch.Button
                                                onSelectEndlessCell(
                                                    endlessCell)
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            val drumPad = geometry.drumPadAt(
                                                pos, ui.mode, ui.page)
                                            if (drumPad >= 0) {
                                                active[id] = Touch.Button
                                                if (ui.shift) {
                                                    onImportSample(drumPad)
                                                } else {
                                                    onSelectPad(drumPad)
                                                }
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            val encoder = geometry.encoderAt(pos)
                                            if (encoder >= 0) {
                                                val start = when {
                                                    ui.mode == 0 ->
                                                        ui.pages[ui.page][encoder]
                                                    ui.mode == 3 ->
                                                        ui.drumPages[ui.page][encoder]
                                                    ui.mode == 4 ->
                                                        ui.seqPages[ui.page][encoder]
                                                    ui.mode == 2 ->
                                                        mixerStartValue(ui, encoder)
                                                    ui.mode == 2 && ui.shift ->
                                                        (ui.trackPans[encoder] + 1f) / 2f
                                                    else ->
                                                        ui.trackLevels[encoder]
                                                }
                                                active[id] = Touch.Encoder(
                                                    encoder, pos.y, start)
                                                change.consume()
                                                continue
                                            }
                                            val tab = geometry.tKeyAt(pos)
                                            if (tab >= 0) {
                                                active[id] = Touch.Button
                                                if (ui.mode == 0 && tab == 0 &&
                                                    ui.shift) {
                                                    ui.shift = false
                                                    onCycleEngine()
                                                } else {
                                                    onSelectTab(tab)
                                                }
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            val preset = geometry.presetAt(pos)
                                            if (preset >= 0) {
                                                active[id] = Touch.Button
                                                when {
                                                    ui.mode == 0 && ui.shift ->
                                                        onSavePreset(preset)
                                                    ui.mode == 3 && ui.page == 0 &&
                                                        ui.shift ->
                                                        onImportSample(preset)
                                                    ui.mode == 3 && ui.page == 0 ->
                                                        onSelectPad(preset)
                                                    else -> onLoadPreset(preset)
                                                }
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            if (geometry.playRect.contains(pos.x, pos.y)) {
                                                active[id] = Touch.Button
                                                onPlay()
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            if (geometry.stopRect.contains(pos.x, pos.y)) {
                                                active[id] = Touch.Button
                                                onStop()
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            if (geometry.shiftRect.contains(pos.x, pos.y)) {
                                                active[id] = Touch.Button
                                                ui.shift = !ui.shift
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            val transport = geometry.transportAt(pos)
                                            if (transport >= 0) {
                                                active[id] = Touch.Button
                                                when (transport) {
                                                    0 -> onRewind()
                                                    3 -> onRecord()
                                                    4 -> onLoop()
                                                    5 -> ui.shift = !ui.shift
                                                    6 -> onLoopIn()
                                                    7 -> onLoopOut()
                                                    8 -> onUndo()
                                                    9 -> onSplit()
                                                    10 -> onLift()
                                                    else -> Unit
                                                }
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            val mode = geometry.modeAt(pos)
                                            if (mode >= 0) {
                                                active[id] = Touch.Button
                                                when (mode) {
                                                    0 -> onSelectMode(0)
                                                    1 -> onSelectMode(3)
                                                    2 -> onSelectMode(1)
                                                    3 -> onSelectMode(2)
                                                    4 -> onSelectMode(4)
                                                    else -> onSelectMode(5)
                                                }
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            active[id] = Touch.Ignore
                                            change.consume()
                                        } else {
                                            when (held) {
                                                is Touch.Encoder -> {
                                                    val detents = ((held.startY - pos.y) / detentPx)
                                                        .toInt()
                                                    if (detents != held.detents) {
                                                        val step =
                                                            if (ui.mode == 0 && ui.shift) {
                                                                1f / 256f
                                                            } else {
                                                                1f / 64f
                                                            }
                                                        val value =
                                                            (held.startValue + detents * step)
                                                                .coerceIn(0f, 1f)
                                                        if (ui.mode == 0) {
                                                            ui.pages[ui.page][held.index] =
                                                                value
                                                            onApplyKnob(held.index)
                                                        } else if (ui.mode == 3) {
                                                            ui.drumPages[ui.page][held.index] =
                                                                value
                                                            onApplyKnob(held.index)
                                                        } else if (ui.mode == 4) {
                                                            ui.seqPages[ui.page][held.index] =
                                                                value
                                                            onApplyKnob(held.index)
                                                        } else if (ui.mode == 2) {
                                                            mixerApply(ui, held.index,
                                                                value)
                                                            onApplyKnob(held.index)
                                                        } else {
                                                            ui.trackLevels[held.index] =
                                                                value
                                                            onTrackLevel(held.index)
                                                        }
                                                        held.detents = detents
                                                        haptic()
                                                    }
                                                }
                                                is Touch.Key -> {
                                                    val note = geometry.noteAt(pos)
                                                    if (note != held.note) {
                                                        if (held.note >= 0) {
                                                            releaseNote(held.note)
                                                        }
                                                        held.note = note ?: -1
                                                        if (note != null) {
                                                            pressNote(note)
                                                            haptic()
                                                        }
                                                    }
                                                }
                                                else -> Unit
                                            }
                                            change.consume()
                                        }
                                    } else {
                                        when (val ended = active.remove(id)) {
                                            is Touch.Key -> {
                                                if (ended.note >= 0) {
                                                    releaseNote(ended.note)
                                                }
                                            }
                                            is Touch.Encoder -> {
                                                if (ended.detents == 0) {
                                                    if (ui.mode == 0) {
                                                        ui.pages[ui.page][ended.index] =
                                                            defaultPageValue(
                                                                ui.page,
                                                                ended.index)
                                                        onApplyKnob(ended.index)
                                                    } else if (ui.mode == 3) {
                                                        ui.drumPages[ui.page][ended.index] =
                                                            defaultDrumPageValue(
                                                                ui.page,
                                                                ended.index)
                                                        onApplyKnob(ended.index)
                                                    } else if (ui.mode == 4) {
                                                        ui.seqPages[ui.page][ended.index] =
                                                            defaultSeqPageValue(
                                                                ui.page,
                                                                ended.index)
                                                        onApplyKnob(ended.index)
                                                    } else if (ui.mode == 2) {
                                                        mixerReset(ui, ended.index)
                                                        onApplyKnob(ended.index)
                                                    } else {
                                                        ui.trackLevels[ended.index] =
                                                            0.8f
                                                        onTrackLevel(ended.index)
                                                    }
                                                    haptic()
                                                }
                                            }
                                            else -> Unit
                                        }
                                        change.consume()
                                    }
                                }
                            }
                        }
                    } finally {
                        releaseAll()
                    }
                },
        ) {
            ui.screenTick
            drawPanel(bitmap, render)
        }
    }
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

private fun DrawScope.fillRound(color: Color, rect: RectF, radius: Float) {
    drawRoundRect(
        color = color,
        topLeft = Offset(rect.left, rect.top),
        size = Size(rect.width(), rect.height()),
        cornerRadius = CornerRadius(radius),
    )
}

private fun DrawScope.strokeRound(rect: RectF, radius: Float, width: Float,
                                  color: Color = NopColors.line) {
    drawRoundRect(
        color = color,
        topLeft = Offset(rect.left, rect.top),
        size = Size(rect.width(), rect.height()),
        cornerRadius = CornerRadius(radius),
        style = Stroke(width),
    )
}

private fun DrawScope.label(
    r: NopRender,
    text: String,
    x: Float,
    y: Float,
    size: Float,
    color: Color,
    align: APaint.Align = APaint.Align.LEFT,
    weight: NopFontWeight = NopFontWeight.Regular,
    spacing: Float = 0.03f,
) {
    r.painter.draw(this, text, x, y, size, color, align, weight, spacing)
}

private fun DrawScope.drawIconButton(
    r: NopRender,
    rect: RectF,
    icon: NopIcon,
    active: Boolean,
    accent: Color,
    tint: Color,
    stroke: Float,
) {
    fillRound(if (active) Color(0xFF1B232B) else Color(0xFF0F1318), rect, 6f)
    strokeRound(rect, 6f, stroke)
    if (active) {
        fillRound(accent, RectF(rect.left + 3f, rect.bottom - 4f,
            rect.right - 3f, rect.bottom - 1.5f), 1.5f)
    }
    drawNopIcon(icon,
        RectF(rect.left + 4f, rect.top + 3f, rect.right - 4f,
            rect.bottom - 3f), tint)
}

private val RateNames = arrayOf("1/32", "1/16", "1/8", "1/4")
private val ModeNames = arrayOf("UP", "DOWN", "UPDOWN", "RANDOM")

private fun panLabel(pan: Float): String =
    if (abs(pan) < 0.05f) "C"
    else if (pan < 0f) "L${(-pan * 100f).roundToInt()}"
    else "R${(pan * 100f).roundToInt()}"

private fun mixerStartValue(ui: NopUiState, i: Int): Float = when (ui.page) {
    0 -> if (ui.shift) (ui.trackPans[i] + 1f) / 2f else ui.trackLevels[i]
    1 -> (ui.trackPans[i] + 1f) / 2f
    2 -> ui.trackEq[i]
    else -> when (i) {
        0 -> ui.masterLevel
        1 -> ui.masterDrive
        2 -> ui.compThreshold
        else -> ui.compRatio
    }
}

private fun mixerApply(ui: NopUiState, i: Int, value: Float) {
    when (ui.page) {
        0 -> if (ui.shift) ui.trackPans[i] = value * 2f - 1f
             else ui.trackLevels[i] = value
        1 -> ui.trackPans[i] = value * 2f - 1f
        2 -> ui.trackEq[i] = value
        else -> when (i) {
            0 -> ui.masterLevel = value
            1 -> ui.masterDrive = value
            2 -> ui.compThreshold = value
            else -> ui.compRatio = value
        }
    }
}

private fun mixerReset(ui: NopUiState, i: Int) {
    when (ui.page) {
        0 -> if (ui.shift) ui.trackPans[i] = 0f else ui.trackLevels[i] = 0.8f
        1 -> ui.trackPans[i] = 0f
        2 -> ui.trackEq[i] = 0.5f
        else -> when (i) {
            0 -> ui.masterLevel = 0.8f
            1 -> ui.masterDrive = 0f
            2 -> ui.compThreshold = 1f
            else -> ui.compRatio = 0.14f
        }
    }
}

private val FxNames = arrayOf(
    arrayOf("TIME", "FEEDBACK", "TONE", "MIX"),
    arrayOf("RATE", "DEPTH", "TONE", "MIX"),
    arrayOf("DRIVE", "TONE", "ASYM", "MIX"),
    arrayOf("BITS", "RATE", "TONE", "MIX"),
)

private fun fxName(ui: NopUiState, i: Int): String =
    FxNames[ui.fxType.coerceIn(0, 3)][i]

private fun fxShown(ui: NopUiState, i: Int, v: Float): String =
    when (ui.fxType) {
        1 -> when (i) {
            0 -> String.format(Locale.US, "%.2f HZ",
                NopParams.fxChorusRate(v))
            1 -> "${(NopParams.fxFeedback(v) * 100f).roundToInt()}%"
            2 -> "${NopParams.fxTone(v).roundToInt()} HZ"
            else -> "${(NopParams.fxMix(v) * 100f).roundToInt()}%"
        }
        2 -> when (i) {
            0 -> "${(NopParams.fxDrive(v) * 100f).roundToInt()}%"
            1 -> "${NopParams.fxTone(v).roundToInt()} HZ"
            2 -> "${(NopParams.fxAsym(v) * 100f).roundToInt()}%"
            else -> "${(NopParams.fxMix(v) * 100f).roundToInt()}%"
        }
        3 -> when (i) {
            0 -> String.format(Locale.US, "%.0f BIT",
                NopParams.fxCrushBits(v))
            1 -> String.format(Locale.US, "%.1f KHZ",
                NopParams.fxCrushRateHz(v) / 1000f)
            2 -> "${NopParams.fxTone(v).roundToInt()} HZ"
            else -> "${(NopParams.fxMix(v) * 100f).roundToInt()}%"
        }
        else -> when (i) {
            0 -> formatMs(NopParams.fxTimeMs(v))
            1 -> "${(NopParams.fxFeedback(v) * 100f).roundToInt()}%"
            2 -> "${NopParams.fxTone(v).roundToInt()} HZ"
            else -> "${(NopParams.fxMix(v) * 100f).roundToInt()}%"
        }
    }

private fun mixerName(ui: NopUiState, i: Int): String = when (ui.page) {
    0 -> if (ui.shift) "PAN ${i + 1}" else "TRK ${i + 1}"
    1 -> "PAN ${i + 1}"
    2 -> "EQ ${i + 1}"
    else -> arrayOf("MASTER", "DRIVE", "THRESH", "RATIO")[i]
}

private fun mixerShown(ui: NopUiState, i: Int, normalized: Float): String =
    when (ui.page) {
        0 -> if (ui.shift) panLabel(ui.trackPans[i])
             else "${(ui.trackLevels[i] * 100f).roundToInt()}%"
        1 -> panLabel(ui.trackPans[i])
        2 -> String.format(Locale.US, "%+d%%",
            ((ui.trackEq[i] - 0.5f) * 200f).roundToInt())
        else -> when (i) {
            0 -> "${(ui.masterLevel * 100f).roundToInt()}%"
            1 -> "${(ui.masterDrive * 100f).roundToInt()}%"
            2 -> String.format(Locale.US, "%.1f DB",
                -24f + 24f * ui.compThreshold)
            else -> String.format(Locale.US, "%.1f:1",
                1f + 7f * ui.compRatio)
        }
    }

private fun formatMs(ms: Float): String =
    if (ms < 10f) {
        String.format(Locale.US, "%.1f MS", ms)
    } else {
        String.format(Locale.US, "%.0f MS", ms)
    }

private fun DrawScope.drawPanel(bitmap: Bitmap, r: NopRender) {
    val ui = r.ui
    val g = r.geometry
    val t = r.texts
    val body = g.body

    drawRect(NopColors.bg)

    // Body.
    drawRoundRect(
        color = Color.Black.copy(alpha = 0.55f),
        topLeft = Offset(body.left + 2f, body.top + 6f),
        size = Size(body.width(), body.height()),
        cornerRadius = CornerRadius(26f),
    )
    drawRoundRect(
        brush = Brush.verticalGradient(
            colors = listOf(NopColors.body0, NopColors.body1),
            startY = body.top,
            endY = body.bottom,
        ),
        topLeft = Offset(body.left, body.top),
        size = Size(body.width(), body.height()),
        cornerRadius = CornerRadius(24f),
    )
    strokeRound(body, 24f, 2.4f)
    drawRoundRect(
        color = NopColors.lineSoft,
        topLeft = Offset(body.left + 8f, body.top + 8f),
        size = Size(body.width() - 16f, body.height() - 16f),
        cornerRadius = CornerRadius(18f),
        style = Stroke(1.4f),
    )

    // Identity.
    drawCircle(
        color = NopColors.blue,
        radius = 4.5f,
        center = Offset(body.left + 30f, body.top + 28f),
    )
    val brandX = body.left + 44f
    val brandY = body.top + t.brand
    label(r, "NOP", brandX, brandY, t.brand, NopColors.ink,
        weight = NopFontWeight.Medium, spacing = 0.10f)
    val nopW = r.painter.measure("NOP", t.brand, NopFontWeight.Medium, 0.10f)
    label(r, "72", brandX + nopW + 6f, brandY, t.brand, NopColors.amber,
        weight = NopFontWeight.Medium, spacing = 0.10f)
    label(r, "DIGITAL TAPE INSTRUMENT", brandX,
        brandY + t.tiny * 1.35f, t.tiny, NopColors.dim, spacing = 0.10f)
    label(r, "6 VOICE / 4 TRACK / 48K / MIDI", body.right - 24f,
        body.top + 18f, t.small, NopColors.dim, APaint.Align.RIGHT,
        spacing = 0.06f)

    // Screen.
    val s = g.screen
    val bezel = RectF(s.left - 10f, s.top - 10f, s.right + 10f, s.bottom + 10f)
    fillRound(Color(0xFF0A0D11), bezel, 10f)
    strokeRound(bezel, 10f, 2.2f, NopColors.lineSoft)
    fillRound(Color.Black,
        RectF(s.left - 3f, s.top - 3f, s.right + 3f, s.bottom + 3f), 4f)
    drawIntoCanvas { canvas ->
        canvas.nativeCanvas.drawBitmap(bitmap, null, s, r.screenPaint)
    }

    // T1-T4.
    val colors = listOf(NopColors.blue, NopColors.mint, NopColors.bone,
        NopColors.amber)
    for (i in 0 until 4) {
        val rect = g.tKeys[i]
        val active = when (ui.mode) {
            0, 2, 3, 4 -> i == ui.page
            1 -> i == ui.armedTrack
            else -> false
        }
        fillRound(if (active) Color(0xFF171C22) else Color(0xFF0F1318), rect,
            5f)
        strokeRound(rect, 5f, 1.8f)
        if (active) {
            fillRound(colors[i],
                RectF(rect.left + 2f, rect.bottom - 3.5f, rect.right - 2f,
                    rect.bottom - 0.5f), 1.5f)
        }
        label(r, "T${i + 1}", rect.centerX(), rect.centerY() + t.label * 0.34f,
            t.label, if (active) NopColors.ink else NopColors.dim,
            APaint.Align.CENTER,
            weight = if (active) NopFontWeight.Medium else NopFontWeight.Regular,
            spacing = 0.04f)
    }

    // Encoders: synth pages on the left, track levels in tape/mixer modes.
    val pageNames = arrayOf(
        arrayOf("FM AMT", "RATIO", "TOPO", "DETUNE"),
        arrayOf("ATTACK", "DECAY", "SUSTAIN", "RELEASE"),
        arrayOf("TIME", "FEEDBACK", "TONE", "MIX"),
        arrayOf("RATE", "DEPTH", "SHAPE", "DEST"),
    )
    val pulsePageNames = arrayOf(
        arrayOf("WIDTH", "DETUNE", "SUB", "TONE"),
        arrayOf("ATTACK", "DECAY", "SUSTAIN", "RELEASE"),
        arrayOf("TIME", "FEEDBACK", "TONE", "MIX"),
        arrayOf("RATE", "DEPTH", "SHAPE", "DEST"),
    )
    val stringPageNames = arrayOf(
        arrayOf("DAMP", "BRIGHT", "DETUNE", "DECAY"),
        arrayOf("ATTACK", "DECAY", "SUSTAIN", "RELEASE"),
        arrayOf("TIME", "FEEDBACK", "TONE", "MIX"),
        arrayOf("RATE", "DEPTH", "SHAPE", "DEST"),
    )
    val wavePageNames = arrayOf(
        arrayOf("SHAPE", "DETUNE", "SUB", "TONE"),
        arrayOf("ATTACK", "DECAY", "SUSTAIN", "RELEASE"),
        arrayOf("TIME", "FEEDBACK", "TONE", "MIX"),
        arrayOf("RATE", "DEPTH", "SHAPE", "DEST"),
    )
    val clusterPageNames = arrayOf(
        arrayOf("SPREAD", "FIFTH", "TONE", "OCT"),
        arrayOf("ATTACK", "DECAY", "SUSTAIN", "RELEASE"),
        arrayOf("TIME", "FEEDBACK", "TONE", "MIX"),
        arrayOf("RATE", "DEPTH", "SHAPE", "DEST"),
    )
    val noisePageNames = arrayOf(
        arrayOf("COLOR", "CRACKLE", "TONE", "LEVEL"),
        arrayOf("ATTACK", "DECAY", "SUSTAIN", "RELEASE"),
        arrayOf("TIME", "FEEDBACK", "TONE", "MIX"),
        arrayOf("RATE", "DEPTH", "SHAPE", "DEST"),
    )
    val vaPageNames = arrayOf(
        arrayOf("SHAPE", "DETUNE", "CUTOFF", "RES"),
        arrayOf("ATTACK", "DECAY", "SUSTAIN", "RELEASE"),
        arrayOf("TIME", "FEEDBACK", "TONE", "MIX"),
        arrayOf("RATE", "DEPTH", "SHAPE", "DEST"),
    )
    val drumPageNames = arrayOf(
        arrayOf("TUNE", "DECAY", "TONE", "NOISE"),
        arrayOf("ATTACK", "DECAY", "SUSTAIN", "RELEASE"),
        arrayOf("TIME", "FEEDBACK", "TONE", "MIX"),
        arrayOf("RATE", "DEPTH", "SHAPE", "DEST"),
    )
    val seqPageNames = arrayOf(
        arrayOf("VELOCITY", "GATE", "SWING", "BPM"),
        arrayOf("VELOCITY", "GATE", "BARS", "BPM"),
        arrayOf("RATE", "MODE", "OCTAVES", "GATE"),
        arrayOf("RATE", "DENSITY", "OCTAVES", "GATE"),
    )
    val topologyNames = arrayOf("SERIAL", "PARALLEL", "TWIN", "STACK")
    val shapeNames = arrayOf("SINE", "TRI", "SAW", "SQR")
    val destNames = arrayOf("PITCH", "FM", "AMP", "PAN")
    for (i in 0 until 4) {
        val c = g.encoders[i]
        val rad = g.encoderR
        val isPan = ui.mode == 2 && ui.shift
        val isDrum = ui.mode == 3
        val isMixer = ui.mode == 2
        val normalized = when {
            ui.mode == 0 -> ui.pages[ui.page][i]
            isDrum -> ui.drumPages[ui.page][i]
            ui.mode == 4 -> ui.seqPages[ui.page][i]
            isMixer -> mixerStartValue(ui, i)
            isPan -> (ui.trackPans[i] + 1f) / 2f
            else -> ui.trackLevels[i]
        }
        drawCircle(Color.Black.copy(alpha = 0.50f), rad + 7f,
            Offset(c.x, c.y + 5f))
        drawCircle(Color(0xFF12171D), rad + 5f, c)
        drawCircle(NopColors.line, rad + 5f, c, style = Stroke(2.0f))
        drawCircle(colors[i], rad + 2f, c, style = Stroke(3.2f))
        drawCircle(
            brush = Brush.radialGradient(
                colors = listOf(Color(0xFF3A424C), Color(0xFF20262E),
                    Color(0xFF0B0E12)),
                center = Offset(c.x - rad * 0.3f, c.y - rad * 0.35f),
                radius = rad,
            ),
            radius = rad - 2f,
            center = c,
        )
        for (k in 0..10) {
            val a = Math.toRadians(-135.0 + k * 27.0)
            val x1 = c.x + (sin(a) * (rad + 8f)).toFloat()
            val y1 = c.y - (cos(a) * (rad + 8f)).toFloat()
            val x2 = c.x + (sin(a) * (rad + 12f)).toFloat()
            val y2 = c.y - (cos(a) * (rad + 12f)).toFloat()
            drawLine(NopColors.line, Offset(x1, y1), Offset(x2, y2), 1.5f)
        }
        val angle = Math.toRadians(-135.0 + normalized * 270.0)
        val tip = Offset(
            c.x + (sin(angle) * (rad - 10f)).toFloat(),
            c.y - (cos(angle) * (rad - 10f)).toFloat(),
        )
        drawLine(colors[i], c, tip, 3.2f, StrokeCap.Round)
        drawCircle(colors[i], 3.5f, c)

        val name = when {
            ui.mode == 0 -> when {
                ui.page == 2 -> fxName(ui, i)
                ui.page != 0 -> pageNames[ui.page][i]
                ui.synthEngine == 1 -> pulsePageNames[0][i]
                ui.synthEngine == 2 -> stringPageNames[0][i]
                ui.synthEngine == 3 -> wavePageNames[0][i]
                ui.synthEngine == 4 -> clusterPageNames[0][i]
                ui.synthEngine == 5 -> noisePageNames[0][i]
                ui.synthEngine == 6 -> vaPageNames[0][i]
                else -> pageNames[0][i]
            }
            isDrum -> if (ui.page == 2) fxName(ui, i)
                      else drumPageNames[ui.page][i]
            ui.mode == 4 -> seqPageNames[ui.page][i]
            isMixer -> mixerName(ui, i)
            isPan -> "PAN ${i + 1}"
            else -> "TRK ${i + 1}"
        }
        val shown = if (ui.mode == 0 && ui.page == 0 &&
            ui.synthEngine != 0) {
            when (ui.synthEngine) {
                1 -> when (i) {
                    0 -> "${(NopParams.pulseWidth(normalized) * 100f).roundToInt()}%"
                    1 -> String.format(Locale.US, "%+.0f CT",
                        NopParams.pulseDetune(normalized) * 100f)
                    2 -> "${(NopParams.pulseSub(normalized) * 100f).roundToInt()}%"
                    else -> "${NopParams.pulseTone(normalized).roundToInt()} HZ"
                }
                2 -> when (i) {
                    0 -> "${(NopParams.stringDamp(normalized) * 100f).roundToInt()}%"
                    1 -> "${(NopParams.stringBright(normalized) * 100f).roundToInt()}%"
                    2 -> String.format(Locale.US, "%+.0f CT",
                        NopParams.stringDetune(normalized) * 100f)
                    else -> String.format(Locale.US, "%.1f S",
                        NopParams.stringDecay(normalized))
                }
                3 -> when (i) {
                    0 -> "${(NopParams.waveShape(normalized) * 100f).roundToInt()}%"
                    1 -> String.format(Locale.US, "%+.0f CT",
                        NopParams.waveDetune(normalized) * 100f)
                    2 -> "${(NopParams.waveSub(normalized) * 100f).roundToInt()}%"
                    else -> "${NopParams.waveTone(normalized).roundToInt()} HZ"
                }
                4 -> when (i) {
                    0 -> "${(NopParams.clusterSpread(normalized) * 100f).roundToInt()}%"
                    1 -> "${(NopParams.clusterFifth(normalized) * 100f).roundToInt()}%"
                    2 -> "${NopParams.clusterTone(normalized).roundToInt()} HZ"
                    else -> "${(NopParams.clusterOct(normalized) * 100f).roundToInt()}%"
                }
                5 -> when (i) {
                    0 -> "${(NopParams.noiseColor(normalized) * 100f).roundToInt()}%"
                    1 -> "${(NopParams.noiseCrackle(normalized) * 100f).roundToInt()}%"
                    2 -> "${NopParams.noiseTone(normalized).roundToInt()} HZ"
                    else -> "${(NopParams.noiseLevel(normalized) * 100f).roundToInt()}%"
                }
                else -> when (i) {
                    0 -> "${(NopParams.vaShape(normalized) * 100f).roundToInt()}%"
                    1 -> String.format(Locale.US, "%+.0f CT",
                        NopParams.vaDetune(normalized) * 100f)
                    2 -> "${NopParams.vaCutoff(normalized).roundToInt()} HZ"
                    else -> "${(NopParams.vaRes(normalized) * 100f).roundToInt()}%"
                }
            }
        } else if (isDrum) {
            when (ui.page) {
                2 -> fxShown(ui, i, normalized)
                0 -> when (i) {
                    0 -> String.format(Locale.US, "%.2f X",
                        NopParams.drumTune(normalized))
                    1 -> formatMs(NopParams.drumDecay(normalized) * 1000f)
                    2 -> "${NopParams.drumTone(normalized).roundToInt()} HZ"
                    else -> "${(NopParams.drumNoise(normalized) * 100f).roundToInt()}%"
                }
                1 -> when (i) {
                    0 -> formatMs(NopParams.attackMs(normalized))
                    1 -> formatMs(NopParams.decayMs(normalized))
                    2 -> "${(NopParams.sustain(normalized) * 100f).roundToInt()}%"
                    else -> formatMs(NopParams.releaseMs(normalized))
                }
                2 -> when (i) {
                    0 -> formatMs(NopParams.fxTimeMs(normalized))
                    1 -> "${(NopParams.fxFeedback(normalized) * 100f).roundToInt()}%"
                    2 -> "${NopParams.fxTone(normalized).roundToInt()} HZ"
                    else -> "${(NopParams.fxMix(normalized) * 100f).roundToInt()}%"
                }
                else -> when (i) {
                    0 -> String.format(Locale.US, "%.2f HZ",
                        NopParams.lfoRate(normalized))
                    1 -> "${(NopParams.lfoDepth(normalized) * 100f).roundToInt()}%"
                    2 -> shapeNames[NopParams.lfoShape(normalized)]
                    else -> destNames[NopParams.lfoDest(normalized)]
                }
            }
        } else if (ui.mode == 4) {
            val bpm = NopParams.seqBpm(ui.seqPages[0][3])
            when (ui.page) {
                0 -> when (i) {
                    0 -> "${(NopParams.seqVelocity(normalized) * 100f).roundToInt()}%"
                    1 -> "${(NopParams.seqGate(normalized) * 100f).roundToInt()}%"
                    2 -> "${(NopParams.seqSwing(normalized) * 100f).roundToInt()}%"
                    else -> "${bpm.roundToInt()}"
                }
                1 -> when (i) {
                    0 -> "${(NopParams.seqVelocity(normalized) * 100f).roundToInt()}%"
                    1 -> "${(NopParams.seqGate(normalized) * 100f).roundToInt()}%"
                    2 -> "${NopParams.seqBars(normalized)}"
                    else -> "${bpm.roundToInt()}"
                }
                2 -> when (i) {
                    0 -> RateNames[NopParams.seqRateIndex(normalized)]
                    1 -> ModeNames[NopParams.seqRateIndex(normalized)]
                    2 -> "${NopParams.seqOctaves(normalized)}"
                    else -> "${(NopParams.seqGate(normalized) * 100f).roundToInt()}%"
                }
                else -> when (i) {
                    0 -> RateNames[NopParams.seqRateIndex(normalized)]
                    1 -> "${(NopParams.seqDensity(normalized) * 100f).roundToInt()}%"
                    2 -> "${NopParams.seqOctaves(normalized)}"
                    else -> "${(NopParams.seqGate(normalized) * 100f).roundToInt()}%"
                }
            }
        } else if (isMixer) {
            mixerShown(ui, i, normalized)
        } else if (isPan) {
            val pan = ui.trackPans[i]
            if (abs(pan) < 0.05f) "C" else if (pan < 0f)
                "L${(-pan * 100f).roundToInt()}"
            else "R${(pan * 100f).roundToInt()}"
        } else if (ui.mode != 0) {
            "${(normalized * 100f).roundToInt()}%"
        } else when (ui.page) {
            0 -> when (i) {
                0 -> "${(NopParams.fmAmount(normalized) * 100f).roundToInt()}%"
                1 -> String.format(Locale.US, "%.2f",
                    NopParams.fmRatio(normalized))
                2 -> topologyNames[NopParams.fmTopology(normalized)]
                else -> String.format(Locale.US, "%+.0f CT",
                    NopParams.fmDetune(normalized) * 100f)
            }
            1 -> when (i) {
                0 -> formatMs(NopParams.attackMs(normalized))
                1 -> formatMs(NopParams.decayMs(normalized))
                2 -> "${(NopParams.sustain(normalized) * 100f).roundToInt()}%"
                else -> formatMs(NopParams.releaseMs(normalized))
            }
            2 -> fxShown(ui, i, normalized)
            else -> when (i) {
                0 -> String.format(Locale.US, "%.2f HZ",
                    NopParams.lfoRate(normalized))
                1 -> "${(NopParams.lfoDepth(normalized) * 100f).roundToInt()}%"
                2 -> shapeNames[NopParams.lfoShape(normalized)]
                else -> destNames[NopParams.lfoDest(normalized)]
            }
        }
        label(r, name, c.x, g.labelY, t.label, colors[i],
            APaint.Align.CENTER,
            weight = NopFontWeight.Regular, spacing = 0.04f)
        label(r, shown, c.x, g.labelY + t.value * 1.35f, t.value,
            NopColors.ink, APaint.Align.CENTER,
            weight = NopFontWeight.Light, spacing = 0.02f)
    }

    // Presets. In the pattern page the same keys become the 9-16 bank
    // while Shift is held, so all sixteen steps are visible on the panel.
    val seqPattern = ui.mode == 4 && ui.page == 0
    val stepBank = if (seqPattern && ui.shift) 8 else 0
    for (i in 0 until 8) {
        val rect = g.presets[i]
        val active = (ui.mode == 0 && i == ui.activePreset) ||
            (seqPattern && stepBank + i == ui.selectedStep) ||
            (ui.mode == 2 && i < 4 &&
                (ui.trackMutes[i] || ui.trackSolos[i]))
        val activeColor = when {
            ui.mode == 2 && i < 4 && ui.trackSolos[i] -> NopColors.amber
            ui.mode == 2 && i < 4 && ui.trackMutes[i] -> NopColors.red
            seqPattern -> NopColors.blue
            else -> NopColors.bone
        }
        fillRound(if (active) Color(0xFF1C242C) else Color(0xFF0F1318), rect,
            4f)
        strokeRound(rect, 4f, 1.8f)
        if (active) {
            fillRound(activeColor,
                RectF(rect.left + 2f, rect.bottom - 3.5f, rect.right - 2f,
                    rect.bottom - 0.5f), 1.5f)
        }
        label(r, "${stepBank + i + 1}", rect.centerX(),
            rect.centerY() + t.label * 0.34f,
            t.label, if (active) NopColors.ink else NopColors.dim,
            APaint.Align.CENTER,
            weight = if (active) NopFontWeight.Medium else NopFontWeight.Regular,
            spacing = 0.02f)
    }

    // Transport: symbols only.
    val transportIcons = listOf(NopIcon.Rewind, NopIcon.Play, NopIcon.Stop,
        NopIcon.Record, NopIcon.Loop, NopIcon.Shift, NopIcon.In, NopIcon.Out,
        NopIcon.Undo, NopIcon.Split, NopIcon.Lift)
    val transportTints = listOf(NopColors.ink, NopColors.mint, NopColors.ink,
        NopColors.red, NopColors.amber, NopColors.bone, NopColors.blue,
        NopColors.blue, NopColors.dim, NopColors.dim, NopColors.dim)
    label(r, "TRANSPORT", g.transport[0].left, g.transport[0].top - 10f,
        t.tiny, NopColors.dim, spacing = 0.08f)
    for (i in transportIcons.indices) {
        val active = (i == 1 && ui.playing) ||
            (i == 3 && ui.recording) || (i == 4 && ui.loop) ||
            (i == 5 && ui.shift)
        val accent = when (i) {
            1 -> NopColors.mint
            3 -> NopColors.red
            5 -> NopColors.bone
            else -> NopColors.blue
        }
        val tint = if (active) accent else transportTints[i]
        drawIconButton(r, g.transport[i], transportIcons[i], active, accent,
            tint, maxOf(1.6f, g.h * 0.0023f))
    }

    // Modes: symbols only.
    val modeIcons = listOf(NopIcon.Synth, NopIcon.Drum, NopIcon.Tape,
        NopIcon.Mixer, NopIcon.Seq, NopIcon.Arp)
    val modeTints = listOf(NopColors.blue, NopColors.mint, NopColors.red,
        NopColors.bone, NopColors.blue, NopColors.amber)
    label(r, "MODES", g.modes[0].left, g.modes[0].top - 10f, t.tiny,
        NopColors.dim, spacing = 0.08f)
    for (i in modeIcons.indices) {
        val active = when (i) {
            0 -> ui.mode == 0
            1 -> ui.mode == 3
            2 -> ui.mode == 1
            3 -> ui.mode == 2
            4 -> ui.mode == 4 && ui.page != 2
            5 -> ui.mode == 4 && ui.page == 2
            else -> false
        }
        drawIconButton(r, g.modes[i], modeIcons[i], active, NopColors.amber,
            if (active) modeTints[i] else modeTints[i].copy(alpha = 0.62f),
            maxOf(1.6f, g.h * 0.0023f))
    }

    // Keyboard.
    val keys = g.keyboard
    fillRound(Color(0xFF0A0D11),
        RectF(keys.left - 6f, keys.top - 6f, keys.right + 6f,
            keys.bottom + 6f), 7f)
    val ww = keys.width() / 14f
    val gap = maxOf(1.5f, ww * 0.018f)
    for (i in 0 until 14) {
        val x = keys.left + i * ww
        val rect = RectF(x + gap / 2f, keys.top, x + ww - gap / 2f,
            keys.bottom)
        val down = ui.pressedNotes.contains(WhiteNotes[i])
        fillRound(if (down) NopColors.keyPressed else NopColors.keyWhite,
            rect, 3f)
        strokeRound(rect, 3f, 1.2f, Color(0xFF7A817C))
        drawLine(Color.White.copy(alpha = 0.35f),
            Offset(rect.left + 2f, rect.top + 2f),
            Offset(rect.right - 2f, rect.top + 2f), 1.2f)
    }
    val blackW = ww * 0.58f
    val blackH = keys.height() * 0.62f
    for (i in BlackPositions.indices) {
        val cx = keys.left + BlackPositions[i] * ww
        val rect = RectF(cx - blackW / 2f, keys.top, cx + blackW / 2f,
            keys.top + blackH)
        val down = ui.pressedNotes.contains(BlackNotes[i])
        fillRound(if (down) NopColors.keyBlackPressed else NopColors.keyBlack,
            rect, 2f)
        strokeRound(rect, 2f, 1.2f, Color.Black)
        drawLine(Color(0xFF2A3038),
            Offset(rect.left + 3f, rect.top + 3f),
            Offset(rect.right - 3f, rect.top + 3f), 1.2f)
    }
    label(r, "C3", keys.left + ww * 0.5f, keys.bottom - 6f, t.tiny,
        Color(0xFF6B716C), APaint.Align.CENTER, NopFontWeight.Regular)
    label(r, "C4", keys.left + ww * 7.5f, keys.bottom - 6f, t.tiny,
        Color(0xFF6B716C), APaint.Align.CENTER, NopFontWeight.Regular)

    // A tiny live marker so the screen's boot-to-synth transition reads.
    if (ui.screenTick == 0L) {
        drawCircle(NopColors.red, 3f,
            Offset(body.right - 30f, body.bottom - 20f))
    }
}
