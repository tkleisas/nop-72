#pragma once

// The NOP-72 display. UI state and layout live here so both the VST3 editor
// and the Android view render identical 640x320 frames.

#include <cstdint>

namespace nop {
class Engine;
}

namespace nop::ui {

class Canvas;

class Screen {
public:
    void begin(uint64_t nowMs);
    void draw(Canvas& canvas, const Engine& engine, uint64_t nowMs);

    void drawBoot(Canvas& canvas, uint64_t nowMs) const;
    void drawSynth(Canvas& canvas, const Engine& engine, uint64_t nowMs) const;

private:
    bool m_begun = false;
    uint64_t m_beginMs = 0;
};

}  // namespace nop::ui
