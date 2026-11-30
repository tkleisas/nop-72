# Visual references

Local study images are in `docs/references/` and are gitignored. They are for
design reference only and are not part of the build or any release.

## Sources

- **OP-1 original manual 1.2** — Teenage Engineering:
  <https://teenage.engineering/_img/54b7f9bf8681400300255cab_original.pdf>
- **OP-1 field user guide** — Teenage Engineering:
  <https://teenage.engineering/_img/6275254dfb267f0004b9e832_original.pdf>
- **OP-1 panel photo** — “Teenage Engineering OP-1 Synthesizer at SMEM
  Playroom”, 1904.CC, Wikimedia Commons, CC BY 4.0:
  <https://commons.wikimedia.org/wiki/File:Teenage_Engineering_OP-1_Synthesizer_at_SMEM_Playroom.jpg>
- **OP-1 product photo** — Shuichi KODAMA, Wikimedia Commons, CC BY 2.0:
  <https://commons.wikimedia.org/wiki/File:OP-1,_portable_synthesizer_and_sequencer_-_Jun_21,_2011.jpg>
- Screen crops (`ref-tape`, `ref-mixer`, `ref-fm`, etc.) are from the OP-1
  field guide, © Teenage Engineering; used here as study references only.
- The font comparison was generated locally from OFL fonts: Barlow, Space
  Grotesk and IBM Plex Mono.

## What to take

- **Icons over text.** The OP-1's transport and mode keys are a small,
  consistent symbol vocabulary: filled play/stop/record, double-triangle
  rewind, circular loop, in/out brackets, shift arrow, scissors/join, lift
  tray, waveform/drum/tape/mixer/sequencer/arp modes. `T1–T4` and `1–8`
  remain numbers.
- **Thick vector strokes.** The screen drawings are not hairline UI chrome:
  ~2 px strokes at 320×160, rounded joins, large simple shapes, and a lot of
  black space. At our 640×320 screen this means 2–3 px strokes, with 2×
  supersampling for clean anti-aliasing.
- **Proportional grotesque type.** The screen font is a light/regular
  geometric sans, not a pixel or monospace face. Use a real TTF rasterized
  with anti-aliasing; large numbers in a light weight, labels in
  regular/medium.
- **Large readouts.** Tape time and reels, mixer track numbers and faders,
  envelope curves and FM hexagons are the page. Labels are secondary.
- **Diagrammatic screens.** CWO rings, the Punch boxer, Phase curves and the
  pattern grid are simple, confident vector illustrations rather than dense
  control panels.

## Type shortlist

| Font | Character | Use |
|---|---|---|
| **Barlow Light / Regular / Medium** | Neutral industrial grotesque; closest to the field-guide screen type | **Chosen** for the screen and panel |
| **Space Grotesk** | More geometric and distinctive; a little quirkier | Strong alternative for the NOP-72 identity |
| IBM Plex Mono | Technical but typewriter-like at large sizes | Tiny values only, if at all |

The panel body can stay graphite even though the reference photos are light
aluminum; the cold metal direction is our own. The screen should follow the
reference's black background, thick line art and color-coded readouts.
