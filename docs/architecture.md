# Architecture

## Shape

```
core/                    pure C++20. The product.
  engine                 instrument + tape + mixer + master
  synth/                 FM, Pulse, String, ...
  dsp/                   filters, envelopes, LFO, FX, limiter
  tape/                  four-track recorder, undo, loop, speed
  ui/canvas              RGBA immediate-mode drawing
  ui/screen              320x160 logical pages, 640x320 framebuffer
  ui/panel               normalized panel geometry + control IDs
  project                JSON state + PCM tape files
app/                     Android: Compose shell, JNI, Oboe
plugin/                  JUCE VST3 + standalone
tests/                   doctest + CTest
tools/                   render, audit, bench
```

Both frontends own only an audio device, an input surface, and a way to show
a bitmap. There is no musical logic in Kotlin and no musical logic in JUCE.

## The model

NOP-72 is deliberately not a step-sequencer groovebox. It is a monotimbral
instrument plus a tape recorder:

```
keyboard / MIDI / sequencer
        │
        ▼
┌─────────────────────────┐
│ instrument (6 voices)   │
│  T1 engine              │
│  T2 envelope            │
│  T3 FX                  │
│  T4 LFO                 │
└───────────┬─────────────┘
            │ record bus (mono)
            ▼
┌─────────────────────────┐      ┌──────────────────────┐
│ tape (4 mono tracks)    │─────►│ mixer                │
│ rec / play / loop /     │      │ level, pan, 3-band EQ│
│ speed / reverse / undo  │      └──────────┬───────────┘
└─────────────────────────┘                 │
                                            ▼
                                  ┌──────────────────────┐
                                  │ master FX → drive →  │
                                  │ compressor → limiter │
                                  └──────────┬───────────┘
                                             ▼
                                          stereo out
```

A preset is the four modules. Engine changes do not reset the envelope, FX or
LFO; this is the OP-1's modular sound model and it is worth preserving. The
the instrument is one of FM, PULSE, STRING, WAVE, CLUSTER, NOISE (six voices)
or DRUM (eight one-shot pads); switching retires the old voices at the next block. The three
synth engines have independent four-value T1 banks; ENV/FX/LFO are shared.
Drum parameters are a second 16-value bank with the same four-page grammar. Drum pads may play a WAV sample
instead of the synthesized voice; published sample pointers are immutable and
owned by the engine, so the audio thread never allocates or frees. WAV parsing
is dependency-free and project save writes `padN.wav` sidecars.

The four encoders are the primary edit surface. Their colors are the contract:
the screen draws each of the four parameters in the matching encoder color.
`T1–T4` choose the module; in tape mode they choose the track; in mixer mode
they choose the mixer page. `1–8` are preset snapshots unless tape mode is
active, where they are tape tricks.

## Core boundaries

The core exposes a small C ABI-free C++ API:

```cpp
nop::Engine engine;
engine.prepare(sampleRate);
engine.noteOn(note, velocity);
engine.noteOff(note);
engine.render(left, right, frames);
```

All parameter writes are atomics or lock-free commands consumed at the top of
`render()`. UI reads of playhead, meters and scope data are atomics. No locks,
no allocation, no JNI, no file I/O on the audio thread.

Structural changes (engine switch, preset load, project load) go through a
command queue and are applied at a block boundary. Tape recording writes into
a preallocated buffer; a writer thread mirrors it to disk.

## UI split

The screen is the instrument display; the panel is the physical object.

- **Screen**: C++ draws a 640×320 UI at 2× into a 1280×640 buffer, box-filters
  it down, and blits the result to an Android `Bitmap`
  (`AndroidBitmap_lockPixels`) and a JUCE `Image`. Barlow is embedded as a
  TTF and rasterized with `stb_truetype`; the supersampling keeps the 2–3 px
  line work and type clean. Slice 1–2 pages are FM, ENV, FX, LFO, TAPE and
  MIXER. The screen is not a touch surface; editing happens through the
  encoders and keys.
- **Panel**: native Compose on Android and JUCE on desktop. Core exposes
  normalized geometry (`PanelLayout`) and stable control IDs; the frontends
  draw the body, knobs, keys, shadows, and haptics. This keeps touch,
  accessibility, and native gradients where they belong.

The alternative — a single full-device framebuffer — was rejected for v1:
it makes touch, haptics, text scaling, and accessibility much harder, and the
panel is the part that benefits most from native rendering. A display-list
architecture remains an option if the screen renderer outgrows the bitmap.

## Frontends

### Android

- Compose shell in landscape, edge-to-edge, keep-screen-on.
- Oboe output in C++; Kotlin never enters the audio callback.
- 48 kHz, stereo float, low-latency/exclusive first, shared fallback.
- Haptics on encoder detents and key presses.
- Multi-touch keyboard: one pointer map, note-on/off, octave shift.
- JNI surface is deliberately small: create/destroy, start/stop, draw,
  note on/off, encoder deltas, button events, state snapshots.

### VST3 / standalone

- `plugin/` owns one `Engine`; the editor draws the same screen bitmap and a
  native JUCE panel with four knobs plus a tape strip.
- Host parameters are a curated flat table with stable IDs, mapped to core
  atomics: four FM parameters plus tape play/record/loop/reverse/track/speed.
- The tape transport follows host play/stop and seeks at 1×; manual PLAY
  free-runs it when the host is stopped. LOOP derives 0 → the recorded end.
- Tape audio is a sidecar project folder
  (`<user data>/NOP-72/Tape/<tapeId>/`) referenced by plugin state. Host state
  cannot reasonably carry 138 MB of PCM. The tape UUID keeps projects
  distinct; missing folders load as an empty tape.
- A headless plugin check exercises state, automation, MIDI, host transport
  sync, tape recording, sidecar save/restore, portable archive export and
  screen rendering.
- Android project archives are flat zips read/written by `ProjectArchive`.
  Import rejects path separators, traversal names, more than 64 entries or
  more than 512 MB, requires `project.json`, and swaps through a staging
  directory with backup rollback.

### MIDI input

`MidiInput` uses Android's `MidiManager` on resume, requests USB permission
through `UsbManager`, opens the first device output port and feeds bytes into
`MidiMessageParser`. The parser handles running status, note on/off (including
velocity-zero note off), sustain pedal and all-notes-off; real-time bytes are
ignored and split packets are buffered. Parsed events are posted to the main
thread so both the JNI note path and the Compose key highlights stay on the UI
thread. `BleMidiInput` is a user-initiated GATT transport: it scans for the
standard MIDI service, enables notifications on the data characteristic and
strips BLE timestamps with `BleMidiPacketParser` before feeding the same MIDI
parser. The 13-bit timestamp header is not used for scheduling; packets are
played on arrival.

## Project state

```
project/
  project.json      schema version, sound, mixer, master, markers, UI prefs
  tape1.pcm         mono int16, 48 kHz
  tape2.pcm
  tape3.pcm
  tape4.pcm
  samples/          imported samples
```

WAV/Ogg are export formats, not the working tape format. Raw PCM avoids
rewriting headers during punch edits; the app can rebuild a WAV for export or
recovery. The JSON is versioned from the first commit.

## Reuse map

We reuse Michanisma's *architecture discipline*, not its code:

| Take | Leave |
|---|---|
| Pure core with no JUCE/Android dependencies | 128×64 mono screen |
| Oboe callback in C++, atomics at the seams | 8-track step-sequencer model |
| Headless render/audit tools and CI shape | 2×4 grid/list page grammar |
| JUCE wrapper with no musical logic | 450 host parameters |
| `Canvas` as a testable software framebuffer | its exact font and visual language |

If any code is lifted from Michanisma, NOP-72 becomes GPL-3.0-only. Prefer
reimplementation unless the license decision is explicit.

## Roadmap

1. **Slice 0 — bench (done)**: build system, tests, boot screen,
   Oboe/Compose shell, JUCE wrapper, CI.
2. **Slice 1 — play/record (done)**: four-operator FM, hard ADSR, delay FX,
   LFO, six voices, four-track record/play and undo, mixer levels/pans,
   versioned JSON + PCM project.
3. **Slice 2 — tape machine (done)**: loop, speed, reverse, tape stop,
   lift/drop/split, pan, mute, real waveform and persistent user snapshots.
4. **Slice 4 — sequencers (done)**: PATTERN, ENDLESS, ARP and TOMBO.
5. **Slice 5 — desktop (done)**: VST3/standalone host sync and PCM sidecar.
6. **Slice 6 — mixer (done)**: metering, mute/solo, tilt EQ, drive and a
   master compressor.
7. **Slice 7 — engines (done)**: PULSE and STRING join FM with independent
   parameter banks.
8. **Slice 8 — archives (done)**: portable JSON+PCM+samples zip export on
   Android and VST3/standalone, with validated Android import and rollback.
9. **Slice 9 — MIDI (done)**: USB and BLE-MIDI input with JVM-tested
   running-status and BLE timestamp parsers.
10. **Slice 10 — recovery (done)**: recording journal mirrored by a
    background thread and replayed after a crash.
11. **Slice 11 — tape FX (done)**: BITS and BREAK.
12. **Validation (done)**: pluginval strictness 5 passes at 44.1/48/96 kHz
    and the default block sizes.
13. **Slice 13 — engines and visuals (done)**: WAVE, CLUSTER and NOISE join
    the synth bank; every engine scope animates and delay/LFO/master get live
    visualizations.
14. **Slice 14 — cassette (done)**: cassette schematic, always-visible
    playhead and same-direction reels.
15. **Slice 15 — tape controls (done)**: tappable trick chips, silent-mix
    warning, larger type and the first selectable insert FX.
16. **Slice 16 — VOLT and BITCRUSH (done)**: virtual-analog engine with a
    24 dB state-variable filter, and a fourth bit-crushing insert effect.

The original roadmap is complete. Future work is optional: a user drum-kit
browser, VST3 engine selection/import, a sample recorder and broader
accessibility.

The insert path has four selectable effects: a feedback delay, a modulated
short-delay chorus, a tanh drive with asymmetric bias, and a bit crusher that
quantizes amplitude and holds samples for a lowered update rate. FX type and
its per-effect parameter banks round-trip in the project; the page redraws
the matching visualization. Tape playback optionally passes through a bit-depth
quantizer (BITS) and a
4.5 Hz hard dropout gate (BREAK) before the per-track level, tilt EQ and pan.
The effects apply to playback only; the live input and recorded PCM are
unchanged. The master path applies tanh drive, a stereo-linked peak
compressor and the master level; per-track and master peak meters decay in the
UI. Mute/solo use an effective-audibility test (any solo restricts playback,
and solo overrides mute), so the screen and audio path agree.

VOLT layers a polyBLEP saw, a variable-width pulse and a detuned saw with a
sub square and a small ring component. Its oscillators feed a soft saturator
and two cascaded TPT state-variable filters for a resonant 24 dB lowpass;
SHAPE morphs saw to pulse, DETUNE spreads the unison, and CUTOFF/RES set the
filter. PULSE uses three polyBLEP pulse oscillators plus a sub square through
a one-pole tone filter. STRING uses a 4096-sample Karplus-Strong line per voice,
seeded with brightness-filtered noise; damping, detune and decay map to the
loop filter, delay length and feedback. WAVE crossfades sine, triangle,
polyBLEP saw and square across three detuned oscillators plus a sub. CLUSTER
layers four polyBLEP saws with spread, fifth and octave gains. NOISE splits
white noise into low/high bands with color, tone and sparse crackle impulses.
The plugin remains FM + tape for now,

Recording uses `nop::Journal`: the audio thread publishes each written tape
sample to a single-producer/single-consumer ring with no locks or I/O; a
writer thread appends complete entries to `record.journal` and flushes every
few milliseconds. `saveProject` writes the PCM before deleting the journal.
`loadProject` replays any surviving entries into the tape before opening the
journal for the next take, so a force-stop loses at most a few milliseconds.

The sequencer is its own `nop::Sequencer` class. Pattern and endless data are
atomic arrays so the UI can edit while audio reads. The sixteenth clock and
active note live on the audio thread: `Engine::render` ticks it at sample
resolution, releases the previous note on gate expiry and starts the next
voice through the normal FM or drum path. Arp and tombola read held keyboard
notes captured in `drainEvents`; while they run, normal sustained voices are
suppressed. The whole sequencer state round-trips through `project.json`.
5. **Slice 4 — platform**: VST3 automation/host sync, MIDI USB/BLE, album
   export, settings, accessibility, performance polish.
