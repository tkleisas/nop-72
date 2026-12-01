# Device testing

## Slice 0 target

| | |
|---|---|
| Device | Realme RMX3760 |
| OS | Android 15 |
| Display | 720 × 1600, 320 dpi, used in landscape |
| Audio API | Oboe low-latency |
| Build | `:app:assembleDebug`, arm64-v8a |

## Commands

```bash
export JAVA_HOME=/home/tkleisas/Apps/android-studio/jbr
./gradlew :app:assembleDebug :app:testDebugUnitTest
ADB=/home/tkleisas/Android/Sdk/platform-tools/adb
$ADB install -r app/build/outputs/apk/debug/app-debug.apk
$ADB shell am start -n com.tkleisas.nop72/.MainActivity
$ADB exec-out screencap -p > build/phone.png
$ADB logcat -d -s NOP72:* | tail
```

Encoder and key smoke tests:

```bash
# Drag the pitch knob (screen coordinates are landscape pixels).
$ADB shell input swipe 600 446 600 350 600

# Hold a white key for three seconds and watch the RMS log.
$ADB shell input motionevent DOWN 800 650
sleep 3
$ADB shell input motionevent UP 800 650
```

## Slice 12 results (2026-12-01)

- Tapping the top-right `MIDI` label opened the MIDI sheet. `SCAN BLE`
  requested Bluetooth scan/connect permissions, granted them, started a
  filtered scan and timed out cleanly with no BLE-MIDI device present.
- No BLE MIDI controller was available for an end-to-end note test. Hardware
  follow-up: connect a BLE-MIDI keyboard, verify service discovery, CCCD
  notifications and note/sustain input.

## Release 0.1.0 results (2026-12-01)

- The `ARP OFF` chip in the screen header toggles to `ARP ON` on SYNTH and
  stays on while navigating to TAPE. Holding C3 on TAPE with ARP enabled
  produced RMS 0.0666, 0.0635 and 0.0460 with no xruns, confirming the arp
  runs outside the ARP screen.
- The chip is tappable from every screen and the ARP state persists in the
  project. Final phone project: engine VOLT, insert FX DELAY, arp off,
  no mutes/solos, tape speed 1.00×, loop off, BITS/BREAK off.

## Slice 16 results (2026-12-01)

- T1 now cycles through VOLT after NOISE. The VOLT page draws three detuned
  saw/pulse traces and a 24 dB filter response; its SHAPE/DETUNE/CUTOFF/RES
  values match the core mapping.
- Holding C3 on VOLT produced RMS 0.0412 and 0.0506 with 0 xruns. Filter
  stability at low/high cutoff and maximum resonance is covered headlessly.
- T3 now cycles DELAY → CHORUS → DRIVE → BITCRUSH. The BITCRUSH page showed
  7 BIT, 3.6 KHZ, 2333 HZ and 50% MIX with a stepped waveform animation; one
  more tap returned to DELAY.
- Final phone project: engine VOLT (6), insert FX DELAY, no mutes/solos,
  tape speed 1.00×, loop off, BITS/BREAK off.

## Slice 15 results (2026-12-01)

- A leftover `SOLO T3` (empty track) plus `MUTE T2` was the cause of silent
  tape playback. TAPE now shows `SOLO T3` on the cassette and Play shows
  `NO AUDIBLE TRACK — CHECK MUTE/SOLO IN MIXER`.
- Cleared the solo/mute from MIXER, saved, and verified tape playback at
  RMS 0.085 followed by 0.1039 on a second check.
- Tapping the `3 SPEED` chip changed 1.00× → 2.00× with a toast; tapping
  `4 LOOP` turned Loop ON and highlighted the chip. Both reels now rotate in
  the same direction.
- T3 opened `FX / DELAY`; tapping the FX badge cycled CHORUS and DRIVE. The
  selected effect showed its own knobs and animation, and the selection was
  reset to DELAY before saving.
- Added the tappable TAPE trick chips, SOLO/MUTE caption, silent-playback
  warning, larger type and same-direction reels. Final phone project: no
  mutes/solos, speed 1.00×, loop off, BITS/BREAK off, FX delay.

## Slice 14 results (2026-12-01)

- TAPE now shows a cassette with two reels. The reel spokes rotate as the
  playhead advances; two screenshots one second apart show the rotation and
  the playhead moving from 0:01 to 0:02.
- The continuous playhead is mint while playing, amber when stopped and red
  while recording; it is drawn above the waveforms, loop/split markers and
  lane borders, so it stays visible at any position.
- The four track lanes remain below the cassette with their waveforms.

## Slice 13 results (2026-12-01)

- The T1 badge cycled through WAVE, CLUSTER and NOISE. Their scopes render
  the morphing wave, stacked saws and noise trace respectively; screenshots
  taken at different times confirm the animations.
- Noise played at RMS 0.0134 with 0 xruns; wave/cluster/noise audibility and
  distinctness are covered headlessly.
- The delay page shows a moving scan line and pulsing taps. The master page
  shows the compressor knee and a live input/output dot alongside the meters
  and gain-reduction bar.

## Plugin validation (2026-12-01)

- pluginval 1.0.4, strictness 5, all default sample rates (44.1/48/96 kHz)
  and block sizes (64–1024): SUCCESS. The VST3 validator sub-test is skipped
  because pluginval's Steinberg validator path is not configured.
- Run locally with `PLUGINVAL=/path/to/pluginval ./tools/pluginval.sh`.

## Slice 11 results (2026-12-01)

- TAPE keys 7 and 8 toggled BITS 75% and BREAK ON; the footer legend and
  status read `BITS 75% / BREAK ON`.
- Both states survived a cold relaunch.
- Headless tests compare clean/crushed/broken playback and round-trip the two
  settings through the project.

## Slice 10 results (2026-12-01)

- Started a take, played C3 for 1.5 s, recorded for about four seconds and
  force-stopped without pausing. `record.journal` was 2.1 MB and survived.
- Relaunched: the take was replayed (used length 0:44 at the recorded
  position) and the waveform showed the new section. The app showed the
  recovery toast.
- Pressing HOME saved the enlarged PCM and removed `record.journal`.
- Headless tests cover mirroring/replay, missing files, reset, a simulated
  engine crash and truncation of a torn trailing entry.

## Slice 9 results (2026-12-01)

- USB MIDI input was added but no USB MIDI controller was attached for a
  hardware test. A cold launch with the MIDI service present is clean and the
  audio stream still starts at 48 kHz.
- The platform-free parser is covered by JVM tests: running status, velocity
  zero, split packets, real-time filtering, sustain and all-notes-off.
- Hardware follow-up: connect a class-compliant controller, grant USB
  permission, verify note/velocity, sustain pedal and hot-plug removal.

## Slice 8 results (2026-12-01)

- Tapping `PROJECT / TAP` opened the archive sheet. Export produced
  `NOP72-20261201-0914.zip` in Downloads (215 KB).
- Switched the synth engine to STRING and saved, then imported the earlier
  archive. The app replaced the project, showed `PROJECT IMPORTED`, restarted
  audio and restored the archived PULSE width 53% state.
- The JVM tests cover zip round-trip, missing `project.json`, nested paths and
  path traversal. The VST3 check exports and inspects an archive containing
  `project.json` and `tape1.pcm`.

## Slice 7 results (2026-11-30)

- The T1 engine badge (or Shift + T1) cycles FM → PULSE → STRING. PULSE
  shows width/sub graphics and params; STRING shows the pluck response.
- Pulse played at RMS 0.117 with 0 xruns. String rang at 0.048 and decayed to
  0.008.
- Engines keep independent T1 values: Pulse width 53%, String damp 40% and
  FM topology STACK were restored independently. The active engine and all
  three banks survived a cold relaunch.

## Slice 6 results (2026-11-30)

- MIXER pages switch with T1–T4. LEVELS shows faders and peak meters, PAN
  shows four pan lanes, EQ shows low/high tilt sliders, MASTER shows drive,
  compressor threshold/ratio, gain reduction and four track meters.
- Muted Track 2 and soloed Track 3 from the preset row; the faders dim,
  footer reads MUTE/SOLO and the active keys turn red/amber. Both survived a
  cold relaunch.
- Master drive moved to 11%; lowering the compressor threshold changed the
  readout to -3.0 dB. The engine tests assert gain reduction and finite output.
- ENDLESS deletion: tapping a note selected it (EDIT 4), tapping again removed
  it and NOTES dropped from 4 to 3.

## Slice 5 results (2026-11-30)

- VST3/standalone editor renders the shared screen plus the tape strip
  (PLAY/REC/LOOP/REV, SPEED, TRACK) under Xvfb.
- The headless plugin check verifies host play starts the tape, host time
  locates it, a 10 s host seek relocates it, host stop stops it, and live FM
  records into track 1.
- Plugin state restores the FM amount, tape transport and the recorded PCM
  from the UUID sidecar. The sidecar contains `project.json` and `tape1.pcm`.
- The same check still renders the screen and processes MIDI at 48 kHz.

## Slice 4 results (2026-11-30)

- PATTERN: wrote C4 into step 2 with the keyboard, played the tape and watched
  the current-step highlight move across the grid. Notes and selected step
  survived a cold relaunch.
- PATTERN step bank: tapping the sixteenth grid cell selected step 16 and the
  footer read `16 / 16`; Shift relabelled the eight keys `9`–`16` and key 8
  selected step 16. A C4 was entered into step 16.
- ARP: held C4 with the transport running; the ARP page showed HELD 1 and the
  audio log held RMS 0.12–0.16 with 0 xruns.
- ARP regression fix: with the transport stopped, holding C4 still
  arpeggiates (RMS 0.13–0.17, step counter advancing). The arp/tombola clock
  is now independent of tape transport.
- ENDLESS: REC started the transport and tape, four keyboard notes landed on
  the 16th grid (BAR 2/4, NOTES 4/64); playback looped them at STEP 8.
- The FM topology view was screen-recorded while changing PARALLEL back to
  SERIAL; the contact sheet shows the operator hexagons and connection lines
  interpolating through intermediate positions.

![ENDLESS capture](screenshot-endless.png)

![TOMBO page](screenshot-tombo.png)

![FM topology morph frames](screenshot-topology-morph.png)

## Slice 3.5 results (2026-11-30)

- Imported a 0.1 s WAV into pad 1 through the Android document picker
  (DRUM/KIT → select pad → Shift + pad). The pad shows `SMP`, the footer
  reports `1 / 8`, and the toast confirms the filename.
- Triggering C3 played the sample (RMS ≈ 0.012); the next trigger was silent
  after the one-shot ended.
- `pad1.wav` appears beside `project.json`; the sample and its name survived
  a cold relaunch.

## Slice 3 results (2026-11-30)

- DRUM mode selected from the mode key; the screen shows the eight-pad kit
  with TUNE/DECAY/TONE/NOISE.
- C3 triggered the KICK pad; RMS ≈ 0.035 on the audio log. The pad grid and
  the panel key reflect the trigger.
- Drum parameters are stored in the project JSON; the drum synth records into
  the same tape.

## Slice 2.5 results (2026-11-30)

- The TAPE page now renders the recorded PCM as a real waveform.
- Muting Track 3 from the T3 key dims the MIXER fader, shows MUTE in the
  footer and silences that track.
- Snapshot 1 was saved with Shift + 1 at 38% FM amount, reloaded with a tap,
  and survived a cold relaunch.
- Lift/drop/split and reverse recording are covered by the headless tests.

## Slice 2 results (2026-11-30)

- TAPE footer shows speed, loop state, armed track and used length.
- Speed trick cycled to 2.00× and the footer updated.
- Reverse was enabled from tape trick 1; the TAPE status reads `REV` when
  playing backward.
- LOOP toggled from the transport key and from trick 4; loop markers are
  visible on the lanes.
- Mixer pan: Shift + encoder changed Track 1 to `R13`; the engine pan is
  persisted with the project.
- Loop wrap, varispeed interpolation and tape-stop ramp are covered by the
  headless tape tests.

## Slice 1 results (2026-11-30)

- Four-operator FM page with 35% index, ratio 1.41, serial topology; ENV, FX
  and LFO pages switch from the T1–T4 keys.
- Recorded a held FM note to tape track 1 for ~2.2 s, stopped, rewound and
  played it back; RMS ≈ 0.15 while recording and ≈ 0.15 on playback.
- TAPE page shows the recorded block, armed track, playhead and status; MIXER
  page follows the four track levels.
- HOME (pause) wrote `project.json` + `tape1.pcm` (216,960 bytes); a cold
  relaunch restored the block and the same project.
- Project files live under the app's `files/project/` directory.

## Results (2026-11-30)

- Oboe stream opened at 48 kHz, stereo float.
- Buffer: 960 frames (20 ms) on this device; xruns 0 after the first callback.
- Held key: RMS ≈ 0.099, voices 1/6 on the screen.
- PLAY starts a six-note demo arpeggio; RMS stays above 0.03 while running and returns to 0 after STOP/PLAY-off.
- Pitch encoder drag: +3.8 st, screen and knob value in agreement.
- Boot screen → synth screen after 1.6 s.
- Keyboard press highlights the key and releases cleanly. White and black
  keys were tested independently; black keys are centred on the white-key
  boundaries.
- The display now uses Barlow Light/Regular/Medium at 2x supersampling, 2–3 px
  strokes, and a scope whose trace starts at the inner left edge without a
  vertical seam.
- Transport and mode keys are vector symbols, not labels; touch targets are a
  3x4 transport block and a 2x3 mode block.
- The phone layout now puts the screen on the left and the control surface on
  the right, with a full-width ~200 px keyboard along the bottom. The four
  encoders are larger and sit above the snapshots.
- No JNI on the audio callback; the Kotlin frame loop only blits the bitmap.

## Known gaps

- 960-frame buffer is stable but not yet low-latency. Tune Oboe burst/buffer
  size per device; measure round-trip latency rather than trusting the log.
- Audio focus and route changes are not handled yet.
- Haptics are wired in code but not measured on the device.
- DRUM, SEQ and ARP are still visual placeholders; lift/split/drop, mute/solo,
  snapshot persistence and the full VST3 tape are next.
- The screen is a 640×320 bitmap scaled to the panel; the next slice can render
  at device resolution if the text feels soft on other panels.
