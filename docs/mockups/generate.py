#!/usr/bin/env python3
"""Generate NOP-72 visual mockups as SVG.

The mockups are a design target, not the renderer. They pin down the screen
pages, the panel proportions, the four encoder colors and the cold digital
palette before those decisions are encoded in C++.
"""

from __future__ import annotations

import html
import pathlib

OUT = pathlib.Path(__file__).resolve().parent

# ---------------------------------------------------------------------------
# Palette
# ---------------------------------------------------------------------------
BG = "#06090C"
BODY_0 = "#1B2027"
BODY_1 = "#101318"
LINE = "#2C323B"
LINE_SOFT = "#20252C"
INK = "#E9F2F3"
DIM = "#7E8B96"
FAINT = "#3A434D"
BLUE = "#6FD3FF"
MINT = "#7CFFB2"
BONE = "#EDE9DC"
AMBER = "#FFB15C"
RED = "#FF5A5A"
SCREEN_BG = "#06090C"
KEY_WHITE = "#D9DCD8"
KEY_BLACK = "#0B0D10"
KEY_EDGE = "#5A6168"

FONT = "DejaVu Sans Mono, Liberation Mono, monospace"


def esc(text: str) -> str:
    return html.escape(str(text), quote=True)


def text(x, y, s, size=12, fill=INK, anchor="start", weight="400",
         spacing=0.6, opacity=1.0):
    return (
        f'<text x="{x}" y="{y}" font-family="{FONT}" font-size="{size}" '
        f'font-weight="{weight}" fill="{fill}" text-anchor="{anchor}" '
        f'letter-spacing="{spacing}" opacity="{opacity}">{esc(s)}</text>'
    )


def rect(x, y, w, h, fill="none", stroke="none", sw=1, rx=0, opacity=1.0):
    return (
        f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" '
        f'fill="{fill}" stroke="{stroke}" stroke-width="{sw}" '
        f'opacity="{opacity}"/>'
    )


def line(x1, y1, x2, y2, stroke=LINE, sw=1, opacity=1.0):
    return (
        f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" '
        f'stroke="{stroke}" stroke-width="{sw}" opacity="{opacity}"/>'
    )


def circle(cx, cy, r, fill="none", stroke="none", sw=1, opacity=1.0):
    return (
        f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{fill}" '
        f'stroke="{stroke}" stroke-width="{sw}" opacity="{opacity}"/>'
    )


def path(d, fill="none", stroke="none", sw=1, opacity=1.0, cap="round"):
    return (
        f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" '
        f'stroke-linecap="{cap}" stroke-linejoin="round" opacity="{opacity}"/>'
    )


# ---------------------------------------------------------------------------
# Screen pages, 640 x 320
# ---------------------------------------------------------------------------
W, H = 640, 320


def screen_frame():
    return rect(0, 0, W, H, fill=SCREEN_BG)


def screen_header(mode, preset, tempo="120.0 BPM", rec=False):
    out = []
    out.append(rect(0, 0, W, 30, fill="#080B0F"))
    out.append(line(0, 30, W, 30, stroke=LINE_SOFT))
    out.append(text(16, 20, mode, 12, INK, weight="600", spacing=1.4))
    out.append(text(16 + 8 * len(mode) + 26, 20, preset, 11, DIM, spacing=0.8))
    out.append(text(W / 2, 20, "A  /  00:42:18", 11, BONE, anchor="middle",
                    spacing=0.8))
    out.append(text(W - 16, 20, tempo, 11, DIM, anchor="end", spacing=0.8))
    if rec:
        out.append(circle(W - 16 - 9 * len(tempo) - 24, 15, 5, fill=RED))
    return "\n".join(out)


def screen_footer(labels):
    """labels: [(color, label, value), ...] four entries."""
    out = []
    out.append(line(0, 274, W, 274, stroke=LINE_SOFT))
    col = W / 4
    for i, (color, label, value) in enumerate(labels):
        x = i * col + 16
        out.append(circle(x + 4, 292, 4, fill=color))
        out.append(text(x + 15, 289, label, 10, color, spacing=0.8))
        out.append(text(x + 15, 305, value, 12, INK, weight="500",
                        spacing=0.6))
    return "\n".join(out)


def screen_tabs(active=0):
    out = []
    names = ["ENGINE", "ENV", "FX", "LFO"]
    x = 16
    for i, name in enumerate(names):
        w = 86
        on = i == active
        out.append(rect(x, 38, w, 20, fill="#0D1116" if not on else "#141A20",
                        stroke=LINE if not on else LINE, rx=3))
        out.append(text(x + w / 2, 52, f"T{i+1} {name}", 9,
                        INK if on else DIM, anchor="middle", spacing=0.5))
        if on:
            out.append(rect(x, 56, w, 2, fill=[BLUE, MINT, BONE, AMBER][i]))
        x += w + 6
    return "\n".join(out)


def screen_tape():
    out = [screen_frame(), screen_header("TAPE", "01  SIDE A", rec=False)]
    out.append(screen_tabs(0).replace("T1 ENGINE", "T1 TRACK")
               .replace("T2 ENV", "T2 TRACK").replace("T3 FX", "T3 TRACK")
               .replace("T4 LFO", "T4 TRACK"))
    # reels
    for cx, cy in [(72, 96), (160, 96)]:
        out.append(circle(cx, cy, 22, stroke=LINE, sw=1))
        out.append(circle(cx, cy, 15, stroke=LINE_SOFT, sw=1))
        out.append(circle(cx, cy, 5, fill=DIM))
        for a in range(0, 360, 60):
            import math
            r = 13
            x2 = cx + r * math.cos(math.radians(a))
            y2 = cy + r * math.sin(math.radians(a))
            out.append(line(cx, cy, x2, y2, stroke=LINE, sw=1))
    out.append(text(198, 90, "TAPE 01", 13, INK, weight="600", spacing=1.2))
    out.append(text(198, 106, "6:00  /  4 TRACK  /  48K", 10, DIM,
                    spacing=0.5))
    # lanes
    lane_y = 136
    lane_h = 32
    colors = [BLUE, MINT, BONE, AMBER]
    for i in range(4):
        y = lane_y + i * (lane_h + 6)
        out.append(rect(16, y, W - 32, lane_h, fill="#0A0D11",
                        stroke=LINE_SOFT, rx=3))
        out.append(text(24, y + 20, str(i + 1), 11, colors[i], weight="600"))
        # waveform blocks
        import math
        for n in range(38):
            x = 46 + n * 14.5
            h = 4 + (math.sin(n * 0.7 + i * 1.3) * 0.5 + 0.5) * 18
            out.append(rect(x, y + lane_h / 2 - h / 2, 9, h,
                            fill=colors[i], opacity=0.55))
        # gaps / silence
        if i == 1:
            out.append(rect(300, y + 2, 70, lane_h - 4, fill="#0A0D11"))
        if i == 3:
            out.append(rect(460, y + 2, 110, lane_h - 4, fill="#0A0D11"))
    # playhead
    px = 388
    out.append(line(px, 130, px, 288, stroke=RED, sw=1.5))
    out.append(path(f"M {px-5} 124 L {px+5} 124 L {px} 132 Z", fill=RED))
    # loop markers
    out.append(line(196, 130, 196, 288, stroke=AMBER, sw=1, opacity=0.8))
    out.append(line(520, 130, 520, 288, stroke=AMBER, sw=1, opacity=0.8))
    out.append(text(196, 126, "IN", 9, AMBER, anchor="middle"))
    out.append(text(520, 126, "OUT", 9, AMBER, anchor="middle"))
    out.append(screen_footer([
        (BLUE, "SPEED", "1.00 X"),
        (MINT, "REC LVL", "-6.0 DB"),
        (BONE, "LOOP IN", "00:08"),
        (AMBER, "LOOP OUT", "00:24"),
    ]))
    return "\n".join(out)


def screen_synth():
    out = [screen_frame(), screen_header("SYNTH", "FM  /  PRESET 03")]
    out.append(screen_tabs(0))
    # operator diagram
    cx, cy = 326, 160
    ops = [(cx, cy - 52), (cx, cy), (cx - 76, cy + 52), (cx + 76, cy + 52)]
    # connections
    out.append(line(cx, cy - 52, cx, cy, stroke=LINE, sw=1))
    out.append(line(cx, cy, cx - 76, cy + 52, stroke=LINE, sw=1))
    out.append(line(cx, cy, cx + 76, cy + 52, stroke=LINE, sw=1))
    labels = [("OP1", "1.00", BLUE), ("OP2", "2.00", MINT),
              ("OP3", "0.50", BONE), ("OP4", "3.01", AMBER)]
    for (x, y), (name, ratio, color) in zip(ops, labels):
        out.append(path(f"M {x-30} {y} L {x-15} {y-26} L {x+15} {y-26} "
                        f"L {x+30} {y} L {x+15} {y+26} L {x-15} {y+26} Z",
                        fill="#0C1015", stroke=color, sw=1.4))
        out.append(text(x, y - 2, name, 10, color, anchor="middle",
                        weight="600"))
        out.append(text(x, y + 11, ratio, 9, INK, anchor="middle"))
    # parameter bars
    params = [
        (BLUE, "FM AMT", 0.62, "62"),
        (MINT, "RATIO", 0.38, "2.00"),
        (BONE, "TOPO", 0.25, "03"),
        (AMBER, "DETUNE", 0.55, "0.07"),
    ]
    for i, (color, name, value, shown) in enumerate(params):
        x = 16 + i * 156
        y = 246
        out.append(text(x, y - 6, name, 9, color, spacing=0.7))
        out.append(rect(x, y, 136, 5, fill="#121820", stroke=LINE_SOFT))
        out.append(rect(x, y, 136 * value, 5, fill=color))
        out.append(text(x + 136, y - 6, shown, 10, INK, anchor="end"))
    out.append(screen_footer([
        (BLUE, "WAVE", "SINE"),
        (MINT, "OUTPUT", "-8.0 DB"),
        (BONE, "VOICES", "6 / 6"),
        (AMBER, "TEMPO", "120.0"),
    ]))
    return "\n".join(out)


def screen_mixer():
    out = [screen_frame(), screen_header("MIXER", "T1 LEVELS / PAN")]
    # faders
    colors = [BLUE, MINT, BONE, AMBER]
    for i in range(4):
        x = 42 + i * 104
        out.append(text(x, 62, f"TRK {i+1}", 10, colors[i], spacing=0.6))
        out.append(rect(x + 28, 76, 6, 150, fill="#11161C", stroke=LINE_SOFT))
        level = [0.78, 0.54, 0.66, 0.42][i]
        y = 76 + (1 - level) * 150
        out.append(rect(x + 14, y - 4, 34, 12, fill="#1A2028",
                        stroke=colors[i], rx=2))
        out.append(line(x + 19, y + 2, x + 43, y + 2, stroke=colors[i]))
        out.append(text(x + 31, 248, f"{-6 - i*3}.0", 10, INK,
                        anchor="middle"))
        # pan
        out.append(line(x + 8, 262, x + 54, 262, stroke=LINE))
        out.append(circle(x + 8 + [35, 22, 40, 31][i], 262, 3, fill=colors[i]))
    # master VU
    out.append(line(494, 60, 494, 266, stroke=LINE_SOFT))
    out.append(text(512, 62, "MASTER", 10, INK, spacing=0.8))
    for i in range(18):
        y = 76 + i * 10
        on = i < 12
        c = MINT if on else LINE_SOFT
        out.append(rect(512, y, 34, 4, fill=c, opacity=0.9 if on else 0.7))
    out.append(text(512, 262, "-3.2 DB", 11, MINT, weight="500"))
    # EQ curve
    out.append(line(566, 60, 566, 266, stroke=LINE_SOFT))
    out.append(text(582, 62, "EQ", 10, BONE, spacing=0.8))
    eq = "M 582 190 C 596 130, 610 150, 622 170 C 630 184, 632 130, 636 120"
    out.append(path(eq, stroke=BONE, sw=1.3))
    out.append(line(580, 174, 638, 174, stroke=LINE_SOFT))
    out.append(screen_footer([
        (BLUE, "TRK 1", "-6.0 / C"),
        (MINT, "TRK 2", "-9.0 / L"),
        (BONE, "TRK 3", "-12.0 / R"),
        (AMBER, "TRK 4", "-15.0 / C"),
    ]))
    return "\n".join(out)


def screen_svg(name, body):
    return (
        '<?xml version="1.0" encoding="UTF-8"?>\n'
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" '
        f'viewBox="0 0 {W} {H}">\n'
        f'<title>NOP-72 {esc(name)}</title>\n'
        f'{body}\n</svg>\n'
    )


# ---------------------------------------------------------------------------
# Panel, 1200 x 600
# ---------------------------------------------------------------------------
PW, PH = 1200, 660


def knob(cx, cy, color, value, label, shown):
    out = []
    out.append(circle(cx, cy + 4, 38, fill="#080A0D", opacity=0.55))
    out.append(circle(cx, cy, 35, fill="url(#metal)", stroke="#2A3038", sw=1))
    out.append(circle(cx, cy, 28, fill="#0D1014", stroke="#343B44", sw=1))
    out.append(circle(cx, cy, 22, fill="url(#knob)", stroke="#1E242B", sw=1))
    # colored ring
    out.append(circle(cx, cy, 31, stroke=color, sw=2.2, opacity=0.95))
    # ticks
    import math
    for i in range(11):
        a = math.radians(-135 + i * 27)
        r1, r2 = 36, 40
        out.append(line(cx + r1 * math.sin(a), cy - r1 * math.cos(a),
                        cx + r2 * math.sin(a), cy - r2 * math.cos(a),
                        stroke=LINE, sw=1))
    # indicator
    a = math.radians(-135 + value * 270)
    out.append(line(cx, cy, cx + 20 * math.sin(a), cy - 20 * math.cos(a),
                    stroke=color, sw=2.2))
    out.append(circle(cx, cy, 3, fill=color))
    out.append(text(cx, cy + 66, label, 10, color, anchor="middle",
                    spacing=0.8))
    out.append(text(cx, cy + 83, shown, 12, INK, anchor="middle",
                    weight="500"))
    return "\n".join(out)


def key(x, y, w, h, label, active=False, color=BLUE, small=False):
    fill = "#171C22" if not active else "#1C242C"
    out = [rect(x, y, w, h, fill=fill, stroke=LINE, sw=1, rx=4)]
    if active:
        out.append(rect(x + 1, y + h - 3, w - 2, 2, fill=color, rx=1))
    out.append(text(x + w / 2, y + h / 2 + 4, label, 9 if small else 10,
                    INK if active else DIM, anchor="middle", spacing=0.7))
    return "\n".join(out)


def transport_button(x, y, w, label, active=False, color=INK):
    out = [rect(x, y, w, 32, fill="#0F1318", stroke=LINE, rx=4)]
    out.append(text(x + w / 2, y + 21, label, 9,
                    color if active else DIM, anchor="middle", spacing=0.8))
    return "\n".join(out)


def mode_button(x, y, w, label, active=False):
    return key(x, y, w, 38, label, active, AMBER, small=False)


def keyboard(x, y, w, h):
    out = []
    whites = 14
    kw = w / whites
    # white keys
    for i in range(whites):
        kx = x + i * kw
        out.append(rect(kx + 1, y, kw - 2, h, fill=KEY_WHITE,
                        stroke="#8B918C", sw=0.8, rx=2))
        out.append(rect(kx + 3, y + 4, kw - 6, h - 8, fill="#E7E9E4",
                        rx=1, opacity=0.5))
    # black keys relative to white-key boundaries
    black_positions = [0.7, 1.7, 3.7, 4.7, 5.7, 7.7, 8.7, 10.7, 11.7, 12.7]
    for pos in black_positions:
        bx = x + pos * kw
        bw = kw * 0.58
        out.append(rect(bx - bw / 2, y, bw, h * 0.62, fill=KEY_BLACK,
                        stroke="#000000", sw=0.8, rx=2))
        out.append(rect(bx - bw / 2 + 2, y + 3, bw - 4, h * 0.5,
                        fill="#14171A", rx=1))
    # octave labels
    for i, label in [(0, "C3"), (7, "C4")]:
        out.append(text(x + i * kw + kw / 2, y + h - 5, label, 8, "#6B716C",
                        anchor="middle"))
    return "\n".join(out)


def panel_svg(screen_body):
    out = []
    out.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="{PW}" '
               f'height="{PH}" viewBox="0 0 {PW} {PH}">')
    out.append("<defs>")
    out.append(
        '<linearGradient id="body" x1="0" y1="0" x2="0" y2="1">'
        f'<stop offset="0" stop-color="{BODY_0}"/>'
        f'<stop offset="1" stop-color="{BODY_1}"/>'
        '</linearGradient>'
    )
    out.append(
        '<radialGradient id="metal" cx="0.35" cy="0.30" r="0.8">'
        '<stop offset="0" stop-color="#3A424C"/>'
        '<stop offset="0.55" stop-color="#20262E"/>'
        '<stop offset="1" stop-color="#0B0E12"/>'
        '</radialGradient>'
    )
    out.append(
        '<linearGradient id="knob" x1="0" y1="0" x2="0" y2="1">'
        '<stop offset="0" stop-color="#232A32"/>'
        '<stop offset="1" stop-color="#0A0D11"/>'
        '</linearGradient>'
    )
    out.append(
        '<linearGradient id="key" x1="0" y1="0" x2="0" y2="1">'
        '<stop offset="0" stop-color="#E7E9E4"/>'
        '<stop offset="1" stop-color="#C9CCC6"/>'
        '</linearGradient>'
    )
    out.append("</defs>")
    out.append(rect(0, 0, PW, PH, fill=BG))
    out.append(rect(18, 14, PW - 36, PH - 28, fill="url(#body)",
                    stroke="#2A3038", sw=1, rx=18))
    out.append(rect(26, 22, PW - 52, PH - 44, fill="none",
                    stroke="#252B33", sw=1, rx=14))
    # top identity
    out.append(circle(46, 40, 4, fill=BLUE))
    out.append(text(60, 45, "NOP", 16, INK, weight="600", spacing=4.2))
    out.append(text(111, 45, "72", 16, AMBER, weight="600", spacing=4.2))
    out.append(text(60, 59, "DIGITAL TAPE INSTRUMENT", 7, DIM, spacing=1.8))
    out.append(text(PW - 44, 42, "6 VOICE  /  4 TRACK  /  48K", 8, DIM,
                    anchor="end", spacing=1.2))
    # screen bezel
    out.append(rect(330, 62, 540, 286, fill="#0A0D11", stroke="#252B33", rx=8))
    out.append(rect(337, 69, 526, 272, fill="#000000", stroke="#1B2027", rx=4))
    out.append(f'<g transform="translate(355 82) scale(0.765625)">')
    out.append(screen_body)
    out.append("</g>")
    # T1-T4 module keys
    tx = 345
    for i, name in enumerate(["T1", "T2", "T3", "T4"]):
        out.append(key(tx + i * 128, 360, 116, 26, name, i == 0,
                       [BLUE, MINT, BONE, AMBER][i], small=True))
    # encoders
    labels = [("FM AMT", "62"), ("RATIO", "2.00"), ("TOPO", "03"),
              ("DETUNE", "0.07")]
    values = [0.72, 0.55, 0.38, 0.62]
    colors = [BLUE, MINT, BONE, AMBER]
    for i, (label, shown) in enumerate(labels):
        out.append(knob(420 + i * 120, 438, colors[i], values[i], label, shown))
    # 1-8 preset keys
    for i in range(8):
        out.append(key(345 + i * 64, 536, 56, 24, str(i + 1), i == 2,
                       BONE, small=True))
    # transport column
    out.append(text(52, 100, "TRANSPORT", 8, DIM, spacing=1.4))
    out.append(transport_button(52, 112, 62, "REW"))
    out.append(transport_button(120, 112, 62, "PLAY", True, MINT))
    out.append(transport_button(188, 112, 62, "STOP"))
    out.append(transport_button(256, 112, 62, "REC", False, RED))
    out.append(transport_button(52, 154, 84, "LOOP", True, AMBER))
    out.append(transport_button(142, 154, 56, "IN"))
    out.append(transport_button(204, 154, 56, "OUT"))
    out.append(transport_button(266, 154, 52, "SHIFT", False, BONE))
    out.append(transport_button(52, 196, 84, "UNDO"))
    out.append(transport_button(142, 196, 84, "SPLIT"))
    out.append(transport_button(232, 196, 86, "LIFT"))
    # modes column
    out.append(text(902, 100, "MODES", 8, DIM, spacing=1.4))
    out.append(mode_button(902, 112, 118, "SYNTH", True))
    out.append(mode_button(1026, 112, 118, "DRUM"))
    out.append(mode_button(902, 156, 118, "TAPE"))
    out.append(mode_button(1026, 156, 118, "MIXER"))
    out.append(mode_button(902, 200, 118, "SEQ"))
    out.append(mode_button(1026, 200, 118, "ARP"))
    # keyboard
    out.append(keyboard(80, 574, 1040, 70))
    # bottom legend
    out.append(text(80, 568, "C3", 8, DIM, spacing=0.6))
    out.append(text(1120, 568, "C5", 8, DIM, anchor="end", spacing=0.6))
    out.append("</svg>")
    return "\n".join(out)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "screen-tape.svg").write_text(screen_svg("TAPE screen", screen_tape()))
    (OUT / "screen-synth.svg").write_text(screen_svg("SYNTH screen", screen_synth()))
    (OUT / "screen-mixer.svg").write_text(screen_svg("MIXER screen", screen_mixer()))
    (OUT / "panel.svg").write_text(panel_svg(screen_synth()))

    index = """<!doctype html>
<html lang="en">
<meta charset="utf-8">
<title>NOP-72 visual direction</title>
<style>
  :root { color-scheme: dark; }
  body { margin: 0; padding: 40px; background: #06090c; color: #e9f2f3;
         font: 14px/1.5 "DejaVu Sans Mono", monospace; }
  h1 { font-weight: 500; letter-spacing: .2em; font-size: 18px; }
  h2 { font-weight: 400; letter-spacing: .15em; font-size: 11px;
       color: #7e8b96; margin-top: 40px; }
  img { max-width: 100%; display: block; border: 1px solid #20252c; }
  .screens { display: grid; grid-template-columns: repeat(3, 1fr); gap: 16px; }
  .screens img { width: 100%; }
  a { color: #6fd3ff; }
</style>
<h1>NOP-72 / VISUAL DIRECTION</h1>
<p>Cold digital line art, four colour-coded encoders, 320x160 logical screen.
Mockup only; the panel is native Compose/JUCE and the screen is a C++ bitmap.</p>
<h2>PANEL</h2>
<img src="panel.svg" alt="NOP-72 panel mockup">
<h2>SCREEN PAGES</h2>
<div class="screens">
  <div><img src="screen-tape.svg" alt="Tape screen"><p>TAPE</p></div>
  <div><img src="screen-synth.svg" alt="Synth screen"><p>SYNTH / T1</p></div>
  <div><img src="screen-mixer.svg" alt="Mixer screen"><p>MIXER</p></div>
</div>
</html>
"""
    (OUT / "index.html").write_text(index)
    print("wrote panel.svg, three screens and index.html")


if __name__ == "__main__":
    main()
