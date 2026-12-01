# Test plan

TDD is the working method. A slice begins with a failing behavior test at the
core seam; implementation follows; refactor only with green tests. UI tests
drive the core UI model and golden frames, not Compose internals.

## Harness

- **doctest** single header in `third_party/doctest`, discovered by CTest.
- `tests/` mirrors `core/`; one executable (`nop_tests`) for fast unit tests.
- `tools/` holds render, audit and benchmark binaries, not unit tests.
- ASan/UBSan on the core test build in CI.
- A counting global allocator guards the realtime render path.
- Deterministic RNG and fixed sample rates in every audio fixture.

## Pyramid

| Layer | Assertions |
|---|---|
| DSP | frequency/tuning, envelope timing, aliasing bounds, NaN/denormal, voice stealing, parameter ranges |
| Tape | sample-exact record/overwrite/undo, loop continuity, speed capacity, reverse, edit ops, click bounds |
| FX / mixer | delay/chorus/drive/bitcrush audibility and distinctness, per-FX banks, impulse and tail, wet/dry, limiter ceiling, max-feedback stability, gain law |
| Sequencer | step timing, swing, length, arp/tombola bounds, determinism |
| State | JSON round-trip, version migration, malformed input, missing tape files, portable zip round-trip, traversal/oversize rejection, rollback, recording journal replay/torn-tail handling |
| UI core | screen golden-frame hash, page state, encoder acceleration, hit map, layout invariants, cassette/playhead, solo-warning and global-ARP-chip state |
| Kotlin | gesture math, persistence, MIDI selection, permissions, project archive validation; Compose UI tests |
| Plugin | host state, automation, MIDI, transport, 44.1/48/96, pluginval |
| Performance | offline real-time factor, zero allocations in render |

## Audio assertions

Never compare full WAVs bit-exactly across compilers. Assert audible
properties with tolerances:

- RMS and peak in a window;
- zero-crossing or autocorrelation frequency (±1 cent for tuned voices);
- spectral centroid and selected FFT bins (sidebands for FM);
- envelope attack/decay times (±1 ms);
- maximum sample-to-sample delta at loop/stop seams;
- finite output and no denormals for parameter extremes.

Golden fixtures store hashes/fingerprints in the repo, not large audio files.
`nop_render` can dump a reference WAV for manual review.

## Screen assertions

The screen renderer is deterministic: integer framebuffer, embedded Barlow
TTF rasterized by `stb_truetype` at 2×, box-filtered down, fixed time. Tests
draw a page at a fixed logical size and hash the resolved pixels (FNV-1a).
A second test asserts two consecutive draws are identical. `nop_render`
writes PPM/PNG frames for visual review and can be diffed against the
reference screens.

Do not hash native panel screenshots in core CI; the panel is native. Test
the shared geometry and hit map in core, and use Compose screenshot tests only
when the layout stabilizes.

## Realtime discipline

A test installs a counting allocator, calls `Engine::render()` for several
blocks after `prepare()`, and asserts zero allocations. This is a first-class
test from day one. Also assert:

- no file I/O or JNI in render;
- output is finite for every parameter at min/max;
- the engine survives sample-rate changes and repeated prepare/release;
- tape capacity math and memory are enforced.

## Slice 0 tests

- `engine: silence before note-on`
- `engine: A4 note renders 440 Hz ±1 cent`
- `engine: note-off releases to silence`
- `engine: gain scales output and clamps safely`
- `engine: render performs no allocations`
- `canvas: clear, rect, line and text are deterministic`
- `screen: boot frame is non-empty and stable`
- `screen: synth frame is non-empty and stable`
- Android: app builds, native library loads, audio stream starts; draw and
  note-on smoke test on the device.
- Plugin: processor prepares, processes silence, and round-trips state.

## Slice 1 tests (implemented)

- FM carrier at 440 Hz with zero index; FM index changes the spectrum.
- ADSR reaches sustain, long attack is observable, release reaches silence.
- Six voices, voice stealing, all-notes-off.
- Tape: record ramp/read, undo region, save/load PCM, capacity and clear.
- Tape: varispeed playhead, forward/reverse loop wrap, tape-stop ramp,
  fractional playback interpolation, reverse recording, lift/drop/undo,
  split markers and sample lookup.
- Drum: kick/snare are audible and distinct, one-shot envelopes finish,
  pad mask, instrument switching, drum parameter ranges; drum page frame.
- Sampler: 16-bit mono, stereo downmix, 24-bit sign extension, 32-bit float,
  malformed files, save/load round-trip, sample pad playback/end, sample
  persistence through the project with its display name.
- Synth engines: pulse audibility/finiteness/pitch, string ring/decay, wave/
  cluster/noise/volt audibility and distinctness, VOLT filter stability at
  cutoff/resonance extremes, mappings, independent engine banks, project
  round-trip, animated engine and insert-FX frames.
- Sequencers: tempo/page mapping, pattern edit/clear, sixteenth clock, gate
  release, swing, endless record/playback, arp up/down/up-down across
  octaves, deterministic tombola, held-note handling, free-running arp
  without transport, engine playback and tape recording, project round-trip,
  deterministic screen frames.
- FM screen: topology frames differ over time and settle, then render
  deterministically.
- Mute/solo: solo is exclusive, solo overrides mute, silent tracks decay the meters.
- Mixer: tilt EQ, master drive, compressor reduction/finiteness, track and
  master meters, project round-trip of solo/EQ/drive/threshold/ratio.
- Sequencer deletion: endless selection/clear; pattern tap-again clears.
- Snapshots: text codec round-trip, malformed input, clamping; user snapshot
  survives an app restart.
- Engine: record live FM to tape and play it back; tape undo.
- Mixer: live/master level control, track pan; project JSON + PCM round-trip
  including speed, loop points and direction.
- Render allocation guard with the FM voice and delay path.
- UI: FM/ENV/FX/LFO, TAPE and MIXER pages on the phone; T1–T4 page/track
  switching; snapshots.
- Plugin: FM parameters, MIDI, audio and state restore.
- MIDI: USB/BLE connect paths are manual hardware testing; the platform-free
  MIDI and BLE packet parsers are covered by JVM tests. BLE runs a filtered
  15-second scan for the standard service.

## CI

- Linux: configure, build, `ctest`, ASan/UBSan job.
- Android: `assembleDebug`, JVM unit tests.
- Plugin: JUCE build + headless plugin check (nightly if slow): audio, MIDI,
  screen, FM state, host play/stop/seek, tape recording, sidecar save/restore.
- `tools/pluginval.sh` runs pluginval strictness 5 on the VST3; the current
  build passes 44.1/48/96 kHz and the default block-size matrix.
- Cache Gradle, CMake and JUCE. Keep the fast job under ~15 minutes.
- Instrumented Android smoke test nightly on an emulator; physical-device
  checks are manual and logged in `docs/device-testing.md`.
