#include "nop/ui/screen.hpp"

#include "nop/engine.hpp"
#include "nop/ui/canvas.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string_view>

namespace nop::ui {
namespace {

constexpr Color kBg = rgba(0x06, 0x09, 0x0c);
constexpr Color kPanel = rgba(0x08, 0x0b, 0x0f);
constexpr Color kInk = rgba(0xe9, 0xf2, 0xf3);
constexpr Color kDim = rgba(0x7e, 0x8b, 0x96);
constexpr Color kFaint = rgba(0x3a, 0x43, 0x4d);
constexpr Color kRule = rgba(0x2c, 0x32, 0x3b);
constexpr Color kRuleSoft = rgba(0x20, 0x25, 0x2c);
constexpr Color kBlue = rgba(0x6f, 0xd3, 0xff);
constexpr Color kMint = rgba(0x7c, 0xff, 0xb2);
constexpr Color kBone = rgba(0xed, 0xe9, 0xdc);
constexpr Color kAmber = rgba(0xff, 0xb1, 0x5c);
constexpr Color kRed = rgba(0xff, 0x5a, 0x5a);

constexpr int kW = 640;
constexpr int kH = 320;

void centered(Canvas& c, int cx, int y, std::string_view s, int scale,
              Color color) {
    c.text(cx - Canvas::textWidth(s, scale) / 2, y, s, scale, color);
}

void header(Canvas& c, std::string_view mode, std::string_view preset,
            std::string_view transport, std::string_view bpm) {
    c.fillRect(0, 0, kW, 30, kPanel);
    c.line(0, 30, kW, 30, kRuleSoft);
    c.text(16, 13, mode, 2, kInk);
    c.text(16 + Canvas::textWidth(mode, 2) + 12, 16, preset, 1, kDim);
    centered(c, kW / 2, 16, transport, 1, kBone);
    c.text(kW - 16 - Canvas::textWidth(bpm, 1), 16, bpm, 1, kDim);
}

void tabs(Canvas& c, int active) {
    constexpr std::string_view names[4] = {"T1 ENGINE", "T2 ENV", "T3 FX",
                                           "T4 LFO"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    for (int i = 0; i < 4; ++i) {
        const int x = 16 + i * 148;
        c.fillRect(x, 38, 140, 22, i == active ? rgba(0x14, 0x1a, 0x20)
                                               : rgba(0x0d, 0x11, 0x16));
        c.strokeRect(x, 38, 140, 22, kRuleSoft);
        centered(c, x + 70, 43, names[i], 2, i == active ? kInk : kDim);
        if (i == active) c.fillRect(x, 58, 140, 2, colors[i]);
    }
}

void smallFooter(Canvas& c, Color color, int x, std::string_view label,
                 std::string_view value) {
    c.fillCircle(x + 4, 288, 4, color);
    c.text(x + 15, 280, label, 2, color);
    c.text(x + 15, 302, value, 2, kInk);
}

std::string_view engineName() { return "SINE"; }

}  // namespace

void Screen::begin(uint64_t nowMs) {
    m_begun = true;
    m_beginMs = nowMs;
}

void Screen::draw(Canvas& canvas, const Engine& engine, uint64_t nowMs) {
    if (!m_begun) begin(nowMs);
    const uint64_t elapsed = nowMs >= m_beginMs ? nowMs - m_beginMs : 0;
    if (elapsed < 1600) {
        drawBoot(canvas, nowMs);
    } else {
        drawSynth(canvas, engine, nowMs);
    }
}

void Screen::drawBoot(Canvas& c, uint64_t nowMs) const {
    c.clear(kBg);
    c.strokeRect(8, 8, kW - 16, kH - 16, kRuleSoft);

    c.text(24, 24, "NOP-72 / SYSTEM", 1, kDim);
    c.text(kW - 24 - Canvas::textWidth("SLICE 0", 1), 24, "SLICE 0", 1,
           kAmber);

    // Wordmark: NOP- in ink, 72 in amber.
    const int titleX = 232;
    c.text(titleX, 76, "NOP-", 5, kInk);
    c.text(titleX + 4 * 6 * 5, 76, "72", 5, kAmber);
    centered(c, kW / 2, 130, "6 VOICE DIGITAL TAPE MACHINE", 2, kDim);

    c.line(196, 158, 444, 158, kRuleSoft);

    constexpr std::string_view labels[4] = {"CPU", "TAPE", "AUDIO", "STATE"};
    constexpr std::string_view values[4] = {"OK", "4 X 6:00", "48.0 KHZ",
                                            "EMPTY"};
    for (int i = 0; i < 4; ++i) {
        const int y = 174 + i * 20;
        c.text(220, y, labels[i], 2, kDim);
        c.text(360, y, values[i], 2, i == 0 ? kMint : kInk);
    }

    c.fillRect(220, 262, 200, 4, kRuleSoft);
    c.fillRect(220, 262, 140, 4, kBlue);
    c.text(432, 256, "READY", 2, kMint);

    if ((nowMs / 500) % 2 == 0) c.fillRect(596, 174, 6, 10, kMint);
    centered(c, kW / 2, 300, "SLICE 0 / BENCH TEST", 1, kFaint);
}

void Screen::drawSynth(Canvas& c, const Engine& engine, uint64_t nowMs) const {
    c.clear(kBg);

    char bpm[16] = {};
    std::snprintf(bpm, sizeof(bpm), "120.0 BPM");
    header(c, "SYNTH", "SINE / T1 ENGINE", "A / 00:00:00", bpm);
    tabs(c, 0);

    // Scope.
    const int sx = 24;
    const int sy = 76;
    const int sw = kW - 48;
    const int sh = 122;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft);
    for (int i = 1; i < 4; ++i) {
        c.line(sx + sw * i / 4, sy + 1, sx + sw * i / 4, sy + sh - 1,
               rgba(0x14, 0x1a, 0x20));
    }
    c.line(sx + 1, sy + sh / 2, sx + sw - 1, sy + sh / 2,
           rgba(0x1a, 0x22, 0x2a));

    const float level = engine.param(Engine::ParamLevel);
    const float pitch = engine.param(Engine::ParamPitch);
    const float phase = float((nowMs % 2400) / 2400.0);
    const int mid = sy + sh / 2;
    const float amp = 14.0f + 24.0f * level;
    int prevX = sx + 1;
    int prevY = mid;
    for (int x = 1; x < sw - 1; ++x) {
        const float u = float(x) / float(sw - 2);
        const float v = std::sin(6.2831853f * (u * 3.0f + phase) +
                                 pitch * 0.12f);
        const int y = mid - int(v * amp);
        c.line(prevX, prevY, sx + x, y, kBlue, 1);
        prevX = sx + x;
        prevY = y;
    }
    c.text(sx + 8, sy + 8, engineName(), 2, kBlue);
    c.fillRect(sx + sw - 44, sy + 6, 36, 14, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + sw - 44, sy + 6, 36, 14, kRuleSoft);
    c.text(sx + sw - 36, sy + 9, "T1", 2, kBone);

    // Four parameters.
    constexpr std::string_view names[4] = {"PITCH", "LEVEL", "ATTACK",
                                           "RELEASE"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    float values[4] = {pitch, level, engine.param(Engine::ParamAttack),
                       engine.param(Engine::ParamRelease)};
    float normalized[4] = {
        (pitch + 24.0f) / 48.0f,
        level,
        (values[2] - 0.001f) / 1.999f,
        (values[3] - 0.005f) / 3.995f,
    };
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%+.1f ST", double(pitch));
    std::snprintf(shown[1], sizeof(shown[1]), "%d%%", int(level * 100.0f + 0.5f));
    std::snprintf(shown[2], sizeof(shown[2]), "%.0f MS",
                  double(values[2] * 1000.0f));
    std::snprintf(shown[3], sizeof(shown[3]), "%.0f MS",
                  double(values[3] * 1000.0f));

    for (int i = 0; i < 4; ++i) {
        const int x = 24 + i * 148;
        c.text(x, 202, names[i], 2, colors[i]);
        c.fillRect(x, 222, 128, 5, rgba(0x12, 0x18, 0x20));
        c.fillRect(x, 222, int(std::clamp(normalized[i], 0.0f, 1.0f) * 128.0f),
                   5, colors[i]);
        c.text(x + 128 - Canvas::textWidth(shown[i], 2), 236, shown[i], 2,
               kInk);
    }

    c.line(0, 274, kW, 274, kRuleSoft);
    smallFooter(c, kBlue, 16, "T1 ENGINE", engineName());
    char voices[16] = {};
    std::snprintf(voices, sizeof(voices), "%d / 6",
                  engine.activeVoices());
    smallFooter(c, kMint, 184, "VOICES", voices);
    smallFooter(c, kBone, 352, "AUDIO", "48.0 KHZ");
    smallFooter(c, kAmber, 520, "SLICE", "00");
}

}  // namespace nop::ui
