# NOP-72

**A digital tape instrument in the OP-1 tradition — one C++ engine, two frontends.**

NOP-72 is a six-voice, monotimbral synthesizer and drum machine feeding a
four-track digital tape recorder, with four color-coded encoders and the
T1–T4 module grammar. The Android app uses Kotlin/Compose and Oboe. The
desktop build is a JUCE VST3 and standalone. All musical logic lives in a
portable C++20 core.

[Google Play](https://play.google.com/store/apps/details?id=com.tkleisas.nop72) ·
[Website](https://tkleisas.github.io/nop-72/) ·
[Privacy](https://tkleisas.github.io/nop-72/privacy/) ·
[Source](https://github.com/tkleisas/nop-72) · GPL-3.0-only

> Status: **v0.1.2 — slice 16: VOLT virtual analog and BITCRUSH.** Seven SYNTH engines
> — six-voice four-operator FM, pulse, Karplus-Strong string, morphing wave,
> detuned cluster, noise and VOLT virtual analog — plus an eight-pad drum
> instrument with WAV samples; ADSR, four selectable insert FX and LFO;
> four sequencer personalities (pattern, endless, arpeggio, tombola); a
> four-track six-minute tape with record/playback, loop,
> varispeed, reverse, tape stop, lift, drop, split and undo; real waveform
> display; a four-page mixer with metering, mute, solo, tilt EQ, drive and a
> master compressor; persistent user snapshots; JSON + raw PCM project storage
> with portable zip export/import; USB MIDI input with sustain and parser
> tests; a lock-free recording journal that recovers unsaved takes after a
> force-stop; tape BITS and BREAK tricks; USB and BLE MIDI input. SYNTH, DRUM,
> SEQ, TAPE and MIXER screens on Android; a VST3 and standalone build with the
> same engine, host-synced tape and PCM sidecar.

![NOP-72 slice 2 on the phone](docs/screenshot-slice2.png)

![NOP-72 DRUM mode](docs/screenshot-drum.png)

![NOP-72 drum kit with an imported sample](docs/screenshot-sampler.png)

![NOP-72 pattern sequencer](docs/screenshot-seq.png)

![NOP-72 arpeggiator holding C4](docs/screenshot-arp.png)

![NOP-72 VST3 editor with tape controls](docs/screenshot-vst3.png)

![NOP-72 mixer with Track 2 muted and Track 3 soloed](docs/screenshot-mixer.png)

![NOP-72 PULSE engine](docs/screenshot-pulse.png)

![NOP-72 STRING engine](docs/screenshot-string.png)

![NOP-72 project archive sheet](docs/screenshot-project.png)

![NOP-72 tape BITS and BREAK](docs/screenshot-tape-fx.png)

![WAVE, CLUSTER and NOISE engines](docs/screenshot-engines.png)

![VOLT virtual-analog engine](docs/screenshot-volt.png)

![BITCRUSH insert](docs/screenshot-bitcrush.png)

![Selectable CHORUS insert](docs/screenshot-fx.png)

![Master compressor curve](docs/screenshot-master.png)

![NOP-72 cassette display](docs/screenshot-cassette.png)

![TAPE mute/solo warning](docs/screenshot-tape-warning.png)

*TAPE page after recording 2.2 seconds on track 1; the same project
reloads from disk. Barlow display face and vector symbol keys.*

## The instrument

- **SYNTH engines, one at a time.** Tap the engine badge on `T1` (or press
  Shift + T1) to cycle **FM**, **PULSE**, **STRING**, **WAVE**, **CLUSTER**,
  **NOISE** and **VOLT**. FM is six-voice four-operator FM with an animated
  signal-flow view. PULSE is a three-oscillator pulse with sub and a tone
  filter. STRING is a six-voice Karplus-Strong pluck. WAVE morphs through
  sine, triangle, saw and square. CLUSTER layers detuned saws with fifth and
  octave. NOISE is a colored noise/crackle source. VOLT is a virtual-analog
  unison of saw and pulse oscillators plus sub and ring, through a resonant
  24 dB state-variable filter. Each engine has its own four parameter values;
  VOLT exposes SHAPE, DETUNE, CUTOFF and RES.
- **DRUM** is an eight-pad synth (KICK, SNARE, HAT, TOM, CLAP, METAL, RIM,
  COW) with TUNE/DECAY/TONE/NOISE and a dynamic envelope. Each preset is four
  modules: `T1 ENGINE`, `T2 ENVELOPE`, `T3 FX`, `T4 LFO`. Changing FM
  topology morphs the operator diagram between the four signal-flow layouts.
- **Four encoders** — ice blue, mint, bone, amber — edit the four parameters
  of the selected module. `T1–T4` select the module (and the tape track /
  mixer page in those modes).
- **Crash-safe recording**: while recording, written tape samples are
  mirrored into `record.journal` by a background writer. If the app dies
  before saving, the next launch replays the journal, extends the used length,
  shows a recovery toast and keeps the data until the next clean save removes
  the journal. Torn trailing entries are truncated safely.
- **USB and BLE MIDI input**: class-compliant USB controllers connect
  automatically; tap the top-right `MIDI` status to scan for a standard
  BLE-MIDI device. Both routes carry note on/off, velocity, sustain and
  all-notes-off, and light the on-screen keys. BLE scans stop after 15 s.
- **Portable projects**: tap the `PROJECT / TAP` header on the TAPE screen to
  export a `.zip` containing `project.json`, all tape PCM and user samples, or
  import one. Import validates and stages the archive, swaps it in atomically
  and reloads the engine; the previous project is restored on failure. The
  VST3/standalone tape panel has `EXPORT ZIP` for the same format.
- **Insert FX**: open `T3 FX` and tap the FX badge to cycle **DELAY**,
  **CHORUS**, **DRIVE** and **BITCRUSH**. Each effect keeps its own four knob
  values: TIME/FEEDBACK/TONE/MIX, RATE/DEPTH/TONE/MIX, DRIVE/TONE/ASYM/MIX,
  or BITS/RATE/TONE/MIX. The page shows delay taps, three modulated chorus
  traces, a drive transfer curve, or a stepped bit-crushed waveform.
- **Four-track tape**: mono 16-bit, six minutes, shown as a cassette with
  both reels turning in the same direction and one continuous playhead across
  all four lanes (amber stopped, mint playing, red recording). Tap the
  `1 REV` … `8 BREAK` chips directly, or use keys 1–8. TAPE shows `SOLO Tn` /
  `MUTE Tn`, and Play warns if no audible track has content. Arm a track,
  record the live instrument, play back all four, undo the last take. Loop markers, varispeed
  (1/4×–2×), reverse playback, tape stop, lift/split/drop and undo are in.
  Tape tricks 7 and 8 toggle BITS (4–16-bit crusher) and BREAK (dropout gate).
- **Mixer**: `T1`–`T4` select LEVELS, PAN, EQ and MASTER. The first preset
  keys 1–4 mute tracks; Shift + 1–4 solos them. LEVELS adjusts track level
  (Shift + encoder for pan), PAN adjusts pan, EQ is a per-track low/high tilt,
  and MASTER has master level, tanh drive, compressor threshold/ratio and a
  gain-reduction meter. Faders and meters show live peaks, and all mixer
  state is saved with the project.
- **Eight preset snapshots** per engine. In tape mode the same keys become
  tape tricks.
- **Drum mode** maps the keyboard to eight pads and records into the same
  tape. Tap a pad (or press 1–8) to select it; Shift + pad opens the Android
  document picker and loads a WAV. Samples up to 10 seconds, 8/16/24/32-bit
  PCM or 32-bit float, mono or stereo, are downmixed and stored beside the
  project. TUNE pitches the sample and the pad plays to the end.
- **Sequencers** generate notes into the instrument; the tape is the
  arrangement. `SEQ` opens the four pages:
  - **PATTERN** — four tracks of sixteen steps. Tap any step cell to select
    it (tapping a row also selects that track), or use keys 1–8; Shift
    relabels them 9–16. The keyboard writes the note; tapping the selected
    step again clears it. VELOCITY/GATE/SWING/BPM.
  - **ENDLESS** — press REC and play for a four-bar loop; notes quantize to
    the sixteenth grid and replay while the tape runs. VELOCITY/GATE/BARS/BPM.
    Tap a note and tap it again to delete it; Shift + 1 clears the whole loop.
  - **ARP** — hold keys; RATE/MODE/OCTAVES/GATE. Up, down, up-down or random
    across one to four octaves. The `ARP ON/OFF` chip in the screen header
    enables or disables the arpeggiator from any screen; once on, held keys
    arpeggiate while you play SYNTH, DRUM, TAPE, MIXER or SEQ.
  - **TOMBO** — hold keys; RATE/DENSITY/OCTAVES/GATE throws random chord
    notes.
  Tempo is 40–240 BPM. ARP and TOMBO run as soon as keys are held, without
  starting the tape; PATTERN and ENDLESS follow the transport. The sequencer
  keeps running when you change screens; the global `ARP` chip is the
  quickest way to switch the arpeggiator on or off from another screen.
- **Screen**: 640×320 (2× the OP-1 display), drawn by C++ at 2× and resolved
  for anti-aliased vector strokes. Barlow Light/Regular/Medium is embedded as
  a TTF; the same bitmap is shared by Android and VST3.

## Repository shape

```
core/            pure C++20, no JUCE and no Android
  include/nop/   engine, tape, synth, dsp, ui
  src/
app/             Android: Compose shell, JNI, Oboe
plugin/          JUCE VST3 + standalone (a wrapper, no musical logic)
tests/           doctest + CTest
tools/           headless render / audit / bench tools
docs/            architecture, tape and UI specs, mockups
```

Both frontends own only three things: an audio device, an input surface, and
a way to show a bitmap.

## Build

### Desktop core and tests

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The VST3 build is opt-in and fetches JUCE if it is not present:

```bash
cmake -S . -B build-vst3 -DNOP_BUILD_VST3=ON
cmake --build build-vst3 -j
ctest --test-dir build-vst3 --output-on-failure
```

The VST3 and standalone artefacts land under
`build-vst3/plugin/NOP72_artefacts/RelWithDebInfo/`. The headless
`Nop72PluginCheck` exercises MIDI, audio, screen rendering, host transport
sync, tape recording, sidecar state and portable archive export.

The VST3 passes pluginval at strictness 5 across 44.1/48/96 kHz and the
default block-size matrix. With pluginval on `PATH` (or set
`PLUGINVAL=/path/to/pluginval`):

```bash
./tools/pluginval.sh
```

### VST3 tape

The plugin is the FM instrument plus the full four-track, six-minute tape.
The editor's on-screen keyboard is bridged through a non-automatable
`UI Keyboard` parameter, so it also reaches the audio processor in hosts that
run VST3 editors out of process (including YAWN). Host MIDI remains the
primary performance route.
PLAY/REC/LOOP/REV, SPEED and TRACK sit in the tape strip. When the host is
running, the tape follows host play/stop and relocates on host seeks (at 1×);
when the host is stopped, PLAY free-runs the tape. Recording writes the live
FM signal to the armed track, and loop playback uses 0 → the recorded end.

Host state carries the parameters and a tape UUID, not 138 MB of PCM. The
project JSON, `tapeN.pcm` and any user samples live in the OS user-data
folder under `NOP-72/Tape/<uuid>/`. Copying a host project to another machine
without that folder starts with an empty tape; the editor shows the current
tape position.

### Android

```bash
export JAVA_HOME=/home/tkleisas/Apps/android-studio/jbr
./gradlew :app:assembleDebug :app:testDebugUnitTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell am start -n com.tkleisas.nop72/.MainActivity
```

`local.properties` points at the local SDK. The app currently targets
`arm64-v8a`, Android 10+ (`minSdk 29`), NDK `27.2.12479018`, CMake `3.22.1`.

## Testing

TDD is the working method: each slice starts with a failing behavior test at
the core seam. The core is tested headlessly with doctest and CTest; audio
tests assert audible properties (tuning, envelope, RMS, spectra) with
tolerances; screen tests hash deterministic frames; a counting allocator
asserts that `Engine::render()` never allocates. See
[docs/test-plan.md](docs/test-plan.md).

## Release and store kit

Version **0.1.2** is the current patch release. `v0.1.0` was the first public
release; `v0.1.1` fixed the VST3 editor keyboard in out-of-process hosts, and
`v0.1.2` adds an `ALL NOTES OFF` panic button plus a UI-note watchdog. The
Android `versionName`, CMake project version and JUCE plugin version all match. The Play Store kit in [`playstore/`](playstore/) contains the icon,
feature graphic, eight screenshots, 90-second promo video, listing copy,
privacy site source, data-safety notes and signed release instructions.

## Design documents

- [Architecture](docs/architecture.md)
- [Tape specification](docs/tape-spec.md)
- [UI specification](docs/ui-spec.md)
- [Test plan](docs/test-plan.md)
- [Versioning and releases](docs/versioning.md)
- [VST3 host testing](docs/vst3-testing.md)
- [Visual mockups](docs/mockups/index.html)
- [Reference images and attribution](docs/references.md)

## License

NOP-72 is free software: you can redistribute it and/or modify it under the
terms of the **GNU General Public License, version 3 only** (GPL-3.0-only),
as published by the Free Software Foundation. See [LICENSE](LICENSE) for the
full text.

The Android app links Oboe under Apache-2.0. The optional VST3/standalone
build links JUCE, which is used here under its GPL option. Other bundled
components and their notices are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
