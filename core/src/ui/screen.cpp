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
constexpr Color kDim = rgba(0x93, 0xa2, 0xad);
constexpr Color kFaint = rgba(0x4a, 0x56, 0x61);
constexpr Color kRule = rgba(0x34, 0x3b, 0x44);
constexpr Color kRuleSoft = rgba(0x22, 0x28, 0x2f);
constexpr Color kBlue = rgba(0x6f, 0xd3, 0xff);
constexpr Color kMint = rgba(0x7c, 0xff, 0xb2);
constexpr Color kBone = rgba(0xed, 0xe9, 0xdc);
constexpr Color kAmber = rgba(0xff, 0xb1, 0x5c);

constexpr int kW = 640;
constexpr int kH = 320;

using FW = FontWeight;

void centered(Canvas& c, int cx, int y, std::string_view s, int px,
              Color color, FW weight = FW::Regular) {
    c.text(cx - c.textWidth(s, px, weight) / 2, y, s, px, color, weight);
}

void header(Canvas& c, std::string_view mode, std::string_view preset,
            std::string_view transport, std::string_view bpm) {
    c.fillRect(0, 0, kW, 34, kPanel);
    c.line(0, 34, kW, 34, kRule, 2);
    c.text(16, 7, mode, 18, kInk, FW::Medium);
    const int presetX = 16 + c.textWidth(mode, 18, FW::Medium) + 14;
    c.text(presetX, 12, preset, 12, kDim);
    centered(c, kW / 2, 12, transport, 12, kBone);
    c.text(kW - 16 - c.textWidth(bpm, 11), 12, bpm, 11, kDim);
}

void tabs(Canvas& c, int active) {
    constexpr std::string_view names[4] = {"ENGINE", "ENV", "FX", "LFO"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    for (int i = 0; i < 4; ++i) {
        const int x = 16 + i * 152;
        c.fillRect(x, 42, 144, 24, i == active ? rgba(0x14, 0x1a, 0x20)
                                               : rgba(0x0d, 0x11, 0x16));
        c.strokeRect(x, 42, 144, 24, kRule, 2);
        centered(c, x + 72, 47, names[i], 12, i == active ? kInk : kDim,
                 i == active ? FW::Medium : FW::Regular);
        if (i == active) c.fillRect(x + 1, 63, 142, 3, colors[i]);
    }
}

void smallFooter(Canvas& c, Color color, int x, std::string_view label,
                 std::string_view value) {
    c.fillCircle(x + 4, 287, 4, color);
    c.text(x + 15, 279, label, 10, color);
    c.text(x + 15, 296, value, 13, kInk);
}

std::string_view engineName() { return "SINE"; }

void formatMs(char* out, size_t size, float ms) {
    if (ms < 10.0f) {
        std::snprintf(out, size, "%.1f MS", double(ms));
    } else {
        std::snprintf(out, size, "%.0f MS", double(ms));
    }
}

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
    c.strokeRect(8, 8, kW - 16, kH - 16, kRuleSoft, 2);

    c.text(24, 22, "NOP-72 / SYSTEM", 10, kDim);
    c.text(kW - 24 - c.textWidth("SLICE 0", 10), 22, "SLICE 0", 10, kAmber);

    // Wordmark: NOP- in ink, 72 in amber.
    const int titleW = c.textWidth("NOP-72", 46, FW::Medium);
    const int titleX = (kW - titleW) / 2;
    c.text(titleX, 66, "NOP-", 46, kInk, FW::Medium);
    c.text(titleX + c.textWidth("NOP-", 46, FW::Medium), 66, "72", 46, kAmber,
           FW::Medium);
    centered(c, kW / 2, 128, "6 VOICE DIGITAL TAPE MACHINE", 16, kDim,
             FW::Light);

    c.line(196, 158, 444, 158, kRuleSoft, 2);

    constexpr std::string_view labels[4] = {"CPU", "TAPE", "AUDIO", "STATE"};
    constexpr std::string_view values[4] = {"OK", "4 X 6:00", "48.0 KHZ",
                                            "EMPTY"};
    for (int i = 0; i < 4; ++i) {
        const int y = 174 + i * 24;
        c.text(220, y, labels[i], 13, kDim);
        c.text(384, y, values[i], 13, i == 0 ? kMint : kInk);
    }

    c.fillRect(220, 272, 200, 6, kRuleSoft);
    c.fillRect(220, 272, 140, 6, kBlue);
    c.text(432, 263, "READY", 13, kMint, FW::Medium);

    if ((nowMs / 500) % 2 == 0) c.fillRect(596, 174, 6, 12, kMint);
    centered(c, kW / 2, 301, "SLICE 0 / BENCH TEST", 11, kFaint);
}

void Screen::drawSynth(Canvas& c, const Engine& engine,
                       uint64_t nowMs) const {
    c.clear(kBg);

    char bpm[16] = {};
    std::snprintf(bpm, sizeof(bpm), "120.0 BPM");
    header(c, "SYNTH", "SINE", "A / 00:00:00", bpm);
    tabs(c, 0);

    // Scope.
    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    for (int i = 1; i < 4; ++i) {
        c.line(sx + sw * i / 4, sy + 1, sx + sw * i / 4, sy + sh - 1,
               rgba(0x14, 0x1a, 0x20), 1);
    }
    c.line(sx + 1, sy + sh / 2, sx + sw - 1, sy + sh / 2,
           rgba(0x1a, 0x22, 0x2a), 2);

    const float level = engine.param(Engine::ParamLevel);
    const float pitch = engine.param(Engine::ParamPitch);
    const float phase = float((nowMs % 2400) / 2400.0);
    const int mid = sy + sh / 2;
    const float amp = 14.0f + 24.0f * level;
    const int x0 = sx + 4;
    const int x1 = sx + sw - 4;
    auto sampleY = [&](int px) {
        const float u = float(px - x0) / float(x1 - x0);
        const float v = std::sin(6.2831853f * (u * 3.0f + phase) +
                                 pitch * 0.12f);
        return mid - int(v * amp);
    };
    int prevX = x0;
    int prevY = sampleY(x0);
    for (int x = x0 + 1; x <= x1; ++x) {
        const int y = sampleY(x);
        c.line(prevX, prevY, x, y, kBlue, 2);
        prevX = x;
        prevY = y;
    }
    c.text(sx + 10, sy + 9, engineName(), 14, kBlue);
    c.fillRect(sx + sw - 46, sy + 7, 38, 16, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + sw - 46, sy + 7, 38, 16, kRule, 2);
    c.text(sx + sw - 38, sy + 9, "T1", 12, kBone, FW::Medium);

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
    std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                  int(level * 100.0f + 0.5f));
    formatMs(shown[2], sizeof(shown[2]), values[2] * 1000.0f);
    formatMs(shown[3], sizeof(shown[3]), values[3] * 1000.0f);

    for (int i = 0; i < 4; ++i) {
        const int x = 24 + i * 148;
        c.text(x, 205, names[i], 11, colors[i]);
        c.text(x, 220, shown[i], 22, kInk, FW::Light);
        c.fillRect(x, 252, 128, 4, kRuleSoft);
        c.fillRect(x, 252,
                   int(std::clamp(normalized[i], 0.0f, 1.0f) * 128.0f), 4,
                   colors[i]);
    }

    c.line(0, 274, kW, 274, kRuleSoft, 2);
    smallFooter(c, kBlue, 16, "ENGINE", engineName());
    char voices[16] = {};
    std::snprintf(voices, sizeof(voices), "%d / 6", engine.activeVoices());
    smallFooter(c, kMint, 184, "VOICES", voices);
    smallFooter(c, kBone, 352, "AUDIO", "48.0 KHZ");
    smallFooter(c, kAmber, 520, "SLICE", "00");
}

}  // namespace nop::ui
