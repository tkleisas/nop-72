# Third-party notices

NOP-72 bundles or links the following third-party components.

## Barlow

The shared display renderer and the Android panel use **Barlow**
(Light / Regular / Medium).

Copyright 2017 The Barlow Project Authors.

Licensed under the SIL Open Font License, Version 1.1. The full license text
is in [`core/assets/fonts/OFL.txt`](core/assets/fonts/OFL.txt). The fonts are
embedded in `core/include/nop/ui/font_barlow.hpp` and copied to the Android
font resources for the native panel.

## stb_truetype

`third_party/stb/stb_truetype.h` is part of the **stb** single-file libraries
by Sean Barrett and contributors, dedicated to the public domain / available
under the MIT license. See the header for the full notice.

## doctest

`third_party/doctest/doctest.h` is the **doctest** testing framework, MIT
licensed.

## Oboe

The Android build links **Oboe** (Apache License 2.0).

## JUCE

The optional VST3/standalone build links **JUCE**. JUCE is available under
the GPL or a commercial JUCE license. NOP-72 is distributed as GPL-3.0-only
and uses JUCE under its GPL option; the plugin build carries the same GPL
terms as the rest of the project.

## Reference images

`docs/references/` contains local-only design study images, not part of the
build or release. Sources and attribution are listed in
[`docs/references.md`](docs/references.md).

## nlohmann/json

`third_party/nlohmann/json.hpp` is **JSON for Modern C++** by Niels Lohmann,
MIT licensed. It is used only for the versioned project JSON.
