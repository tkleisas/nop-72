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
    val tiny = with(density) { 7.5.sp.toPx() }
    val small = with(density) { 8.5.sp.toPx() }
    val label = with(density) { 9.5.sp.toPx() }
    val value = with(density) { 11.5.sp.toPx() }
    val mode = with(density) { 12.5.sp.toPx() }
    val brand = with(density) { 20.sp.toPx() }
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

        val screenH = min(h * 0.44f, w * 0.215f)
        val screenW = screenH * 2f
        val screenY = h * 0.055f
        screen = RectF((w - screenW) / 2f, screenY,
            (w + screenW) / 2f, screenY + screenH)

        val tY = screen.bottom + h * 0.014f
        val tH = h * 0.050f
        val tGap = screenW * 0.012f
        tKeys = (0 until 4).map { i ->
            val left = screen.left + i * screenW / 4f
            RectF(left + tGap / 2f, tY, left + screenW / 4f - tGap / 2f,
                tY + tH)
        }

        encoderR = min(h * 0.048f, screenW * 0.06f)
        val encoderCy = tY + tH + h * 0.060f
        encoders = (0 until 4).map { i ->
            Offset(screen.left + screenW * (i + 0.5f) / 4f, encoderCy)
        }
        labelY = encoderCy + encoderR + h * 0.022f

        presetY = labelY + h * 0.07f
        val presetH = h * 0.045f
        val presetGap = screenW * 0.01f
        presets = (0 until 8).map { i ->
            val left = screen.left + i * screenW / 8f
            RectF(left + presetGap / 2f, presetY,
                left + screenW / 8f - presetGap / 2f, presetY + presetH)
        }

        val keyboardY = presetY + presetH + h * 0.015f
        keyboard = RectF(body.left + w * 0.035f, keyboardY,
            body.right - w * 0.035f, body.bottom - h * 0.01f)

        // A three-column transport block, four rows. Big enough for a thumb.
        val leftSpace = screen.left - body.left
        val sideMargin = w * 0.012f
        val gap = w * 0.006f
        val rowGap = h * 0.012f
        val transportW = min(h * 0.22f,
            (leftSpace - 2f * sideMargin - 2f * gap) / 3f)
        val transportH = h * 0.075f
        val transportBlockW = 3f * transportW + 2f * gap
        val transportX = body.left + (leftSpace - transportBlockW) / 2f
        val transportY = screen.top + h * 0.09f
        val rows = listOf(3, 3, 3, 2)
        val rects = mutableListOf<RectF>()
        for (row in rows.indices) {
            val count = rows[row]
            val y = transportY + row * (transportH + rowGap)
            val blockW = count * transportW + (count - 1) * gap
            val x0 = transportX + (transportBlockW - blockW) / 2f
            for (col in 0 until count) {
                val x = x0 + col * (transportW + gap)
                rects += RectF(x, y, x + transportW, y + transportH)
            }
        }
        transport = rects
        playRect = transport[1]
        stopRect = transport[2]
        shiftRect = transport[5]

        // Two-column mode block, centered in the right-hand space.
        val rightSpace = body.right - screen.right
        val modeGap = w * 0.007f
        val modeW = min(h * 0.26f,
            (rightSpace - 2f * sideMargin - modeGap) / 2f)
        val modeH = h * 0.075f
        val modeBlockW = 2f * modeW + modeGap
        val modeX = screen.right + (rightSpace - modeBlockW) / 2f
        val modeY = screen.top + h * 0.09f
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
    onLoadPreset: (Int) -> Unit,
    onTogglePlay: () -> Unit,
    onStop: () -> Unit,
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
                        if (count == 0) native.noteOn(note, 0.8f)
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
                                            val encoder = geometry.encoderAt(pos)
                                            if (encoder >= 0) {
                                                active[id] = Touch.Encoder(
                                                    encoder, pos.y,
                                                    ui.knobs[encoder])
                                                change.consume()
                                                continue
                                            }
                                            val tab = geometry.tKeyAt(pos)
                                            if (tab >= 0) {
                                                active[id] = Touch.Button
                                                if (tab == 0) {
                                                    haptic()
                                                } else {
                                                    onMessage("T${tab + 1} — SLICE 1")
                                                }
                                                change.consume()
                                                continue
                                            }
                                            val preset = geometry.presetAt(pos)
                                            if (preset >= 0) {
                                                active[id] = Touch.Button
                                                onLoadPreset(preset)
                                                haptic()
                                                change.consume()
                                                continue
                                            }
                                            if (geometry.playRect.contains(pos.x, pos.y)) {
                                                active[id] = Touch.Button
                                                onTogglePlay()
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
                                                onMessage(
                                                    "${transportLabels[transport]} — SLICE 2")
                                                change.consume()
                                                continue
                                            }
                                            val mode = geometry.modeAt(pos)
                                            if (mode >= 0) {
                                                active[id] = Touch.Button
                                                val message = when (mode) {
                                                    1 -> "DRUM — SLICE 3"
                                                    2 -> "TAPE — SLICE 2"
                                                    3 -> "MIXER — SLICE 1"
                                                    4 -> "SEQUENCER — SLICE 3"
                                                    5 -> "ARPEGGIO — SLICE 3"
                                                    else -> ""
                                                }
                                                if (message.isNotEmpty()) {
                                                    onMessage(message)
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
                                                        val step = if (ui.shift) {
                                                            1f / 256f
                                                        } else {
                                                            1f / 64f
                                                        }
                                                        ui.knobs[held.index] =
                                                            (held.startValue + detents * step)
                                                                .coerceIn(0f, 1f)
                                                        onApplyKnob(held.index)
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
                                                    ui.knobs[ended.index] =
                                                        defaultKnob(ended.index)
                                                    onApplyKnob(ended.index)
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
    val brandY = body.top + 38f
    label(r, "NOP", brandX, brandY, t.brand, NopColors.ink,
        weight = NopFontWeight.Medium, spacing = 0.10f)
    val nopW = r.painter.measure("NOP", t.brand, NopFontWeight.Medium, 0.10f)
    label(r, "72", brandX + nopW + 6f, brandY, t.brand, NopColors.amber,
        weight = NopFontWeight.Medium, spacing = 0.10f)
    label(r, "DIGITAL TAPE INSTRUMENT", brandX, brandY + t.tiny * 1.7f,
        t.tiny, NopColors.dim, spacing = 0.10f)
    label(r, "6 VOICE / 4 TRACK / 48K", body.right - 24f, body.top + 38f,
        t.small, NopColors.dim, APaint.Align.RIGHT, spacing = 0.06f)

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
        val active = i == 0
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

    // Encoders.
    val paramNames = arrayOf("PITCH", "LEVEL", "ATTACK", "RELEASE")
    for (i in 0 until 4) {
        val c = g.encoders[i]
        val rad = g.encoderR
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
        val angle = Math.toRadians(-135.0 + ui.knobs[i] * 270.0)
        val tip = Offset(
            c.x + (sin(angle) * (rad - 10f)).toFloat(),
            c.y - (cos(angle) * (rad - 10f)).toFloat(),
        )
        drawLine(colors[i], c, tip, 3.2f, StrokeCap.Round)
        drawCircle(colors[i], 3.5f, c)

        label(r, paramNames[i], c.x, g.labelY, t.label, colors[i],
            APaint.Align.CENTER,
            weight = NopFontWeight.Regular, spacing = 0.04f)
        val shown = when (i) {
            0 -> String.format(Locale.US, "%+.1f ST", -24f + 48f * ui.knobs[0])
            1 -> "${(ui.knobs[1] * 100f).roundToInt()}%"
            2 -> formatMs(NopParams.attackMs(ui.knobs[2]))
            else -> formatMs(NopParams.releaseMs(ui.knobs[3]))
        }
        label(r, shown, c.x, g.labelY + t.value * 1.35f, t.value,
            NopColors.ink, APaint.Align.CENTER,
            weight = NopFontWeight.Light, spacing = 0.02f)
    }

    // Presets.
    label(r, "SNAPSHOTS", g.presets[0].left, g.presetY - t.tiny * 0.6f,
        t.tiny, NopColors.faint, spacing = 0.08f)
    for (i in 0 until 8) {
        val rect = g.presets[i]
        val active = i == ui.activePreset
        fillRound(if (active) Color(0xFF1C242C) else Color(0xFF0F1318), rect,
            4f)
        strokeRound(rect, 4f, 1.8f)
        if (active) {
            fillRound(NopColors.bone,
                RectF(rect.left + 2f, rect.bottom - 3.5f, rect.right - 2f,
                    rect.bottom - 0.5f), 1.5f)
        }
        label(r, "${i + 1}", rect.centerX(), rect.centerY() + t.label * 0.34f,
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
        val active = (i == 1 && ui.playing) || (i == 5 && ui.shift)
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
        drawIconButton(r, g.modes[i], modeIcons[i], i == 0, NopColors.amber,
            if (i == 0) modeTints[i] else modeTints[i].copy(alpha = 0.62f),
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
        val down = ui.pressedNotes.contains(WhiteNotes[i]) ||
            ui.demoNote == WhiteNotes[i]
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
        val down = ui.pressedNotes.contains(BlackNotes[i]) ||
            ui.demoNote == BlackNotes[i]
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
