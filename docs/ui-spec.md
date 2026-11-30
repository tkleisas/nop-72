# UI specification

## Screen

The display is **640×320 logical pixels** (2× the original OP-1's 320×160),
drawn by C++ at **2× internally** and box-filtered down to a 640×320 ARGB
framebuffer. The supersampling gives the thick line work and Barlow type a
clean vector edge. Both frontends blit the same bitmap. The screen is a
display, not a touch surface; the encoders and keys are the instrument.

| Role | Color |
|---|---|
| Background | `#06090C` |
| Primary ink | `#E9F2F3` |
| Dim ink | `#7E8B96` |
| Rules | `#2C323B` |
| Encoder 1 / blue | `#6FD3FF` |
| Encoder 2 / mint | `#7CFFB2` |
| Encoder 3 / bone | `#EDE9DC` |
| Encoder 4 / amber | `#FFB15C` |
| Record | `#FF5A5A` |
| Play / ok | `#7CFFB2` |

The screen uses **Barlow** (Light / Regular / Medium), embedded as a TTF and
rasterized with `stb_truetype`. Large values are Light, labels are Regular,
and headings are Medium. There is no pixel font. Color is meaningful: it
links a parameter to an encoder or a transport state. Do not use color
decoratively.

The style is cold digital line art: **2–3 px rules with rounded joins**,
sparse fills, large negative space, and simple diagrams of the sound (scope,
ADSR, FM operators, tape lanes, faders). Reference the screen images in
`docs/references.md`; the early layout study is in `docs/mockups/`.

## Panel

The panel is native Compose (Android) and JUCE (desktop), driven by normalized
geometry and control IDs from core.

```
┌──────────────────────────────────────────────────────────────┐
│ NOP-72                                      DIGITAL TAPE     │
│                                                              │
│   [transport]        ┌──────────────────────┐   [modes]      │
│   play stop rec      │       SCREEN         │   synth        │
│   loop in out        │      320 × 160       │   drum         │
│   arrows shift       └──────────────────────┘   tape         │
│                      [T1] [T2] [T3] [T4]        mixer        │
│                                                              │
│                    (B)   (G)   (W)   (A)    ← encoders       │
│                                                              │
│                    [1][2][3][4][5][6][7][8]  ← presets       │
│                                                              │
│  ┌────────────────────────────────────────────────────────┐  │
│  │                  two-octave keyboard                   │  │
│  └────────────────────────────────────────────────────────┘  │
└──────────────────────────────────────────────────────────────┘
```

- Body: graphite, matte, slightly cool. Recessed screen. No logo or trade
  dress copied from Teenage Engineering.
- Encoders: knurled cylinders with colored anodized rings and a white
  indicator. Drag vertically; each detent is one step. Tap = select/confirm;
  long-press = reset. Haptics on detents.
- T1–T4: module select in synth/drum, track select in tape, page select in
  mixer.
- 1–8: preset snapshots in synth/drum; tape tricks in tape.
- Transport: **symbol keys only** — rewind, play, stop, record, loop, shift,
  in, out, undo, split, lift. Play/stop/record are filled; the rest are thick
  line symbols. No text labels.
- Modes: **symbol keys only** — synth (wave), drum, tape (reels), mixer
  (faders), sequencer (grid), arp (staircase). Color-coded, active mode has a
  bright underline.
- Buttons are large touch targets: the transport is a 3×4 block and the modes
  a 2×3 block; T1–T4 and 1–8 are enlarged; the keyboard spans the panel.
- Keyboard: two octaves, 14 white / 10 black keys. Black keys sit exactly on
  the white-key boundaries. Multi-touch, octave shift; no velocity on the
  glass by default, but MIDI velocity is honored.

### Android adaptation

Landscape, edge-to-edge, keep screen on. On a phone the screen and four
encoders are always visible; T1–T4 and 1–8 collapse to a single row under the
screen; the keyboard is one or two octaves depending on width. On tablets and
desktop the full panel is shown. The VST3 editor is resizable and can collapse
the keyboard; QWERTY note input is available on desktop.

## Interaction grammar

1. Pick a mode: SYNTH / DRUM / TAPE / MIXER.
2. In SYNTH/DRUM, pick a module with T1–T4:
   - T1 engine (four engine parameters)
   - T2 envelope (A, D, S, R)
   - T3 FX (effect type and four parameters)
   - T4 LFO (shape, rate, destination, amount)
3. The four encoder colors edit the four parameters shown on screen.
4. `1–8` load the eight snapshots. Long-press saves the current sound into
   the slot. Shift+key opens the engine/preset browser.
5. In TAPE, T1–T4 select tracks; `1–8` select tape tricks; the encoders edit
   speed, record level, loop in and loop out.
6. In MIXER, T1–T4 select levels/pan, EQ, master FX, drive/compressor.
7. SHIFT reveals secondary labels (fine values, alternate destinations,
   save/browser actions) in the same four colors.

## Pages

| Page | Content |
|---|---|
| Boot | NOP-72 wordmark, “6 VOICE DIGITAL TAPE MACHINE”, self-test lines |
| SYNTH T1 | engine graphic + four parameters (FM operators, pulse scope, string) |
| SYNTH T2 | ADSR graph with live stage dot + four values |
| SYNTH T3 | effect graphic + four parameters |
| SYNTH T4 | LFO shape/phase + destination + amount |
| DRUM | kit name, pad map, dynamic envelope |
| TAPE | four lanes, waveforms, playhead, loop markers, reels, speed |
| MIXER | four faders, pans, master VU, EQ curve |
| SEQ | pattern/endless/arp/tombola grids |
| COM | MIDI, sync, storage, settings |
| Help | contextual control map |

Slice 0 implements Boot and SYNTH T1 (a sine “engine” placeholder). The rest
follow in slices 1–3.

## Visual rules

- The screen is a technical instrument, not a phone app: no rounded cards, no
  material elevation, no bright accent blocks. Thin rules, precise labels.
- Animation is meaningful: playhead, reels, meters, envelope stage, LFO phase.
  Target 60 fps; the screen can update at 30 fps when idle.
- Every control has a label or an obvious icon; no mystery gestures.
- Haptics: encoder detents, key press/release, transport. No haptics on every
  screen redraw.
- Accessibility: native panel controls carry content descriptions; the screen
  has a text alternative via a “read screen” action (later).
