# VST3 host testing

The VST3/standalone build is tested at three seams:

1. **JUCE processor check** (`plugin/tests/plugin_check.cpp`) — note-on audio,
   note-off release, editor keyboard bridge, state restore, screen render.
2. **pluginval strictness 5** — 44.1/48/96 kHz and the default block-size
   matrix.
3. **Real host smoke tests** — Android is not involved; hosts tested so far
   include pluginval's host and YAWN.

## YAWN

YAWN hosts VST3 editors in a separate process (`yawn_vst3_host`) and forwards
parameter edits back to the audio instance. That broke the plugin editor's
on-screen keyboard in 0.1.0: the keyboard updated only the editor process.

Version 0.1.1 added an internal `UI Keyboard` parameter bridge; 0.1.2 adds a global mouse-up/focus-loss release, an `ALL NOTES OFF` panic button and a 30-second UI-note watchdog. The encoder
0 = idle, 1..128 = MIDI note + 1. The editor's `MidiKeyboardState` listener
writes the bridge; the processor consumes it on the audio thread, alongside
host MIDI.

Verified with the installed bundle using YAWN's host path:

- host MIDI note-on RMS: 0.6307
- editor-keyboard bridge RMS: 0.5391
- 128-frame blocks, 48 kHz, default patch

Reload the instrument after replacing the VST3 bundle; a host that has already
loaded the old shared object keeps it mapped until the plugin is removed and
re-added (or the host is restarted).
