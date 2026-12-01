#!/usr/bin/env python3
"""Generate NOP-72 store graphics from the in-repo screenshots.

Requires Pillow and numpy. Run from the repository root:
    python3 playstore/tools/make_graphics.py
"""
from __future__ import annotations

import math
import textwrap
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
APP_VERSION = "0.1.2"
FONT_LIGHT = ROOT / "core/assets/fonts/Barlow-Light.ttf"
FONT_REGULAR = ROOT / "core/assets/fonts/Barlow-Regular.ttf"
FONT_MEDIUM = ROOT / "core/assets/fonts/Barlow-Medium.ttf"
OUT = ROOT / "playstore"
DOCS = ROOT / "docs"

BG = (6, 9, 12)
PANEL = (8, 11, 15)
INK = (233, 242, 243)
DIM = (147, 162, 173)
FAINT = (74, 86, 97)
RULE = (44, 50, 59)
BLUE = (111, 211, 255)
MINT = (124, 255, 178)
BONE = (237, 233, 220)
AMBER = (255, 177, 92)
RED = (255, 90, 90)


def font(path: Path, size: int) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(str(path), size=size)


def background(width: int, height: int) -> Image.Image:
    """Dark gradient with a soft blue/amber glow and a fine grid."""
    y, x = np.mgrid[0:height, 0:width]
    cx, cy = width * 0.60, height * 0.42
    distance = np.sqrt((x - cx) ** 2 + (y - cy) ** 2) / (max(width, height) * 0.85)
    base = np.clip(1.0 - distance, 0.0, 1.0)
    image = np.zeros((height, width, 3), dtype=np.float32)
    image[..., 0] = 5 + 7 * base
    image[..., 1] = 8 + 13 * base
    image[..., 2] = 11 + 20 * base

    # Warm corner glow.
    warm = np.exp(-(((x - width * 0.03) ** 2 + (y - height * 0.93) ** 2) /
                    (2 * (width * 0.32) ** 2)))
    image[..., 0] += warm * 10
    image[..., 1] += warm * 5
    image[..., 2] += warm * 2
    rgb = Image.fromarray(np.clip(image, 0, 255).astype(np.uint8), "RGB")
    draw = ImageDraw.Draw(rgb, "RGBA")
    step = max(48, width // 16)
    for gx in range(0, width, step):
        draw.line((gx, 0, gx, height), fill=(255, 255, 255, 6), width=1)
    for gy in range(0, height, step):
        draw.line((0, gy, width, gy), fill=(255, 255, 255, 6), width=1)
    return rgb


def spaced_text(draw: ImageDraw.ImageDraw, xy: tuple[int, int], text: str,
                text_font: ImageFont.FreeTypeFont, fill: tuple[int, int, int],
                spacing: int = 0) -> None:
    x, y = xy
    for char in text:
        draw.text((x, y), char, font=text_font, fill=fill)
        x += draw.textlength(char, font=text_font) + spacing


def cassette_mark(size: int, with_wordmark: bool,
                  transparent: bool = False) -> Image.Image:
    """Square, high-resolution brand mark used by the icon and web site."""
    scale = 4
    s = size * scale
    if transparent:
        image = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    else:
        image = background(s, s)
    draw = ImageDraw.Draw(image, "RGBA")

    # Cassette shell.
    box = (int(s * 0.135), int(s * 0.225), int(s * 0.865), int(s * 0.64))
    draw.rounded_rectangle(box, radius=int(s * 0.045), fill=(8, 11, 15, 255),
                           outline=RULE, width=max(2, s // 170))
    inner = (int(s * 0.165), int(s * 0.255), int(s * 0.835), int(s * 0.61))
    draw.rounded_rectangle(inner, radius=int(s * 0.03), fill=(13, 17, 22, 255),
                           outline=(44, 50, 59, 255), width=max(2, s // 340))

    # Reels.
    for cx, colour in ((0.33, BLUE), (0.67, MINT)):
        x = int(s * cx)
        y = int(s * 0.43)
        radius = int(s * 0.092)
        draw.ellipse((x - radius, y - radius, x + radius, y + radius),
                     outline=colour + (255,), width=max(2, s // 128))
        draw.ellipse((x - int(s * 0.016), y - int(s * 0.016),
                      x + int(s * 0.016), y + int(s * 0.016)), fill=BONE)
        for k in range(6):
            angle = math.radians(k * 60)
            x1 = x + math.cos(angle) * s * 0.020
            y1 = y + math.sin(angle) * s * 0.020
            x2 = x + math.cos(angle) * s * 0.086
            y2 = y + math.sin(angle) * s * 0.086
            draw.line((x1, y1, x2, y2), fill=colour + (255,),
                      width=max(2, s // 170))

    # Tape and playhead.
    draw.line((int(s * 0.42), int(s * 0.545), int(s * 0.58), int(s * 0.545)),
              fill=AMBER, width=max(2, s // 146))
    draw.ellipse((int(s * 0.482), int(s * 0.527),
                  int(s * 0.518), int(s * 0.563)), fill=AMBER)

    if with_wordmark:
        word_font = font(FONT_MEDIUM, int(s * 0.205))
        left, right = "NOP", "-72"
        left_width = draw.textlength(left, font=word_font)
        right_width = draw.textlength(right, font=word_font)
        start = (s - left_width - right_width) / 2
        y = int(s * 0.70)
        draw.text((start, y), left, font=word_font, fill=INK)
        draw.text((start + left_width, y), right, font=word_font, fill=AMBER)

        small = font(FONT_REGULAR, int(s * 0.034))
        label = "DIGITAL TAPE INSTRUMENT"
        width = draw.textlength(label, font=small)
        draw.text(((s - width) / 2, int(s * 0.935)), label, font=small, fill=DIM)

    return image.resize((size, size), Image.LANCZOS)


def make_icon() -> None:
    icon = cassette_mark(512, with_wordmark=True)
    icon.save(OUT / "graphics/icon-512.png", optimize=True)


def make_feature_graphic() -> None:
    width, height = 1024, 500
    image = background(width, height)
    draw = ImageDraw.Draw(image, "RGBA")

    # Cassette mark on the right, without the wordmark.
    mark = cassette_mark(360, with_wordmark=False, transparent=True)
    image.paste(mark, (610, 70), mark)

    # Brand block on the left.
    word_font = font(FONT_MEDIUM, 106)
    draw.text((62, 78), "NOP", font=word_font, fill=INK)
    nop_width = draw.textlength("NOP", font=word_font)
    draw.text((62 + nop_width, 78), "-72", font=word_font, fill=AMBER)

    spaced_text(draw, (66, 206), "DIGITAL TAPE INSTRUMENT",
                font(FONT_REGULAR, 22), MINT, spacing=2)

    body = font(FONT_LIGHT, 28)
    draw.text((66, 272), "Seven synths. Four tape tracks.", font=body, fill=INK)
    draw.text((66, 310), "Drums, sequencers, mixer and MIDI.", font=body, fill=DIM)
    draw.text((66, 348), "Local-first. No ads. No accounts.", font=body, fill=DIM)

    chip_font = font(FONT_MEDIUM, 18)
    draw.rounded_rectangle((66, 412, 278, 448), radius=18,
                           outline=AMBER, width=2)
    draw.text((86, 418), f"ANDROID 10+  ·  v{APP_VERSION}", font=chip_font, fill=AMBER)
    draw.rounded_rectangle((296, 412, 520, 448), radius=18,
                           outline=RULE, width=2)
    draw.text((316, 418), "OPEN SOURCE  ·  GPL-3.0", font=chip_font, fill=DIM)

    image.save(OUT / "graphics/feature-graphic-1024x500.png", optimize=True)


def rounded_screenshot(source: Path, width: int, height: int) -> Image.Image:
    image = Image.open(source).convert("RGB").resize((width, height),
                                                     Image.LANCZOS)
    mask = Image.new("L", (width, height), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, width, height), radius=18,
                                           fill=255)
    return image, mask


def make_screenshots() -> None:
    specs = [
        ("01-volt.png", "SYNTH / VOLT", "Seven synths.\nOne tape.",
         "FM, pulse, string, wave, cluster, noise and VOLT virtual analog.",
         DOCS / "screenshot-volt.png"),
        ("02-tape.png", "TAPE", "Tape you can see.",
         "Four tracks, moving reels, varispeed and a playhead that never hides.",
         DOCS / "screenshot-cassette.png"),
        ("03-drums.png", "DRUM", "Drums with punch.",
         "Eight synthesized pads, WAV sampling and per-pad shaping.",
         DOCS / "screenshot-drum.png"),
        ("04-sequencer.png", "SEQUENCER", "Patterns that move.",
         "Pattern, endless, arpeggio and tombola, free or transport-locked.",
         DOCS / "screenshot-seq.png"),
        ("05-mixer.png", "MIXER", "Mix by hand.",
         "Four faders, pan, tilt EQ, drive and a master compressor.",
         DOCS / "screenshot-mixer.png"),
        ("06-bitcrush.png", "INSERT FX", "Crush the signal.",
         "Delay, chorus, drive and bitcrush, each with its own knob bank.",
         DOCS / "screenshot-bitcrush.png"),
        ("07-master.png", "MASTER", "Glue the output.",
         "Compressor curve, drive and meters for the final stage.",
         DOCS / "screenshot-master.png"),
        ("08-chorus.png", "INSERT FX", "Color the mix.",
         "Chorus, LFO and animated engine views that show what you hear.",
         DOCS / "screenshot-fx.png"),
    ]
    out_dir = OUT / "screenshots/phone"
    out_dir.mkdir(parents=True, exist_ok=True)

    for name, kicker, headline, body, source in specs:
        width, height = 1920, 1080
        image = background(width, height)
        draw = ImageDraw.Draw(image, "RGBA")

        # Small brand lockup.
        spaced_text(draw, (92, 92), "NOP-72", font(FONT_MEDIUM, 30), INK,
                    spacing=1)
        spaced_text(draw, (206, 98), "DIGITAL TAPE INSTRUMENT",
                    font(FONT_REGULAR, 15), DIM, spacing=2)

        # Left column.
        spaced_text(draw, (92, 238), kicker, font(FONT_MEDIUM, 24), AMBER,
                    spacing=3)
        headline_font = font(FONT_MEDIUM, 78)
        draw.multiline_text((92, 290), headline, font=headline_font, fill=INK,
                            spacing=2)
        body_font = font(FONT_LIGHT, 30)
        body_text = "\n".join(textwrap.wrap(body, width=37))
        draw.multiline_text((96, 500), body_text, font=body_font, fill=DIM,
                            spacing=12)

        # Store-safe footer.
        footer = font(FONT_REGULAR, 20)
        draw.text((96, 956), "ANDROID 10+   ·   LOCAL-FIRST   ·   NO ADS",
                  font=footer, fill=FAINT)
        draw.line((96, 930, 620, 930), fill=RULE, width=1)

        # Screenshot panel with a soft shadow.
        shot_w, shot_h = 1070, 482
        shot_x, shot_y = 748, 300
        shot, mask = rounded_screenshot(source, shot_w, shot_h)
        shadow = Image.new("RGBA", (width, height), (0, 0, 0, 0))
        shadow_draw = ImageDraw.Draw(shadow)
        shadow_draw.rounded_rectangle(
            (shot_x + 12, shot_y + 20, shot_x + shot_w + 12, shot_y + shot_h + 20),
            radius=24, fill=(0, 0, 0, 180))
        shadow = shadow.filter(ImageFilter.GaussianBlur(18))
        image = Image.alpha_composite(image.convert("RGBA"), shadow).convert("RGB")
        draw = ImageDraw.Draw(image, "RGBA")
        image.paste(shot, (shot_x, shot_y), mask)
        draw.rounded_rectangle((shot_x, shot_y, shot_x + shot_w, shot_y + shot_h),
                               radius=18, outline=RULE, width=3)
        draw.rounded_rectangle((shot_x - 1, shot_y - 1,
                                shot_x + shot_w + 1, shot_y + shot_h + 1),
                               radius=19, outline=(15, 19, 24), width=2)

        image.save(out_dir / name, optimize=True)


def main() -> None:
    (OUT / "graphics").mkdir(parents=True, exist_ok=True)
    make_icon()
    make_feature_graphic()
    make_screenshots()
    print("wrote playstore/graphics and playstore/screenshots/phone")


if __name__ == "__main__":
    main()
