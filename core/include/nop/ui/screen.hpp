#pragma once

// The NOP-72 display. UI state and layout live here so both the VST3 editor
// and the Android view render identical 640x320 frames.

#include <cstdint>

namespace nop {
class Engine;
}

namespace nop::ui {

class Canvas;

enum class Mode : int { Synth = 0, Tape = 1, Mixer = 2, Drum = 3, Seq = 4 };
enum class SynthPage : int { Fm = 0, Env = 1, Fx = 2, Lfo = 3 };

class Screen {
public:
    void begin(uint64_t nowMs);
    void draw(Canvas& canvas, const Engine& engine, uint64_t nowMs);

    void setMode(Mode mode) { m_mode = mode; }
    void setPage(SynthPage page) { m_page = page; }
    void setDrumPad(int pad) {
        m_drumPad = pad < 0 ? 0 : pad > 7 ? 7 : pad;
    }
    Mode mode() const { return m_mode; }
    SynthPage page() const { return m_page; }
    int drumPad() const { return m_drumPad; }

    void drawBoot(Canvas& canvas, uint64_t nowMs) const;
    void drawSynth(Canvas& canvas, const Engine& engine, uint64_t nowMs) const;
    void drawTape(Canvas& canvas, const Engine& engine, uint64_t nowMs) const;
    void drawMixer(Canvas& canvas, const Engine& engine, uint64_t nowMs) const;
    void drawDrum(Canvas& canvas, const Engine& engine, uint64_t nowMs) const;
    void drawSeq(Canvas& canvas, const Engine& engine, uint64_t nowMs) const;

private:
    bool m_begun = false;
    uint64_t m_beginMs = 0;
    Mode m_mode = Mode::Synth;
    SynthPage m_page = SynthPage::Fm;
    int m_drumPad = 0;
    mutable float m_fmMorph = 0.0f;
    mutable uint64_t m_fmMorphMs = 0;
    mutable bool m_fmMorphInit = false;
};

}  // namespace nop::ui
