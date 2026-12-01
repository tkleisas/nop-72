#!/usr/bin/env python3
"""Build the 90-second NOP-72 promo video and its original soundtrack.

Requires numpy, Pillow and ffmpeg. Run from the repository root:
    python3 playstore/tools/make_video.py
"""
from __future__ import annotations

import math
import subprocess
import sys
import wave
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "playstore/tools"))
import make_graphics as g  # noqa: E402

OUT = ROOT / "playstore/video"
SR = 44100
DURATION = 90.0
FPS = 30


def midi_hz(note: int) -> float:
    return 440.0 * (2.0 ** ((note - 69) / 12.0))


def envelope(length: int, attack: float, decay: float, sustain: float,
             release: float) -> np.ndarray:
    a = min(max(1, int(attack * SR)), length)
    d = min(max(1, int(decay * SR)), max(1, length - a))
    r = min(max(1, int(release * SR)), max(1, length - a - d))
    env = np.full(length, sustain, dtype=np.float32)
    env[:a] = np.linspace(0.0, 1.0, a, dtype=np.float32)
    if d > 0:
        env[a:a + d] = np.linspace(1.0, sustain, d, dtype=np.float32)
    if r > 0:
        env[-r:] = np.linspace(sustain, 0.0, r, dtype=np.float32)
    return env


def add_note(mix: np.ndarray, start: int, length: int, note: int, gain: float,
             attack: float, decay: float, sustain: float, release: float,
             kind: str = "sine") -> None:
    if start >= mix.shape[0]:
        return
    length = min(length, mix.shape[0] - start)
    t = np.arange(length, dtype=np.float32) / SR
    freq = midi_hz(note)
    env = envelope(length, attack, decay, sustain, release)
    if kind == "saw":
        phase_l = (t * freq * 1.002) % 1.0
        phase_r = (t * freq * 0.998) % 1.0
        left = 2.0 * phase_l - 1.0
        right = 2.0 * phase_r - 1.0
        left = 0.75 * left + 0.25 * np.sin(2 * math.pi * freq * t)
        right = 0.75 * right + 0.25 * np.sin(2 * math.pi * freq * t)
    else:
        left = np.sin(2 * math.pi * freq * t)
        right = left
    mix[start:start + length, 0] += left * env * gain
    mix[start:start + length, 1] += right * env * gain


def add_kick(mix: np.ndarray, start: int, gain: float = 0.7) -> None:
    length = int(0.33 * SR)
    if start >= mix.shape[0]:
        return
    length = min(length, mix.shape[0] - start)
    t = np.arange(length, dtype=np.float32) / SR
    freq = 122.0 * np.exp(-t * 19.0) + 43.0
    phase = np.cumsum(2 * math.pi * freq / SR)
    body = np.sin(phase) * np.exp(-t * 9.0)
    click = (np.random.default_rng(start).random(length) * 2 - 1) * np.exp(-t * 70.0) * 0.05
    mix[start:start + length, 0] += (body + click) * gain
    mix[start:start + length, 1] += (body + click) * gain


def add_noise(mix: np.ndarray, start: int, length_s: float, gain: float,
              rng: np.random.Generator, tone: float = 1.0) -> None:
    length = int(length_s * SR)
    if start >= mix.shape[0]:
        return
    length = min(length, mix.shape[0] - start)
    t = np.arange(length, dtype=np.float32) / SR
    noise = rng.standard_normal(length).astype(np.float32)
    # Cheap high-pass for hats and band emphasis for snares.
    noise = noise - np.roll(noise, 1) * 0.85
    noise *= np.exp(-t * 18.0 / tone)
    mix[start:start + length, 0] += noise * gain
    mix[start:start + length, 1] += noise * gain * 0.92


def make_soundtrack() -> Path:
    mix = np.zeros((int(DURATION * SR), 2), dtype=np.float32)
    rng = np.random.default_rng(72)
    bar = 2.5  # 96 BPM, 4/4
    bar_samples = int(bar * SR)
    chords = [
        [45, 57, 60, 64, 69],  # Am
        [41, 53, 57, 60, 65],  # F
        [48, 55, 60, 64, 67],  # C
        [43, 55, 59, 62, 67],  # G
    ]
    roots = [33, 29, 36, 31]

    for bar_index in range(36):
        chord = chords[bar_index % 4]
        start = bar_index * bar_samples
        # Pad: a slow, wide chord.
        for note in chord[:4]:
            add_note(mix, start, int(bar * SR * 1.12), note, 0.072,
                     0.34, 0.30, 0.72, 0.75, "saw")
        # Bass on each beat.
        for beat in range(4):
            add_note(mix, start + beat * int(bar / 4 * SR),
                     int(0.58 * SR), roots[bar_index % 4], 0.16,
                     0.012, 0.08, 0.55, 0.25)
        # Plucked 16th arpeggio.
        arp = [chord[1] + 12, chord[2] + 12, chord[3] + 12, chord[1] + 24]
        for step in range(16):
            note = arp[step % len(arp)] + (12 if step in (7, 15) else 0)
            add_note(mix, start + step * int(bar / 16 * SR),
                     int(0.17 * SR), note, 0.048,
                     0.004, 0.045, 0.22, 0.10)
        # Drums.
        for beat in range(4):
            at = start + beat * int(bar / 4 * SR)
            if beat in (0, 2):
                add_kick(mix, at, 0.62)
            if beat in (1, 3):
                add_noise(mix, at, 0.20, 0.15, rng, tone=1.0)
            add_noise(mix, at + int(bar / 8 * SR), 0.055, 0.035, rng,
                      tone=0.35)

    # Gentle fade-in/out and final limiting.
    n = mix.shape[0]
    fade_in = int(1.5 * SR)
    fade_out = int(4.0 * SR)
    mix[:fade_in] *= np.linspace(0.0, 1.0, fade_in, dtype=np.float32)[:, None]
    mix[-fade_out:] *= np.linspace(1.0, 0.0, fade_out,
                                   dtype=np.float32)[:, None]
    peak = float(np.max(np.abs(mix))) or 1.0
    mix *= 0.88 / peak
    pcm = np.clip(mix * 32767.0, -32768, 32767).astype(np.int16)

    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / "soundtrack-90s.wav"
    with wave.open(str(path), "wb") as handle:
        handle.setnchannels(2)
        handle.setsampwidth(2)
        handle.setframerate(SR)
        handle.writeframes(pcm.tobytes())
    return path


def intro_frame() -> Image.Image:
    width, height = 1920, 1080
    image = g.background(width, height)
    draw = ImageDraw.Draw(image, "RGBA")
    mark = g.cassette_mark(430, with_wordmark=False, transparent=True)
    image.paste(mark, ((width - 430) // 2, 160), mark)

    word_font = g.font(g.FONT_MEDIUM, 170)
    left, right = "NOP", "-72"
    lw = draw.textlength(left, font=word_font)
    rw = draw.textlength(right, font=word_font)
    x = (width - lw - rw) / 2
    y = 610
    draw.text((x, y), left, font=word_font, fill=g.INK)
    draw.text((x + lw, y), right, font=word_font, fill=g.AMBER)

    sub = g.font(g.FONT_REGULAR, 30)
    text = "DIGITAL TAPE INSTRUMENT"
    tw = draw.textlength(text, font=sub)
    g.spaced_text(draw, (int((width - tw) / 2), 820), text, sub, g.DIM,
                  spacing=4)

    small = g.font(g.FONT_REGULAR, 22)
    text = "SEVEN SYNTHS  ·  FOUR TAPE TRACKS  ·  ANDROID + VST3"
    tw = draw.textlength(text, font=small)
    draw.text(((width - tw) / 2, 930), text, font=small, fill=g.FAINT)
    return image


def outro_frame() -> Image.Image:
    width, height = 1920, 1080
    image = g.background(width, height)
    draw = ImageDraw.Draw(image, "RGBA")
    word_font = g.font(g.FONT_MEDIUM, 150)
    left, right = "NOP", "-72"
    lw = draw.textlength(left, font=word_font)
    rw = draw.textlength(right, font=word_font)
    x = (width - lw - rw) / 2
    y = 170
    draw.text((x, y), left, font=word_font, fill=g.INK)
    draw.text((x + lw, y), right, font=word_font, fill=g.AMBER)

    sub = g.font(g.FONT_LIGHT, 50)
    text = "A digital tape instrument."
    tw = draw.textlength(text, font=sub)
    draw.text(((width - tw) / 2, 390), text, font=sub, fill=g.INK)

    play_font = g.font(g.FONT_MEDIUM, 40)
    text = "GET IT ON GOOGLE PLAY"
    tw = draw.textlength(text, font=play_font)
    box = ((width - tw) / 2 - 40, 525, (width + tw) / 2 + 40, 610)
    draw.rounded_rectangle(box, radius=24, outline=g.AMBER, width=3)
    draw.text(((width - tw) / 2, 548), text, font=play_font, fill=g.AMBER)

    url_font = g.font(g.FONT_REGULAR, 28)
    for i, text in enumerate((
            "tkleisas.github.io/nop-72",
            "github.com/tkleisas/nop-72",
            "Open source  ·  GPL-3.0-only  ·  no ads  ·  no accounts")):
        tw = draw.textlength(text, font=url_font)
        draw.text(((width - tw) / 2, 690 + i * 52), text, font=url_font,
                  fill=g.DIM if i < 2 else g.FAINT)
    return image


def make_scenes() -> list[Path]:
    OUT.mkdir(parents=True, exist_ok=True)
    scenes = [intro_frame()]
    scene_dir = ROOT / "playstore/screenshots/phone"
    for name in ("01-volt.png", "02-tape.png", "03-drums.png",
                 "04-sequencer.png", "05-mixer.png", "06-bitcrush.png",
                 "07-master.png", "08-chorus.png"):
        scenes.append(Image.open(scene_dir / name).convert("RGB"))
    scenes.append(outro_frame())
    paths = []
    for i, image in enumerate(scenes):
        path = OUT / f"scene-{i:02d}.png"
        image.save(path, optimize=True)
        paths.append(path)
    return paths


def build_video(soundtrack: Path, scenes: list[Path]) -> Path:
    output = OUT / "nop-72-promo-90s.mp4"
    inputs: list[str] = []
    for scene in scenes:
        inputs += ["-i", str(scene)]
    inputs += ["-i", str(soundtrack)]

    filters = []
    for i in range(len(scenes)):
        filters.append(
            f"[{i}:v]scale=1920:1080,"
            f"zoompan=z='min(zoom+0.00018,1.055)':"
            f"x='iw/2-(iw/zoom/2)':y='ih/2-(ih/zoom/2)':"
            f"d=300:s=1920x1080:fps={FPS},"
            f"trim=duration=10,setpts=PTS-STARTPTS[v{i}]")
    current = "v0"
    for i in range(1, len(scenes)):
        out = f"x{i}"
        filters.append(
            f"[{current}][v{i}]xfade=transition=fade:duration=1:"
            f"offset={9 + 9 * (i - 1)}[{out}]")
        current = out
    audio_index = len(scenes)
    filters.append(f"[{audio_index}:a]atrim=0:90,asetpts=PTS-STARTPTS[aout]")
    filters.append(f"[{current}]trim=duration=90,setpts=PTS-STARTPTS[vout]")

    command = [
        "ffmpeg", "-y", *inputs,
        "-filter_complex", ";".join(filters),
        "-map", "[vout]", "-map", "[aout]",
        "-c:v", "libx264", "-preset", "medium", "-crf", "18",
        "-pix_fmt", "yuv420p", "-r", str(FPS),
        "-c:a", "aac", "-b:a", "192k",
        "-movflags", "+faststart",
        "-metadata", "title=NOP-72 — Digital Tape Instrument",
        "-metadata", "artist=tkleisas",
        "-metadata", "comment=GPL-3.0-only · tkleisas.github.io/nop-72",
        str(output),
    ]
    subprocess.run(command, check=True)
    return output


def main() -> None:
    soundtrack = make_soundtrack()
    scenes = make_scenes()
    video = build_video(soundtrack, scenes)
    print(f"wrote {video}")
    for path in (soundtrack, video):
        print(path.name, path.stat().st_size)


if __name__ == "__main__":
    main()
