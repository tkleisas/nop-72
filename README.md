# NOP-72

**A digital tape instrument in the OP-1 tradition — one C++ engine, two frontends.**

NOP-72 is a six-voice, monotimbral synthesizer and drum machine feeding a
four-track digital tape recorder, with four color-coded encoders and the
T1–T4 module grammar. The Android app uses Kotlin/Compose and Oboe. The
desktop build is a JUCE VST3 and standalone. All musical logic lives in a
portable C++20 core.

> Status: **slice 3 — DRUM mode and user samples, running on Android 15.**
> Six-voice four-operator FM and an eight-pad drum instrument; ADSR, delay FX
> and LFO; WAV samples on any pad; a four-track six-minute tape with
> record/playback, loop, varispeed, reverse, tape stop, lift, drop, split and
> undo; real waveform display; four-channel mixer with pan and mute;
> persistent user snapshots; project save/load as JSON + raw PCM and sample
> sidecars. SYNTH, DRUM, TAPE and MIXER screens, vector symbol keys, and a
> green VST3/standalone build. The full VST3 tape and the sequencers are
> next.

![NOP-72 slice 2 on the phone](docs/screenshot-slice2.png)

![NOP-72 DRUM mode](docs/screenshot-drum.png)

![NOP-72 drum kit with an imported sample](docs/screenshot-sampler.png)

*TAPE page after recording 2.2 seconds on track 1; the same project
reloads from disk. Barlow display face and vector symbol keys.*

## The instrument

- **Two instruments, one at a time.** SYNTH is six-voice four-operator FM;
  DRUM is an eight-pad synth (KICK, SNARE, HAT, TOM, CLAP, METAL, RIM, COW)
  with TUNE/DECAY/TONE/NOISE and a dynamic envelope. Each preset is four
  modules: `T1 ENGINE`, `T2 ENVELOPE`, `T3 FX`, `T4 LFO`.
- **Four encoders** — ice blue, mint, bone, amber — edit the four parameters
  of the selected module. `T1–T4` select the module (and the tape track /
  mixer page in those modes).
- **Four-track tape**: mono 16-bit, six minutes. Arm a track, record the live
  instrument, play back all four, undo the last take. Loop markers, varispeed
  (1/4×–2×), reverse playback and tape stop are in. Lift/split/drop are next.
- **Mixer**: four track levels, pans (Shift + encoder), mute (tap T1–T4 in
  MIXER), master level and a soft limiter. EQ, drive and compressor follow.
- **Eight preset snapshots** per engine. In tape mode the same keys become
  tape tricks.
- **Drum mode** maps the keyboard to eight pads and records into the same
  tape. Tap a pad (or press 1–8) to select it; Shift + pad opens the Android
  document picker and loads a WAV. Samples up to 10 seconds, 8/16/24/32-bit
  PCM or 32-bit float, mono or stereo, are downmixed and stored beside the
  project. TUNE pitches the sample and the pad plays to the end.
- **Sequencers** generate notes into the instrument; the tape is the
  arrangement. Pattern, endless, arpeggio and tombola are planned.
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
`Nop72PluginCheck` exercises MIDI, audio, screen rendering and state.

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

## Design documents

- [Architecture](docs/architecture.md)
- [Tape specification](docs/tape-spec.md)
- [UI specification](docs/ui-spec.md)
- [Test plan](docs/test-plan.md)
- [Visual mockups](docs/mockups/index.html)
- [Reference images and attribution](docs/references.md)

## License

TBD. Reusing code from Michanisma (GPL-3.0-only) or shipping JUCE under its
GPL option means NOP-72 should be GPL-3.0-only. A commercial JUCE license
would allow a different license, but the Michanisma-derived parts would still
carry GPL obligations. Decide before the first public release.
