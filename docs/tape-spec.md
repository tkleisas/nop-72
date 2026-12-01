# Tape specification

The tape is the arrangement. It is a four-track digital recorder with the
behavior of a small multitrack machine, not a DAW timeline.

## Format

| Property | Value |
|---|---|
| Tracks | 4, mono |
| Sample format | signed 16-bit PCM |
| Tape rate | 48 kHz, fixed, independent of engine/host rate |
| Capacity | 17,280,000 samples per track (6:00 at 1×) |
| Memory | 4 × 17,280,000 × 2 B = **138.24 MB** |
| Speed range | 1/4× … 2×, detented; 1/4× lasts 24:00 |
| Channels | mono per track; pan in the mixer |

The tape rate is fixed at 48 kHz. The engine and FX run at the host/device
rate. Tape playback and recording resample at the tape boundary. This keeps
memory constant, keeps tape files portable between Android and a 44.1/96 kHz
DAW, and makes the speed/capacity relationship exact. Resampling is
band-limited on the record path and interpolated on playback.

At 1× the playhead advances 1.0 tape samples per output sample. At 1/4× it
advances 0.25, so 6 minutes of storage lasts 24 minutes. Recording at 1/4×
writes one tape sample per four output samples; the intentionally lower
effective rate is part of the sound.

## Transport

- Play, stop, record. Record arms one track; other tracks play back.
- Playhead in tape samples; UI reads an atomic copy.
- Loop in/out in tape samples. Playback wraps at out → in. Loop region is
  movable while playing; no clicks (short crossfade at the seam).
- Reverse: playhead moves backward. Reverse recording is allowed and writes
  backward.
- Tape speed: a smoothed ratio. Normal changes are musical varispeed (pitch
  follows speed). Tape stop ramps speed to zero over ~120 ms.
- Locate: jump to a sample position; reset filters/envelopes to avoid clicks.

## Recording

Recording is destructive on the armed track, like tape. The replaced region
is captured in an undo record before it is overwritten. Other tracks are
monitored normally.

- Punch-in begins at the playhead when REC+PLAY is engaged.
- The record bus is the live instrument (post T3 FX), mono-summed.
- Input level is the orange encoder in tape mode.
- If the tape is looping, recording wraps at the loop boundaries.
- Undo restores the exact replaced bytes. The undo stack is bounded (default
  64 MB) and discards the oldest entries.
- Recorded regions are mirrored to disk by a writer thread; a crash loses at
  most the last few seconds of the current punch.

## Edits

- **Lift** copies a region from the current track (or all four) into a
  clipboard and silences it.
- **Drop** pastes the clipboard at the playhead, replacing the destination.
- **Split** cuts the region at the playhead into two edit boundaries.
- **Join** removes a boundary.
- All destructive edits push an undo record.

Tape tricks are non-destructive playback modifiers:

| Trick | v1 | Behavior |
|---|---|---|
| Reverse | yes | Reverse playback direction |
| Tape stop | yes | Speed ramp to zero |
| Break | later | Stutter a short captured region |
| Bits | later | Bit depth / sample-rate reduction |
| Memo 1/2 | later | Snapshot FX, EQ, pan/level, speed |

## Implemented

- Four mono int16 tracks, six minutes, 138 MB, 48 kHz.
- Destructive punch recording on the armed track, with a whole-track undo
  snapshot taken before REC.
- Play/stop, rewind, armed-track selection, tape position readout.
- Loop in/out markers, loop wrap, 1/4×–2× varispeed with interpolated
  playback, reverse playback and a 120 ms tape-stop ramp.
- Tape tricks 1–6 on the phone: reverse, stop, speed cycle, loop, rewind,
  undo. IN/OUT set the loop markers at the current playhead; LOOP toggles.
- Tape tricks 7/8 apply BITS (quantize to 4–16 bits) and BREAK (a 4.5 Hz
  hard dropout gate) to tape playback; both persist in the project.
- Four track levels, pans, mute and solo with live peak meters.
- Per-track tilt EQ (low/high balance), master tanh drive and a peak
  compressor with threshold/ratio plus gain-reduction metering.
- Mixer and master settings are stored in the project JSON.
- Lift copies the marked loop region (or the used region), silences it and
  stores it in a clipboard; Shift + LIFT drops at the playhead. SPLIT adds an
  edit marker. Both edits are covered by the single undo snapshot.
- The TAPE page reads the PCM back for a real waveform and draws loop and
  split markers.
- Drum pads can play user WAV files instead of the synthesized voice. Samples
  are limited to 10 seconds at the source rate, downmixed to mono and stored
  as `padN.wav` beside `project.json`. TUNE changes playback rate; the whole
  sample plays to its end.
- Raw PCM + versioned JSON project save/load, including loop points, speed,
  direction and armed track; the Android app saves on pause and restores the
  tape on a cold launch.
- While recording, every written sample is pushed into a lock-free 64k-entry
  ring and appended by a background thread to `record.journal` (11-byte
  entries: track, absolute frame, int16 sample). A crash keeps the journal;
  the next load replays it into the tape and reports the recovery. A clean
  save writes the PCM first, then removes the journal. Torn trailing entries
  are truncated before new samples append.

Still next: no tape DSP items; BLE MIDI and pluginval remain.

## Persistence

```
project/
  project.json
  tape1.pcm
  tape2.pcm
  tape3.pcm
  tape4.pcm
```

- PCM is raw mono int16 at 48 kHz, length tracked in JSON.
- Writes are mirrored; on open, files are read into the preallocated memory
  tape. Missing files load as silence.
- JSON carries loop points, speed, pan/levels, markers, and the undo-disabled
  edit state.
- Export builds a portable zip of `project.json`, `tapeN.pcm` and user
  samples. On Android, tap the `PROJECT / TAP` header on the TAPE screen to
  export or import; import validates top-level names, stages the files and
  swaps the project directory with rollback on failure. The VST3/standalone
  `EXPORT ZIP` button writes the same sidecar contents.
- VST3 and standalone enable the same four-track, six-minute tape. Plugin
  state stores a `tapeId`; the folder `<user data>/NOP-72/Tape/<tapeId>/`
  holds `project.json`, `tapeN.pcm` and any sample sidecars. State does not
  embed the ~138 MB of PCM. Moving a project without the folder starts with
  an empty tape.
- The plugin follows host play/stop and relocates on host seeks at 1×. SPEED,
  LOOP, REV, REC and TRACK are host parameters. With the host stopped, the
  PLAY parameter free-runs the tape. Enabling LOOP derives 0 → the longest
  recorded track when no loop points exist.

## Test contract

The tape is the most testable part of the project. Tests use a short capacity
(e.g. 10 s) with the same code path and assert:

- record a known ramp, play back sample-identical;
- punch a region, only that region changes;
- undo restores every byte;
- loop wrap is continuous and click-bounded;
- 1/4× speed lasts 4× as long;
- reverse reads/writes backward;
- tape stop reaches zero and is finite;
- record at 1/4× produces the expected decimation;
- capacity and memory match the constants;
- no allocation in `render()` after `prepare()`.
