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
│ NOP-72                                   6 VOICE / 4 TRACK    │
│ ┌─────────────────────────────┐  TRANSPORT          MODES    │
│ │                             │  [◀◀][▶][■]        [∿][drum] │
│ │           SCREEN            │  [●][↻][⇧]        [tape][mix]│
│ │          ~half width        │  [in][out][undo]   [seq][arp]│
│ │                             │  [split][lift]               │
│ └─────────────────────────────┘  (B)  (G)  (W)  (A)  ← knobs │
│ [T1] [T2] [T3] [T4]              [1][2][3][4][5][6][7][8]    │
│ ┌──────────────────────────────────────────────────────────┐ │
│ │                full-width keyboard (taller)              │ │
│ └──────────────────────────────────────────────────────────┘ │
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

Landscape, edge-to-edge, keep screen on. The phone layout puts the screen on
the left, the transport/mode blocks and the four encoders on the right, and
the keyboard across the full bottom width. This gives the keyboard roughly
200 px of height and makes the encoders larger. T1–T4 sit under the screen;
1–8 sit under the encoders. On tablets and desktop the same proportions
scale; the VST3 editor is resizable and can collapse the keyboard. QWERTY
note input is available on desktop.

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
| SYNTH T1 | engine graphic + four parameters; global ARP status chip in the header |
| SYNTH T2 | ADSR graph with live stage dot + four values |
| SYNTH T3 | effect graphic + four parameters |
| SYNTH T4 | LFO shape/phase + destination + amount |
| DRUM | eight-pad kit grid, selected pad, SMP badges, TUNE/DECAY/TONE/NOISE, dynamic envelope |
| SEQ | PATTERN grid, ENDLESS loop, ARP and TOMBO pages with rate/density |
| TAPE | four lanes, waveforms, playhead, loop markers, reels, speed |
| MIXER | four faders, pans, master VU, EQ curve |
| SEQ | pattern/endless/arp/tombola grids |
| COM | MIDI, sync, storage, settings |
| Help | contextual control map |

Slice 1–16 implement Boot, SYNTH T1 (tap the engine badge or press Shift + T1
to cycle FM, PULSE, STRING, WAVE, CLUSTER, NOISE and VOLT; animated engine
scopes and FM operator diagram), T2 (ADSR graph), T3 (selectable insert FX),
T4 (LFO), DRUM (eight-pad KIT page, dynamic envelope,
FX/LFO), SEQ (PATTERN, ENDLESS, ARP, TOMBO), TAPE (four lanes, real waveform,
loop and split markers, playhead, speed/loop/armed/used footer) and MIXER
(four faders, pans, mute, master).
T1–T4 select the module in SYNTH/DRUM, the armed track in TAPE, and mute in
MIXER. In DRUM/KIT, tap a pad or press 1–8 to select it; Shift + pad or
Shift + 1–8 imports a WAV.

SEQ mode is on mode key 5; the ARP key is a shortcut to the same mode on page
3. T1–T4 select the four sequencer pages. In PATTERN, tap any of the sixteen
step cells to select it and its track; the 1–8 keys mirror 1–8, and Shift
relabels them 9–16. The keyboard writes the note, and pressing the selected
step again clears it. In ENDLESS, REC starts a four-bar capture. The ARP and TOMBO
pages follow held keyboard notes. Arp and tombola run free from the BPM
clock as soon as keys are held, with or without the tape transport; pattern
and endless need transport. The sequencer remains active after leaving SEQ.
The `ARP ON/OFF` chip in the screen header is a global control: tap it on any
screen to switch the arpeggiator on or off without navigating. Tapping the
SEQ or ARP mode key again toggles the sequencer.

FM topology changes animate: the four operator hexagons glide between SERIAL,
PARALLEL, TWIN and STACK positions, and the connection lines cross-fade.
T3 FX starts on DELAY; tap the FX badge to cycle DELAY, CHORUS, DRIVE and
BITCRUSH. Each effect has its own four-value bank and an animated
visualization: delay taps, three chorus traces, a drive transfer curve, or a
stepped bit-crushed waveform. PULSE shows a scrolling width/sub waveform;
STRING shows an animated pluck; WAVE morphs its oscilloscope; CLUSTER
overlays detuned saws; NOISE draws a live noise trace. VOLT draws three
detuned saw/pulse traces and a 24 dB filter response with a cutoff marker.
Each engine keeps its own T1 parameter values. The delay page has a moving
scan line and pulsing taps; the LFO page scrolls and shows a phase marker;
the master page draws the compressor curve with a live input/output dot.

PATTERN and ENDLESS notes are deleted by tapping the selected step/note a
second time (or pressing its number key again). Shift + 1 on ENDLESS clears
the entire loop. ARP and TOMBO have no stored notes; they follow held keys.

USB MIDI devices are attached automatically on resume. Tap the `MIDI` label
in the top-right header to open the MIDI sheet and scan for a standard
BLE-MIDI device. Incoming note on/off, velocity, sustain and all-notes-off
are applied to the current instrument and mirrored in the on-screen keyboard.
USB permission is requested on first use; BLE scan/connect permissions are
requested when scanning starts. BLE scans time out after 15 seconds. In TAPE the 1–8 keys are tape tricks: 1 REV, 2 STOP, 3 SPD, 4 LOOP,
5 REW, 6 UNDO, 7 BITS, 8 BREAK. The TAPE footer shows the active BITS
percentage and BREAK state. LIFT copies the marked region; Shift + LIFT drops; SPLIT adds
a marker. In SYNTH, Shift + snapshot key saves the current four pages; tap
loads it. In MIXER, Shift + encoder adjusts pan.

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
