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
constexpr Color kRed = rgba(0xff, 0x5a, 0x5a);
constexpr Color kDimBlue = rgba(0x2c, 0x5b, 0x6d);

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

void tabs(Canvas& c, int active, const std::string_view names[4]) {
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

void formatMs(char* out, size_t size, float ms) {
    if (ms < 10.0f) {
        std::snprintf(out, size, "%.1f MS", double(ms));
    } else {
        std::snprintf(out, size, "%.0f MS", double(ms));
    }
}

void formatTime(char* out, size_t size, double seconds) {
    if (seconds < 0.0) seconds = 0.0;
    const int total = int(seconds + 0.5);
    std::snprintf(out, size, "%d:%02d", total / 60, total % 60);
}

void hexagon(Canvas& c, int cx, int cy, int radius, Color color,
             int thickness) {
    int px = 0;
    int py = 0;
    for (int i = 0; i <= 6; ++i) {
        const float angle = (float(i) * 60.0f - 90.0f) *
                            3.14159265358979323846f / 180.0f;
        const int x = cx + int(std::cos(angle) * float(radius));
        const int y = cy + int(std::sin(angle) * float(radius));
        if (i > 0) c.line(px, py, x, y, color, thickness);
        px = x;
        py = y;
    }
}

float pNorm(const Engine& engine, bool drum, int index) {
    return drum ? engine.drumParam(index) : engine.param(index);
}

float pActual(const Engine& engine, bool drum, int index) {
    return drum ? engine.drumActual(index) : engine.actual(index);
}

void paramRow(Canvas& c, const Engine& engine, bool drum, int page,
              const std::string_view names[4], const Color colors[4],
              const char* const shown[4]) {
    for (int i = 0; i < 4; ++i) {
        const int x = 24 + i * 148;
        c.text(x, 205, names[i], 11, colors[i]);
        c.text(x, 220, shown[i], 22, kInk, FW::Light);
        c.fillRect(x, 252, 128, 4, kRuleSoft);
        c.fillRect(x, 252,
                   int(std::clamp(pNorm(engine, drum, page * 4 + i), 0.0f,
                                  1.0f) *
                       128.0f),
                   4, colors[i]);
    }
}

void pageFooter(Canvas& c, const Engine& engine, std::string_view pageName) {
    c.line(0, 274, kW, 274, kRuleSoft, 2);
    smallFooter(c, kBlue, 16, "ENGINE", pageName);
    char voices[16] = {};
    std::snprintf(voices, sizeof(voices), "%d / 6", engine.activeVoices());
    smallFooter(c, kMint, 184, "VOICES", voices);
    smallFooter(c, kBone, 352, "AUDIO", "48.0 KHZ");
    smallFooter(c, kAmber, 520, "SLICE", "01");
}

void drawFmPage(Canvas& c, const Engine& engine) {
    header(c, "SYNTH", "FM", "A / 00:00:00", "120.0 BPM");
    constexpr std::string_view tabNames[4] = {"ENGINE", "ENV", "FX", "LFO"};
    tabs(c, 0, tabNames);

    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    const int cx = kW / 2;
    const int op1x = cx;
    const int op1y = sy + 30;
    const int op2x = cx;
    const int op2y = sy + 68;
    const int op3x = cx - 78;
    const int op3y = sy + 92;
    const int op4x = cx + 78;
    const int op4y = sy + 92;
    c.line(op1x, op1y, op2x, op2y, kRule, 2);
    c.line(op2x, op2y, op3x, op3y, kRule, 2);
    c.line(op2x, op2y, op4x, op4y, kRule, 2);
    hexagon(c, op1x, op1y, 22, kBlue, 2);
    hexagon(c, op2x, op2y, 22, kMint, 2);
    hexagon(c, op3x, op3y, 22, kBone, 2);
    hexagon(c, op4x, op4y, 22, kAmber, 2);
    centered(c, op1x, op1y - 8, "1", 16, kBlue, FW::Medium);
    centered(c, op2x, op2y - 8, "2", 16, kMint, FW::Medium);
    centered(c, op3x, op3y - 8, "3", 16, kBone, FW::Medium);
    centered(c, op4x, op4y - 8, "4", 16, kAmber, FW::Medium);
    c.text(sx + 10, sy + 9, "FM", 14, kBlue);
    c.fillRect(sx + sw - 46, sy + 7, 38, 16, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + sw - 46, sy + 7, 38, 16, kRule, 2);
    c.text(sx + sw - 38, sy + 9, "T1", 12, kBone, FW::Medium);

    constexpr std::string_view names[4] = {"FM AMT", "RATIO", "TOPOLOGY",
                                           "DETUNE"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    constexpr const char* topologies[4] = {"SERIAL", "PARALLEL", "TWIN",
                                           "STACK"};
    const float amount = engine.actual(0);
    const float ratio = engine.actual(1);
    const int topology = std::clamp(int(std::lround(engine.actual(2))), 0, 3);
    const float detune = engine.actual(3);
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%d%%",
                  int(amount * 100.0f + 0.5f));
    std::snprintf(shown[1], sizeof(shown[1]), "%.2f", double(ratio));
    std::snprintf(shown[2], sizeof(shown[2]), "%s", topologies[topology]);
    std::snprintf(shown[3], sizeof(shown[3]), "%+.0f CT",
                  double(detune * 100.0f));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, false, 0, names, colors, shownPtr);
    pageFooter(c, engine, "FM");
}

void drawEnvPage(Canvas& c, const Engine& engine, bool drum) {
    header(c, drum ? "DRUM" : "SYNTH", drum ? "KIT 01" : "ENV",
           "A / 00:00:00", "120.0 BPM");
    constexpr std::string_view synthTabs[4] = {"ENGINE", "ENV", "FX", "LFO"};
    constexpr std::string_view drumTabs[4] = {"KIT", "ENV", "FX", "LFO"};
    tabs(c, 1, drum ? drumTabs : synthTabs);

    const float a = pActual(engine, drum, 4);
    const float d = pActual(engine, drum, 5);
    const float s = pActual(engine, drum, 6);
    const float r = pActual(engine, drum, 7);
    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    c.line(sx + 1, sy + sh / 2, sx + sw - 1, sy + sh / 2, kRuleSoft, 1);

    const float hold = 0.25f;
    const float total = std::max(0.2f, a + d + hold + r);
    const int x0 = sx + 20;
    const int x1 = sx + sw - 20;
    const int span = x1 - x0;
    const int top = sy + 12;
    const int bottom = sy + sh - 12;
    const int sustainY = bottom - int((bottom - top) * s);
    const int ax = x0 + int(span * a / total);
    const int dx = ax + int(span * d / total);
    const int hx = dx + int(span * hold / total);
    c.line(x0, bottom, ax, top, kMint, 2);
    c.line(ax, top, dx, sustainY, kMint, 2);
    c.line(dx, sustainY, hx, sustainY, kMint, 2);
    c.line(hx, sustainY, x1, bottom, kMint, 2);
    c.fillCircle(ax, top, 4, kMint);
    c.fillCircle(dx, sustainY, 4, kAmber);
    c.fillCircle(hx, sustainY, 4, kBone);
    c.fillCircle(x1, bottom, 4, kRed);
    c.text(sx + sw - 10 - c.textWidth("ADSR", 14), sy + 9, "ADSR", 14,
           kMint);

    constexpr std::string_view names[4] = {"ATTACK", "DECAY", "SUSTAIN",
                                           "RELEASE"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    char shown[4][24] = {};
    formatMs(shown[0], sizeof(shown[0]), a * 1000.0f);
    formatMs(shown[1], sizeof(shown[1]), d * 1000.0f);
    std::snprintf(shown[2], sizeof(shown[2]), "%d%%", int(s * 100.0f + 0.5f));
    formatMs(shown[3], sizeof(shown[3]), r * 1000.0f);
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, drum, 1, names, colors, shownPtr);
    pageFooter(c, engine, drum ? "KIT 01" : "ENV");
}

void drawFxPage(Canvas& c, const Engine& engine, bool drum) {
    header(c, drum ? "DRUM" : "SYNTH", drum ? "KIT 01" : "FX",
           "A / 00:00:00", "120.0 BPM");
    constexpr std::string_view synthTabs[4] = {"ENGINE", "ENV", "FX", "LFO"};
    constexpr std::string_view drumTabs[4] = {"KIT", "ENV", "FX", "LFO"};
    tabs(c, 2, drum ? drumTabs : synthTabs);

    const float time = pActual(engine, drum, 8);
    const float feedback = pActual(engine, drum, 9);
    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    const int mid = sy + sh / 2;
    c.line(sx + 12, mid, sx + sw - 12, mid, kRule, 1);
    const int spacing = std::clamp(int(30.0f + time * 100.0f), 34, 92);
    for (int i = 0; i < 7; ++i) {
        const int x = sx + 45 + i * spacing;
        if (x > sx + sw - 20) break;
        const float level = std::pow(0.55f + 0.35f * feedback, float(i));
        const int h = int(8.0f + 40.0f * level);
        c.fillRect(x, mid - h, 5, h * 2, i == 0 ? kAmber : kDimBlue);
        c.fillCircle(x + 2, mid, 3, i == 0 ? kAmber : kBone);
    }
    c.text(sx + sw - 10 - c.textWidth("DELAY", 14), sy + 9, "DELAY", 14,
           kAmber);

    constexpr std::string_view names[4] = {"TIME", "FEEDBACK", "TONE", "MIX"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    char shown[4][24] = {};
    formatMs(shown[0], sizeof(shown[0]), time * 1000.0f);
    std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                  int(feedback * 100.0f + 0.5f));
    std::snprintf(shown[2], sizeof(shown[2]), "%.0f HZ",
                  double(pActual(engine, drum, 10)));
    std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                  int(pActual(engine, drum, 11) * 100.0f + 0.5f));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, drum, 2, names, colors, shownPtr);
    pageFooter(c, engine, drum ? "KIT 01" : "FX");
}

void drawLfoPage(Canvas& c, const Engine& engine, bool drum) {
    header(c, drum ? "DRUM" : "SYNTH", drum ? "KIT 01" : "LFO",
           "A / 00:00:00", "120.0 BPM");
    constexpr std::string_view synthTabs[4] = {"ENGINE", "ENV", "FX", "LFO"};
    constexpr std::string_view drumTabs[4] = {"KIT", "ENV", "FX", "LFO"};
    tabs(c, 3, drum ? drumTabs : synthTabs);

    const float rate = pActual(engine, drum, 12);
    const float depth = pActual(engine, drum, 13);
    const int shape = std::clamp(
        int(std::lround(pActual(engine, drum, 14))), 0, 3);
    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    const int mid = sy + sh / 2;
    c.line(sx + 1, mid, sx + sw - 1, mid, kRuleSoft, 1);
    const float amp = 10.0f + 38.0f * depth;
    int prevX = sx + 8;
    int prevY = mid;
    const int samples = 400;
    for (int i = 0; i <= samples; ++i) {
        const float u = float(i) / float(samples);
        const float phase = std::fmod(u * (1.0f + rate / 4.0f), 1.0f);
        float v = 0.0f;
        switch (shape) {
            case 1: v = 1.0f - 4.0f * std::abs(phase - 0.5f); break;
            case 2: v = 2.0f * phase - 1.0f; break;
            case 3: v = phase < 0.5f ? 1.0f : -1.0f; break;
            default: v = std::sin(6.2831853f * phase); break;
        }
        const int x = sx + 8 + int(u * float(sw - 16));
        const int y = mid - int(v * amp);
        c.line(prevX, prevY, x, y, kBone, 2);
        prevX = x;
        prevY = y;
    }
    c.text(sx + 10, sy + 9, "LFO", 14, kBone);

    constexpr std::string_view names[4] = {"RATE", "DEPTH", "SHAPE", "DEST"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    constexpr const char* shapes[4] = {"SINE", "TRI", "SAW", "SQR"};
    constexpr const char* dests[4] = {"PITCH", "FM", "AMP", "PAN"};
    const int dest = std::clamp(
        int(std::lround(pActual(engine, drum, 15))), 0, 3);
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%.2f HZ", double(rate));
    std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                  int(depth * 100.0f + 0.5f));
    std::snprintf(shown[2], sizeof(shown[2]), "%s", shapes[shape]);
    std::snprintf(shown[3], sizeof(shown[3]), "%s", dests[dest]);
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, drum, 3, names, colors, shownPtr);
    pageFooter(c, engine, drum ? "KIT 01" : "LFO");
}

std::string sampledCount(const Engine& engine) {
    int count = 0;
    for (int i = 0; i < 8; ++i) count += engine.drumSampleLoaded(i) ? 1 : 0;
    return std::to_string(count) + " / 8";
}

void drawDrumKitPage(Canvas& c, const Engine& engine, int selectedPad) {
    header(c, "DRUM", "KIT 01", "A / 00:00:00", "120.0 BPM");
    constexpr std::string_view tabNames[4] = {"KIT", "ENV", "FX", "LFO"};
    tabs(c, 0, tabNames);
    constexpr std::string_view padNames[8] = {
        "KICK", "SNARE", "HAT", "TOM", "CLAP", "METAL", "RIM", "COW"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    const int mask = engine.drumActiveMask();
    for (int i = 0; i < 8; ++i) {
        const int col = i % 4;
        const int row = i / 4;
        const int x = 24 + col * 148;
        const int y = 88 + row * 64;
        const bool active = (mask & (1 << i)) != 0;
        const bool selected = i == selectedPad;
        const bool sampled = engine.drumSampleLoaded(i);
        c.fillRect(x, y, 136, 52,
                   active ? rgba(0x16, 0x22, 0x28)
                          : selected ? rgba(0x14, 0x1a, 0x21)
                                     : rgba(0x0d, 0x11, 0x16));
        c.strokeRect(x, y, 136, 52,
                     active ? colors[col] : selected ? kInk : kRuleSoft,
                     selected ? 3 : 2);
        c.text(x + 10, y + 10, padNames[i], 13, active ? colors[col] : kDim,
               active ? FW::Medium : FW::Regular);
        if (sampled) {
            c.fillRect(x + 96, y + 8, 30, 14, rgba(0x16, 0x22, 0x28));
            c.strokeRect(x + 96, y + 8, 30, 14, colors[col], 1);
            c.text(x + 100, y + 9, "SMP", 10, colors[col], FW::Medium);
        }
        char number[8] = {};
        std::snprintf(number, sizeof(number), "%d", i + 1);
        c.text(x + 126 - c.textWidth(number, 14, FW::Light), y + 30, number,
               14, active ? kInk : kFaint, FW::Light);
    }

    constexpr std::string_view names[4] = {"TUNE", "DECAY", "TONE", "NOISE"};
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%.2f X",
                  double(engine.drumActual(0)));
    formatMs(shown[1], sizeof(shown[1]), engine.drumActual(1) * 1000.0f);
    std::snprintf(shown[2], sizeof(shown[2]), "%.0f HZ",
                  double(engine.drumActual(2)));
    std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                  int(engine.drumActual(3) * 100.0f + 0.5f));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, true, 0, names, colors, shownPtr);

    c.line(0, 274, kW, 274, kRuleSoft, 2);
    char padLabel[24] = {};
    const std::string padName(padNames[selectedPad]);
    std::snprintf(padLabel, sizeof(padLabel), "%d %s", selectedPad + 1,
                  padName.c_str());
    smallFooter(c, kBlue, 16, "PAD", padLabel);
    std::string sampleName = engine.drumSampleName(selectedPad);
    if (sampleName.size() > 15) sampleName = sampleName.substr(0, 14) + "~";
    smallFooter(c, kMint, 184, "SAMPLE",
                sampleName.empty() ? "SYNTH" : sampleName);
    smallFooter(c, kBone, 352, "AUDIO", "48.0 KHZ");
    smallFooter(c, kAmber, 520, "KIT", sampledCount(engine));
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
        return;
    }
    switch (m_mode) {
        case Mode::Tape:
            drawTape(canvas, engine, nowMs);
            break;
        case Mode::Mixer:
            drawMixer(canvas, engine, nowMs);
            break;
        case Mode::Drum:
            drawDrum(canvas, engine, nowMs);
            break;
        case Mode::Synth:
        default:
            drawSynth(canvas, engine, nowMs);
            break;
    }
}

void Screen::drawSynth(Canvas& c, const Engine& engine,
                       uint64_t) const {
    c.clear(kBg);
    switch (m_page) {
        case SynthPage::Env:
            drawEnvPage(c, engine, false);
            break;
        case SynthPage::Fx:
            drawFxPage(c, engine, false);
            break;
        case SynthPage::Lfo:
            drawLfoPage(c, engine, false);
            break;
        case SynthPage::Fm:
        default:
            drawFmPage(c, engine);
            break;
    }
}

void Screen::drawTape(Canvas& c, const Engine& engine, uint64_t) const {
    c.clear(kBg);
    header(c, "TAPE", "PROJECT", "A / 00:00:00", "120.0 BPM");
    constexpr std::string_view tabNames[4] = {"TRK 1", "TRK 2", "TRK 3",
                                              "TRK 4"};
    tabs(c, engine.armedTrack(), tabNames);

    const int sx = 24;
    const int sy = 92;
    const int sw = kW - 48;
    const int laneH = 34;
    const int gap = 8;
    int64_t maxUsed = 0;
    for (int t = 0; t < Engine::kTracks; ++t) {
        maxUsed = std::max(maxUsed, engine.tapeUsedLength(t));
    }
    const double displayFrames =
        std::max(48000.0 * 10.0, double(maxUsed) + 48000.0);
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    for (int t = 0; t < Engine::kTracks; ++t) {
        const int y = sy + t * (laneH + gap);
        c.fillRect(sx, y, sw, laneH, rgba(0x0a, 0x0d, 0x11));
        c.strokeRect(sx, y, sw, laneH, t == engine.armedTrack() ? colors[t]
                                                               : kRuleSoft,
                     2);
        c.text(sx + 8, y + 8, (t == 0 ? "T1" : t == 1 ? "T2" : t == 2 ? "T3"
                                                                     : "T4"),
               12, colors[t], FW::Medium);
        const int64_t used = engine.tapeUsedLength(t);
        if (used > 0) {
            const int w = std::clamp(int(double(used) / displayFrames *
                                         double(sw - 44)),
                                     2, sw - 44);
            const Color dim = rgba(uint8_t(redOf(colors[t]) / 3),
                                   uint8_t(greenOf(colors[t]) / 3),
                                   uint8_t(blueOf(colors[t]) / 3));
            c.fillRect(sx + 38, y + 8, w, laneH - 16, dim);
            const int center = y + laneH / 2;
            const int half = (laneH - 16) / 2;
            for (int x = 0; x < w; ++x) {
                const int64_t frame = int64_t(
                    double(x) / double(std::max(1, w - 1)) * double(used));
                const int sample = int(engine.tapeSample(t, frame));
                const int h = int(double(sample) / 32768.0 * double(half));
                c.line(sx + 38 + x, center - h, sx + 38 + x, center + h,
                       colors[t], 1);
            }
        }
        const int64_t pos = engine.tapePosition();
        const int px = std::clamp(
            sx + 38 + int(double(pos) / displayFrames * double(sw - 44)),
            sx + 38, sx + sw - 6);
        if (!engine.playing() && !engine.recording()) {
            c.line(px, y + 2, px, y + laneH - 2, kFaint, 1);
        } else {
            c.line(px, y + 2, px, y + laneH - 2, kRed, 2);
        }
    }
    const int64_t loopIn = engine.tapeLoopIn();
    const int64_t loopOut = engine.tapeLoopOut();
    const int laneTop = sy - 2;
    const int laneBottom = sy + 4 * (laneH + gap) - gap + 2;
    auto markerX = [&](int64_t frame) {
        return std::clamp(
            sx + 38 + int(double(frame) / displayFrames * double(sw - 44)),
            sx + 38, sx + sw - 6);
    };
    if (loopOut > loopIn) {
        const Color markerColor = engine.tapeLoop() ? kAmber : kFaint;
        c.line(markerX(loopIn), laneTop, markerX(loopIn), laneBottom,
               markerColor, 2);
        c.line(markerX(loopOut), laneTop, markerX(loopOut), laneBottom,
               markerColor, 2);
    }
    for (int i = 0; i < engine.tapeSplitCount(); ++i) {
        const int64_t split = engine.tapeSplit(i);
        const int x = markerX(split);
        c.line(x, laneTop, x, laneBottom, rgba(0xed, 0xe9, 0xdc, 0x60), 1);
    }

    char pos[24] = {};
    char used[24] = {};
    char speed[24] = {};
    formatTime(pos, sizeof(pos), double(engine.tapePosition()) /
                                  engine.sampleRate());
    formatTime(used, sizeof(used), double(maxUsed) / engine.sampleRate());
    std::snprintf(speed, sizeof(speed), "%.2f X", double(engine.tapeSpeed()));
    const char* status = engine.recording() ? "REC"
                         : engine.playing() && engine.tapeReverse() ? "REV"
                         : engine.playing() ? "PLAY"
                                            : "STOP";
    c.text(sx, sy - 16, status, 11,
           engine.recording() ? kRed : engine.playing() ? kMint : kDim,
           FW::Medium);
    c.text(sx + sw - c.textWidth(pos, 12), sy - 16, pos, 12, kBone);

    // Tape tricks legend.
    c.text(sx, 258,
           "1 REV   2 STOP   3 SPD   4 LOOP   5 REW   6 UNDO", 9, kFaint);
    c.line(0, 274, kW, 274, kRuleSoft, 2);
    smallFooter(c, kBlue, 16, "SPEED", speed);
    smallFooter(c, kMint, 184, "LOOP",
                engine.tapeLoop() ? "ON" : "OFF");
    char armed[16] = {};
    std::snprintf(armed, sizeof(armed), "T%d",
                  std::clamp(engine.armedTrack(), 0, 3) + 1);
    smallFooter(c, kBone, 352, "ARMED", armed);
    smallFooter(c, kAmber, 520, "USED", used);
}

void Screen::drawMixer(Canvas& c, const Engine& engine, uint64_t) const {
    c.clear(kBg);
    header(c, "MIXER", "TRACK LEVELS", "A / 00:00:00", "120.0 BPM");
    constexpr std::string_view tabNames[4] = {"LEVELS", "PAN", "EQ", "MASTER"};
    tabs(c, 0, tabNames);
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    const int top = 96;
    const int bottom = 232;
    for (int t = 0; t < 4; ++t) {
        const int x = 64 + t * 110;
        const bool muted = engine.trackMute(t);
        const Color color = muted ? kFaint : colors[t];
        c.text(x, 82, muted ? "MUTE" : "TRK", 10, color);
        char number[8] = {};
        std::snprintf(number, sizeof(number), "%d", t + 1);
        c.fillRect(x + 28, top, 6, bottom - top, rgba(0x11, 0x16, 0x1c));
        const float level = engine.trackLevel(t);
        const int y = bottom - int((bottom - top) * level);
        c.fillRect(x + 12, y - 5, 38, 11, rgba(0x1a, 0x20, 0x28));
        c.strokeRect(x + 12, y - 5, 38, 11, color, 2);
        c.line(x + 18, y, x + 44, y, color, 2);
        c.text(x + 31 - c.textWidth(number, 28, FW::Light) / 2, 240, number, 28,
               color, FW::Light);
        const float pan = engine.trackPan(t);
        c.line(x + 4, 258, x + 58, 258, kRule, 1);
        c.fillCircle(x + 31 + int(pan * 22.0f), 258, 3, color);
    }
    c.line(500, 82, 500, 268, kRuleSoft, 2);
    c.text(516, 82, "MASTER", 10, kInk);
    const int masterX = 526;
    c.fillRect(masterX + 20, top, 6, bottom - top, rgba(0x11, 0x16, 0x1c));
    const float master = engine.masterLevel();
    const int my = bottom - int((bottom - top) * master);
    c.fillRect(masterX + 4, my - 5, 38, 11, rgba(0x1a, 0x20, 0x28));
    c.strokeRect(masterX + 4, my - 5, 38, 11, kMint, 2);
    for (int i = 0; i < 12; ++i) {
        const int y = top + i * 11;
        c.fillRect(584, y, 24, 4, i < int(master * 12) ? kMint : kRuleSoft);
    }
    char masterValue[16] = {};
    std::snprintf(masterValue, sizeof(masterValue), "%d%%",
                  int(master * 100.0f + 0.5f));
    c.text(516, 240, masterValue, 16, kInk, FW::Light);
    c.line(0, 274, kW, 274, kRuleSoft, 2);
    for (int t = 0; t < 4; ++t) {
        char label[8] = {};
        char value[16] = {};
        std::snprintf(label, sizeof(label), "TRK %d", t + 1);
        if (engine.trackMute(t)) {
            std::snprintf(value, sizeof(value), "MUTE");
        } else {
            std::snprintf(value, sizeof(value), "%d%%",
                          int(engine.trackLevel(t) * 100.0f + 0.5f));
        }
        smallFooter(c, engine.trackMute(t) ? kFaint : colors[t],
                    16 + t * 156, label, value);
    }
}

void Screen::drawDrum(Canvas& c, const Engine& engine, uint64_t) const {
    c.clear(kBg);
    switch (m_page) {
        case SynthPage::Env:
            drawEnvPage(c, engine, true);
            break;
        case SynthPage::Fx:
            drawFxPage(c, engine, true);
            break;
        case SynthPage::Lfo:
            drawLfoPage(c, engine, true);
            break;
        case SynthPage::Fm:
        default:
            drawDrumKitPage(c, engine, m_drumPad);
            break;
    }
}

void Screen::drawBoot(Canvas& c, uint64_t nowMs) const {
    c.clear(kBg);
    c.strokeRect(8, 8, kW - 16, kH - 16, kRuleSoft, 2);

    c.text(24, 22, "NOP-72 / SYSTEM", 10, kDim);
    c.text(kW - 24 - c.textWidth("SLICE 0", 10), 22, "SLICE 0", 10, kAmber);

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

}  // namespace nop::ui
