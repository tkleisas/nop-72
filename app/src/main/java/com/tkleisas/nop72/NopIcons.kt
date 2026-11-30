package com.tkleisas.nop72

import android.graphics.RectF
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import kotlin.math.min
import kotlin.math.cos
import kotlin.math.sin

internal enum class NopIcon {
    Rewind, Play, Stop, Record, Loop, In, Out, Shift, Undo, Split, Lift,
    Synth, Drum, Tape, Mixer, Seq, Arp,
}

internal fun DrawScope.drawNopIcon(icon: NopIcon, bounds: RectF,
                                   color: Color) {
    val s = min(bounds.width(), bounds.height()) * 0.50f
    val cx = bounds.centerX()
    val cy = bounds.centerY()
    val sw = maxOf(1.8f, s * 0.15f)
    val cap = StrokeCap.Round
    val join = StrokeJoin.Round

    when (icon) {
        NopIcon.Play -> {
            val p = Path().apply {
                moveTo(cx - s * 0.30f, cy - s * 0.52f)
                lineTo(cx + s * 0.55f, cy)
                lineTo(cx - s * 0.30f, cy + s * 0.52f)
                close()
            }
            drawPath(p, color)
        }

        NopIcon.Stop -> drawRoundRect(
            color = color,
            topLeft = Offset(cx - s * 0.38f, cy - s * 0.38f),
            size = Size(s * 0.76f, s * 0.76f),
            cornerRadius = CornerRadius(s * 0.08f),
        )

        NopIcon.Record -> drawCircle(color, s * 0.40f, Offset(cx, cy))

        NopIcon.Rewind -> {
            val p = Path().apply {
                moveTo(cx - s * 0.05f, cy - s * 0.48f)
                lineTo(cx - s * 0.62f, cy)
                lineTo(cx - s * 0.05f, cy + s * 0.48f)
                close()
                moveTo(cx + s * 0.58f, cy - s * 0.48f)
                lineTo(cx + s * 0.01f, cy)
                lineTo(cx + s * 0.58f, cy + s * 0.48f)
                close()
            }
            drawPath(p, color)
        }

        NopIcon.Loop -> {
            val r = s * 0.40f
            drawArc(
                color = color,
                startAngle = 30f,
                sweepAngle = 300f,
                useCenter = false,
                topLeft = Offset(cx - r, cy - r),
                size = Size(r * 2f, r * 2f),
                style = Stroke(sw, cap = cap),
            )
            val a = Math.toRadians(330.0)
            val px = cx + (cos(a) * r).toFloat()
            val py = cy + (sin(a) * r).toFloat()
            val tx = -sin(a).toFloat()
            val ty = cos(a).toFloat()
            val tip = Offset(px + tx * s * 0.32f, py + ty * s * 0.32f)
            val base = Offset(px - tx * s * 0.04f, py - ty * s * 0.04f)
            val nx = -ty * s * 0.20f
            val ny = tx * s * 0.20f
            val p = Path().apply {
                moveTo(tip.x, tip.y)
                lineTo(base.x + nx, base.y + ny)
                lineTo(base.x - nx, base.y - ny)
                close()
            }
            drawPath(p, color)
        }

        NopIcon.In, NopIcon.Out -> {
            val dir = if (icon == NopIcon.In) 1f else -1f
            val bx = cx - dir * s * 0.45f
            drawLine(color, Offset(bx, cy - s * 0.48f),
                Offset(bx, cy + s * 0.48f), sw, cap)
            drawLine(color, Offset(bx, cy - s * 0.48f),
                Offset(bx + dir * s * 0.26f, cy - s * 0.48f), sw, cap)
            drawLine(color, Offset(bx, cy + s * 0.48f),
                Offset(bx + dir * s * 0.26f, cy + s * 0.48f), sw, cap)
            val p = Path().apply {
                moveTo(cx + dir * s * 0.05f, cy - s * 0.30f)
                lineTo(cx + dir * s * 0.52f, cy)
                lineTo(cx + dir * s * 0.05f, cy + s * 0.30f)
                close()
            }
            drawPath(p, color)
        }

        NopIcon.Shift -> {
            val p = Path().apply {
                moveTo(cx, cy - s * 0.58f)
                lineTo(cx + s * 0.48f, cy - s * 0.08f)
                lineTo(cx + s * 0.18f, cy - s * 0.08f)
                lineTo(cx + s * 0.18f, cy + s * 0.34f)
                lineTo(cx - s * 0.18f, cy + s * 0.34f)
                lineTo(cx - s * 0.18f, cy - s * 0.08f)
                lineTo(cx - s * 0.48f, cy - s * 0.08f)
                close()
            }
            drawPath(p, color, style = Stroke(sw, cap = cap, join = join))
        }

        NopIcon.Undo -> {
            drawArc(
                color = color,
                startAngle = 205f,
                sweepAngle = 225f,
                useCenter = false,
                topLeft = Offset(cx - s * 0.55f, cy - s * 0.32f),
                size = Size(s * 1.10f, s * 0.82f),
                style = Stroke(sw, cap = cap),
            )
            val head = Path().apply {
                moveTo(cx - s * 0.55f, cy - s * 0.32f)
                lineTo(cx - s * 0.55f, cy + s * 0.10f)
                lineTo(cx - s * 0.18f, cy - s * 0.20f)
            }
            drawPath(head, color,
                style = Stroke(sw, cap = cap, join = join))
        }

        NopIcon.Split -> {
            drawLine(color, Offset(cx - s * 0.52f, cy - s * 0.42f),
                Offset(cx + s * 0.48f, cy + s * 0.38f), sw, cap)
            drawLine(color, Offset(cx - s * 0.52f, cy + s * 0.42f),
                Offset(cx + s * 0.48f, cy - s * 0.38f), sw, cap)
            drawCircle(color, s * 0.11f,
                Offset(cx - s * 0.52f, cy - s * 0.48f),
                style = Stroke(sw * 0.75f))
            drawCircle(color, s * 0.11f,
                Offset(cx - s * 0.52f, cy + s * 0.48f),
                style = Stroke(sw * 0.75f))
        }

        NopIcon.Lift -> {
            drawLine(color, Offset(cx - s * 0.52f, cy - s * 0.10f),
                Offset(cx - s * 0.52f, cy + s * 0.46f), sw, cap)
            drawLine(color, Offset(cx - s * 0.52f, cy + s * 0.46f),
                Offset(cx + s * 0.52f, cy + s * 0.46f), sw, cap)
            drawLine(color, Offset(cx + s * 0.52f, cy + s * 0.46f),
                Offset(cx + s * 0.52f, cy - s * 0.10f), sw, cap)
            drawLine(color, Offset(cx, cy - s * 0.16f),
                Offset(cx, cy - s * 0.58f), sw, cap)
            drawLine(color, Offset(cx - s * 0.24f, cy - s * 0.36f),
                Offset(cx, cy - s * 0.58f), sw, cap)
            drawLine(color, Offset(cx + s * 0.24f, cy - s * 0.36f),
                Offset(cx, cy - s * 0.58f), sw, cap)
        }

        NopIcon.Synth -> {
            val p = Path()
            for (i in 0..24) {
                val x = cx - s * 0.62f + s * 1.24f * i / 24f
                val y = cy - sin(i / 24f * Math.PI.toFloat() * 4f) * s * 0.30f
                if (i == 0) p.moveTo(x, y) else p.lineTo(x, y)
            }
            drawPath(p, color, style = Stroke(sw, cap = cap, join = join))
        }

        NopIcon.Drum -> {
            val rx = s * 0.52f
            val topY = cy - s * 0.28f
            val bottomY = cy + s * 0.34f
            drawOval(
                color = color,
                topLeft = Offset(cx - rx, topY - s * 0.14f),
                size = Size(rx * 2f, s * 0.28f),
                style = Stroke(sw),
            )
            drawLine(color, Offset(cx - rx, topY),
                Offset(cx - rx, bottomY), sw, cap)
            drawLine(color, Offset(cx + rx, topY),
                Offset(cx + rx, bottomY), sw, cap)
            drawArc(
                color = color,
                startAngle = 0f,
                sweepAngle = 180f,
                useCenter = false,
                topLeft = Offset(cx - rx, bottomY - s * 0.14f),
                size = Size(rx * 2f, s * 0.28f),
                style = Stroke(sw, cap = cap),
            )
        }

        NopIcon.Tape -> {
            drawCircle(color, s * 0.28f, Offset(cx - s * 0.44f, cy),
                style = Stroke(sw))
            drawCircle(color, s * 0.28f, Offset(cx + s * 0.44f, cy),
                style = Stroke(sw))
            drawCircle(color, s * 0.07f, Offset(cx - s * 0.44f, cy))
            drawCircle(color, s * 0.07f, Offset(cx + s * 0.44f, cy))
            drawLine(color, Offset(cx - s * 0.62f, cy + s * 0.46f),
                Offset(cx + s * 0.62f, cy + s * 0.46f), sw * 0.8f, cap)
        }

        NopIcon.Mixer -> {
            for (i in -1..1) {
                val x = cx + i * s * 0.40f
                drawLine(color, Offset(x, cy - s * 0.50f),
                    Offset(x, cy + s * 0.50f), sw * 0.7f, cap)
                val y = cy + when (i) {
                    -1 -> -s * 0.18f
                    0 -> s * 0.12f
                    else -> -s * 0.02f
                }
                drawRoundRect(
                    color = color,
                    topLeft = Offset(x - s * 0.16f, y - s * 0.07f),
                    size = Size(s * 0.32f, s * 0.14f),
                    cornerRadius = CornerRadius(s * 0.03f),
                )
            }
        }

        NopIcon.Seq -> {
            for (row in 0..2) {
                for (col in 0..2) {
                    drawCircle(
                        color,
                        s * 0.075f,
                        Offset(cx + (col - 1) * s * 0.40f,
                            cy + (row - 1) * s * 0.40f),
                    )
                }
            }
        }

        NopIcon.Arp -> {
            val p = Path().apply {
                moveTo(cx - s * 0.58f, cy + s * 0.38f)
                lineTo(cx - s * 0.20f, cy + s * 0.06f)
                lineTo(cx - s * 0.20f, cy - s * 0.10f)
                lineTo(cx + s * 0.18f, cy - s * 0.10f)
                lineTo(cx + s * 0.18f, cy - s * 0.32f)
                lineTo(cx + s * 0.55f, cy - s * 0.32f)
            }
            drawPath(p, color, style = Stroke(sw, cap = cap, join = join))
            val head = Path().apply {
                moveTo(cx + s * 0.32f, cy - s * 0.52f)
                lineTo(cx + s * 0.58f, cy - s * 0.32f)
                lineTo(cx + s * 0.32f, cy - s * 0.12f)
            }
            drawPath(head, color,
                style = Stroke(sw, cap = cap, join = join))
        }
    }
}
