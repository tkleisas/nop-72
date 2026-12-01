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

std::string bpmText(const Engine& engine) {
    char text[24] = {};
    std::snprintf(text, sizeof(text), "%.1f BPM",
                  double(engine.sequencer().bpm()));
    return text;
}

std::string noteName(int note) {
    if (note < 0) return "..";
    constexpr const char* names[12] = {"C", "C#", "D", "D#", "E", "F",
                                       "F#", "G", "G#", "A", "A#", "B"};
    return std::string(names[((note % 12) + 12) % 12]) +
           std::to_string(note / 12 - 1);
}

void header(Canvas& c, std::string_view mode, std::string_view preset,
            std::string_view transport, std::string_view bpm) {
    c.fillRect(0, 0, kW, 34, kPanel);
    c.line(0, 34, kW, 34, kRule, 2);
    c.text(16, 7, mode, 18, kInk, FW::Medium);
    const int presetX = 16 + c.textWidth(mode, 18, FW::Medium) + 14;
    c.text(presetX, 11, preset, 13, kDim);
    centered(c, kW / 2, 11, transport, 13, kBone);
    c.text(kW - 16 - c.textWidth(bpm, 12), 11, bpm, 12, kDim);
}

void drawArpChip(Canvas& c, bool on) {
    const int x = 452;
    const int y = 6;
    const int w = 92;
    const int h = 22;
    c.fillRect(x, y, w, h, on ? rgba(0x14, 0x1d, 0x18)
                              : rgba(0x0d, 0x11, 0x16));
    c.strokeRect(x, y, w, h, on ? kMint : kRule, 1);
    c.fillCircle(x + 10, y + h / 2, 3, on ? kMint : kFaint);
    c.text(x + 18, y + 5, on ? "ARP ON" : "ARP OFF", 10,
           on ? kMint : kDim, FW::Medium);
}

void tabs(Canvas& c, int active, const std::string_view names[4]) {
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    for (int i = 0; i < 4; ++i) {
        const int x = 16 + i * 152;
        c.fillRect(x, 42, 144, 24, i == active ? rgba(0x14, 0x1a, 0x20)
                                               : rgba(0x0d, 0x11, 0x16));
        c.strokeRect(x, 42, 144, 24, kRule, 2);
        centered(c, x + 72, 46, names[i], 13, i == active ? kInk : kDim,
                 i == active ? FW::Medium : FW::Regular);
        if (i == active) c.fillRect(x + 1, 63, 142, 3, colors[i]);
    }
}

void smallFooter(Canvas& c, Color color, int x, std::string_view label,
                 std::string_view value) {
    c.fillCircle(x + 4, 287, 4, color);
    c.text(x + 15, 278, label, 11, color);
    c.text(x + 15, 296, value, 14, kInk);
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
        c.text(x, 204, names[i], 12, colors[i]);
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

void engineBadge(Canvas& c, int x, int y, std::string_view name,
                 Color color) {
    c.fillRect(x, y, 116, 34, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(x, y, 116, 34, color, 2);
    c.text(x + 10, y + 7, name, 15, color, FW::Medium);
    c.text(x + 10, y + 22, "TAP TO SWITCH", 8, kFaint);
}

void drawFmPage(Canvas& c, const Engine& engine, float morph) {
    header(c, "SYNTH", "FM", "A / 00:00:00", bpmText(engine));
    constexpr std::string_view tabNames[4] = {"ENGINE", "ENV", "FX", "LFO"};
    tabs(c, 0, tabNames);

    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    struct Layout {
        float x[4];
        float y[4];
    };
    constexpr Layout layouts[4] = {
        // SERIAL: modulator tree.
        {{320.0f, 320.0f, 242.0f, 398.0f},
         {108.0f, 146.0f, 170.0f, 170.0f}},
        // PARALLEL: four operators on a shared bus.
        {{200.0f, 280.0f, 360.0f, 440.0f},
         {128.0f, 128.0f, 128.0f, 128.0f}},
        // TWIN: two stacked pairs.
        {{272.0f, 272.0f, 368.0f, 368.0f},
         {112.0f, 158.0f, 112.0f, 158.0f}},
        // STACK: a folded 1-2-3-4 chain.
        {{270.0f, 370.0f, 370.0f, 270.0f},
         {108.0f, 108.0f, 164.0f, 164.0f}},
    };
    constexpr int serialEdges[3][2] = {{0, 1}, {1, 2}, {1, 3}};
    constexpr int parallelEdges[1][2] = {{0, 3}};
    constexpr int twinEdges[3][2] = {{0, 1}, {2, 3}, {1, 3}};
    constexpr int stackEdges[3][2] = {{0, 1}, {1, 2}, {2, 3}};
    const int(*edges[4])[2] = {serialEdges, parallelEdges, twinEdges,
                               stackEdges};
    constexpr int edgeCounts[4] = {3, 1, 3, 3};

    float opX[4] = {};
    float opY[4] = {};
    const float morphClamped = std::clamp(morph, 0.0f, 3.0f);
    const int from = std::clamp(int(std::floor(morphClamped)), 0, 3);
    const int to = std::min(from + 1, 3);
    const float blend = std::clamp(morphClamped - float(from), 0.0f, 1.0f);
    for (int i = 0; i < 4; ++i) {
        opX[i] = layouts[from].x[i] +
                 (layouts[to].x[i] - layouts[from].x[i]) * blend;
        opY[i] = layouts[from].y[i] +
                 (layouts[to].y[i] - layouts[from].y[i]) * blend;
    }
    auto drawEdges = [&](int layout, float alpha) {
        if (alpha <= 0.001f) return;
        const uint8_t a = uint8_t(std::clamp(alpha, 0.0f, 1.0f) * 255.0f);
        for (int e = 0; e < edgeCounts[layout]; ++e) {
            const int i = edges[layout][e][0];
            const int j = edges[layout][e][1];
            c.line(int(opX[i]), int(opY[i]), int(opX[j]), int(opY[j]),
                   rgba(0x2c, 0x32, 0x3b, a), 2);
        }
    };
    drawEdges(from, 1.0f - blend);
    if (to != from) drawEdges(to, blend);

    const Color opColors[4] = {kBlue, kMint, kBone, kAmber};
    for (int i = 0; i < 4; ++i) {
        hexagon(c, int(opX[i]), int(opY[i]), 22, opColors[i], 2);
        char number[8] = {};
        std::snprintf(number, sizeof(number), "%d", i + 1);
        centered(c, int(opX[i]), int(opY[i]) - 8, number, 16, opColors[i],
                 FW::Medium);
    }
    engineBadge(c, sx + 8, sy + 6, "FM", kBlue);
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
           "A / 00:00:00", bpmText(engine));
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

void drawFxPage(Canvas& c, const Engine& engine, bool drum,
                uint64_t nowMs) {
    const int fxType = std::clamp(engine.fxType(), 0, 3);
    constexpr const char* fxNames[4] = {"DELAY", "CHORUS", "DRIVE",
                                        "BITCRUSH"};
    constexpr Color fxColors[4] = {kAmber, kMint, kBone, kRed};
    header(c, drum ? "DRUM" : "SYNTH",
           std::string("FX / ") + fxNames[fxType], "A / 00:00:00",
           bpmText(engine));
    constexpr std::string_view synthTabs[4] = {"ENGINE", "ENV", "FX", "LFO"};
    constexpr std::string_view drumTabs[4] = {"KIT", "ENV", "FX", "LFO"};
    tabs(c, 2, drum ? drumTabs : synthTabs);

    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    engineBadge(c, sx + 8, sy + 6, fxNames[fxType], fxColors[fxType]);
    c.fillRect(sx + sw - 46, sy + 7, 38, 16, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + sw - 46, sy + 7, 38, 16, kRule, 2);
    c.text(sx + sw - 38, sy + 9, "T3", 12, kBone, FW::Medium);

    const int left = sx + 140;
    const int right = sx + sw - 24;
    const int mid = sy + sh / 2;
    if (fxType == 1) {
        const float rate = pActual(engine, drum, 8);
        const float depth = pActual(engine, drum, 9);
        const double scroll = double(nowMs) * 0.001 * (0.4 + rate);
        c.line(left, mid, right, mid, kRuleSoft, 1);
        constexpr Color chorusColors[3] = {kMint, kBlue, kBone};
        for (int voice = 0; voice < 3; ++voice) {
            int previousY = mid;
            for (int x = left; x <= right; x += 2) {
                const double t = double(x - left) / double(right - left);
                const double phase =
                    t * (4.0 + rate) + scroll + double(voice) * 0.8;
                const float value = std::sin(6.2831853f * float(phase));
                const int y = mid + (voice - 1) * 8 -
                              int(value * (10.0f + 24.0f * depth));
                if (x > left) c.line(x - 2, previousY, x, y,
                                     chorusColors[voice], 2);
                previousY = y;
            }
        }
    } else if (fxType == 2) {
        c.line(left, sy + sh - 20, right, sy + 20, kRuleSoft, 1);
        int previousX = left;
        int previousY = sy + sh - 20;
        for (int i = 0; i <= 32; ++i) {
            const float input = float(i) / 32.0f;
            const float gain = 1.0f + 9.0f * pActual(engine, drum, 8);
            const float shaped =
                std::tanh((input * 2.0f - 1.0f) * gain) /
                std::tanh(gain);
            const int x = left + int(input * float(right - left));
            const int y = mid - int(shaped * 42.0f);
            if (i > 0) c.line(previousX, previousY, x, y, kBone, 2);
            previousX = x;
            previousY = y;
        }
        const int scanX = left + int((nowMs / 7) % uint64_t(right - left));
        c.line(scanX, sy + 10, scanX, sy + sh - 10,
               rgba(0xed, 0xe9, 0xdc, 0x40), 1);
    } else if (fxType == 3) {
        const float bits = std::clamp(pActual(engine, drum, 8), 4.0f, 16.0f);
        const float levels = std::pow(2.0f, bits);
        const float hold = std::max(1.0f, pActual(engine, drum, 9));
        c.line(left, mid, right, mid, kRuleSoft, 1);
        for (int level = -4; level <= 4; ++level) {
            const int y = mid - level * 9;
            c.line(left, y, right, y, rgba(0x2c, 0x32, 0x3b, 0x50), 1);
        }
        const int columns = 64;
        const int stepW = std::max(2, (right - left) / columns);
        int previousY = mid;
        for (int i = 0; i < columns; ++i) {
            const double t = double(i) / double(columns) * 3.0 +
                             double(nowMs) * 0.0008 *
                                 (1.0 / double(hold) + 0.4);
            const float raw = std::sin(6.2831853f * float(t));
            const float crushed = std::round(raw * levels) / levels;
            const int x = left + i * stepW;
            const int y = mid - int(crushed * 34.0f);
            if (i > 0) {
                c.line(x, previousY, x, y, rgba(0xff, 0x5a, 0x5a, 0x60), 1);
            }
            c.line(x, y, x + stepW, y, kRed, 2);
            previousY = y;
        }
        const int scanX = left + int((nowMs / 8) % uint64_t(right - left));
        c.line(scanX, sy + 8, scanX, sy + sh - 8,
               rgba(0xff, 0x5a, 0x5a, 0x50), 1);
        c.text(left, sy + 9, "BIT / SAMPLE HOLD", 10, kFaint);
    } else {
        const float time = pActual(engine, drum, 8);
        const float feedback = pActual(engine, drum, 9);
        c.line(sx + 12, mid, sx + sw - 12, mid, kRule, 1);
        const int spacing = std::clamp(int(30.0f + time * 100.0f), 34, 92);
        const uint64_t beat = nowMs / 90;
        for (int i = 0; i < 7; ++i) {
            const int x = sx + 45 + i * spacing;
            if (x > sx + sw - 20) break;
            const float level = std::pow(0.55f + 0.35f * feedback, float(i));
            const float wobble = 0.72f + 0.28f *
                std::sin(float(beat % 1000) * 0.013f + float(i) * 0.9f);
            const int h = int((8.0f + 40.0f * level) * wobble);
            c.fillRect(x, mid - h, 5, h * 2, i == 0 ? kAmber : kDimBlue);
            c.fillCircle(x + 2, mid, 3, i == 0 ? kAmber : kBone);
        }
        const int scanX = sx + 12 + int((nowMs / 7) % uint64_t(sw - 24));
        c.line(scanX, sy + 6, scanX, sy + sh - 6,
               rgba(0xff, 0xb1, 0x5c, 0x50), 1);
    }

    constexpr std::string_view delayNames[4] = {"TIME", "FEEDBACK", "TONE",
                                                 "MIX"};
    constexpr std::string_view chorusNames[4] = {"RATE", "DEPTH", "TONE",
                                                  "MIX"};
    constexpr std::string_view driveNames[4] = {"DRIVE", "TONE", "ASYM",
                                                 "MIX"};
    constexpr std::string_view crushNames[4] = {"BITS", "RATE", "TONE",
                                                 "MIX"};
    const std::string_view* names = delayNames;
    if (fxType == 1) {
        names = chorusNames;
    } else if (fxType == 2) {
        names = driveNames;
    } else if (fxType == 3) {
        names = crushNames;
    }
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    char shown[4][24] = {};
    if (fxType == 1) {
        std::snprintf(shown[0], sizeof(shown[0]), "%.2f HZ",
                      double(pActual(engine, drum, 8)));
        std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                      int(pActual(engine, drum, 9) * 100.0f + 0.5f));
        std::snprintf(shown[2], sizeof(shown[2]), "%.0f HZ",
                      double(pActual(engine, drum, 10)));
        std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                      int(pActual(engine, drum, 11) * 100.0f + 0.5f));
    } else if (fxType == 2) {
        std::snprintf(shown[0], sizeof(shown[0]), "%d%%",
                      int(pActual(engine, drum, 8) * 100.0f + 0.5f));
        std::snprintf(shown[1], sizeof(shown[1]), "%.0f HZ",
                      double(pActual(engine, drum, 9)));
        std::snprintf(shown[2], sizeof(shown[2]), "%d%%",
                      int(pActual(engine, drum, 10) * 100.0f + 0.5f));
        std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                      int(pActual(engine, drum, 11) * 100.0f + 0.5f));
    } else if (fxType == 3) {
        std::snprintf(shown[0], sizeof(shown[0]), "%.0f BIT",
                      double(pActual(engine, drum, 8)));
        const float hold = std::max(1.0f, pActual(engine, drum, 9));
        std::snprintf(shown[1], sizeof(shown[1]), "%.1f KHZ",
                      double(float(engine.sampleRate()) / hold / 1000.0));
        std::snprintf(shown[2], sizeof(shown[2]), "%.0f HZ",
                      double(pActual(engine, drum, 10)));
        std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                      int(pActual(engine, drum, 11) * 100.0f + 0.5f));
    } else {
        formatMs(shown[0], sizeof(shown[0]),
                 pActual(engine, drum, 8) * 1000.0f);
        std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                      int(pActual(engine, drum, 9) * 100.0f + 0.5f));
        std::snprintf(shown[2], sizeof(shown[2]), "%.0f HZ",
                      double(pActual(engine, drum, 10)));
        std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                      int(pActual(engine, drum, 11) * 100.0f + 0.5f));
    }
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, drum, 2, names, colors, shownPtr);
    pageFooter(c, engine, fxNames[fxType]);
}

void drawLfoPage(Canvas& c, const Engine& engine, bool drum,
                 uint64_t nowMs) {
    header(c, drum ? "DRUM" : "SYNTH", drum ? "KIT 01" : "LFO",
           "A / 00:00:00", bpmText(engine));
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
    const float offset = float(nowMs % 4000) / 4000.0f;
    for (int i = 0; i <= samples; ++i) {
        const float u = float(i) / float(samples);
        const float phase = std::fmod(
            u * (1.0f + rate / 4.0f) + offset, 1.0f);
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
    const int markerX = sx + 8 + int(offset * float(sw - 16));
    c.line(markerX, sy + 6, markerX, sy + sh - 6,
           rgba(0xed, 0xe9, 0xdc, 0x60), 1);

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
    header(c, "DRUM", "KIT 01", "A / 00:00:00", bpmText(engine));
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

void seqParamRow(Canvas& c, const Engine& engine, int page,
                 const std::string_view names[4], const Color colors[4],
                 const char* const shown[4]) {
    const auto& seq = engine.sequencer();
    for (int i = 0; i < 4; ++i) {
        const int x = 24 + i * 148;
        c.text(x, 204, names[i], 12, colors[i]);
        c.text(x, 220, shown[i], 22, kInk, FW::Light);
        c.fillRect(x, 252, 128, 4, kRuleSoft);
        c.fillRect(x, 252,
                   int(std::clamp(seq.param(page * 4 + i), 0.0f, 1.0f) *
                       128.0f),
                   4, colors[i]);
    }
}

int seqNoteCount(const Engine& engine, bool endless) {
    const auto& seq = engine.sequencer();
    int count = 0;
    if (endless) {
        for (int i = 0; i < Sequencer::kEndlessSteps; ++i) {
            count += seq.endlessNote(i) >= 0 ? 1 : 0;
        }
    } else {
        for (int t = 0; t < Sequencer::kTracks; ++t) {
            for (int i = 0; i < Sequencer::kSteps; ++i) {
                count += seq.stepNote(t, i) >= 0 ? 1 : 0;
            }
        }
    }
    return count;
}

void drawSeqPattern(Canvas& c, const Engine& engine) {
    const auto& seq = engine.sequencer();
    header(c, "SEQ", "PATTERN",
           "EDIT " + std::to_string(seq.selectedStep() + 1) + " / PLAY " +
               std::to_string(seq.currentStep() + 1),
           bpmText(engine));
    constexpr std::string_view tabNames[4] = {"PATTERN", "ENDLESS", "ARP",
                                              "TOMBO"};
    tabs(c, 0, tabNames);
    constexpr Color trackColors[4] = {kBlue, kMint, kBone, kAmber};
    const int armed = engine.armedTrack();
    const int current = seq.currentStep();
    for (int t = 0; t < Sequencer::kTracks; ++t) {
        const int y = 84 + t * 28;
        char label[8] = {};
        std::snprintf(label, sizeof(label), "%d", t + 1);
        c.text(20, y + 5, label, 13,
               t == armed ? trackColors[t] : kFaint,
               t == armed ? FW::Medium : FW::Regular);
        for (int step = 0; step < Sequencer::kSteps; ++step) {
            const int x = 38 + step * 36;
            const int note = seq.stepNote(t, step);
            const bool selected = step == seq.selectedStep();
            const bool playing = seq.enabled() && step == current;
            Color fill = note >= 0 ? rgba(0x16, 0x22, 0x28)
                                  : rgba(0x0b, 0x0e, 0x12);
            if (playing) fill = rgba(0x1c, 0x2a, 0x31);
            c.fillRect(x, y, 32, 24, fill);
            c.strokeRect(x, y, 32, 24,
                         selected ? kInk
                                  : note >= 0 ? trackColors[t] : kRuleSoft,
                         selected ? 2 : 1);
            if (note >= 0) {
                const std::string name = noteName(note);
                centered(c, x + 16, y + 5, name, 10, trackColors[t],
                         FW::Medium);
            }
            if (step % 4 == 0) {
                c.fillRect(x, y + 25, 32, 2, kRuleSoft);
            }
        }
    }

    c.text(24, 69, "TAP STEP / AGAIN CLEARS / SHIFT 9-16", 9, kDim);

    constexpr std::string_view names[4] = {"VELOCITY", "GATE", "SWING", "BPM"};
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%d%%",
                  int((0.1f + 0.9f * seq.param(0)) * 100.0f + 0.5f));
    std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                  int((0.05f + 0.95f * seq.param(1)) * 100.0f + 0.5f));
    std::snprintf(shown[2], sizeof(shown[2]), "%d%%",
                  int(seq.param(2) * 60.0f + 0.5f));
    std::snprintf(shown[3], sizeof(shown[3]), "%.0f",
                  double(seq.bpm()));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    seqParamRow(c, engine, 0, names, colors, shownPtr);

    c.line(0, 274, kW, 274, kRuleSoft, 2);
    char step[24] = {};
    std::snprintf(step, sizeof(step), "%d / 16",
                  seq.selectedStep() + 1);
    smallFooter(c, kBlue, 16, "STEP", step);
    char track[16] = {};
    std::snprintf(track, sizeof(track), "TRK %d", armed + 1);
    smallFooter(c, kMint, 184, "EDIT", track);
    char notes[16] = {};
    std::snprintf(notes, sizeof(notes), "%d", seqNoteCount(engine, false));
    smallFooter(c, kBone, 352, "NOTES", notes);
    smallFooter(c, kAmber, 520, "PATTERN", "16");
}

void drawSeqEndless(Canvas& c, const Engine& engine) {
    const auto& seq = engine.sequencer();
    header(c, "SEQ", "ENDLESS",
           "EDIT " + std::to_string(seq.endlessSelectedStep() + 1) +
               " / PLAY " + std::to_string(seq.currentStep() + 1),
           bpmText(engine));
    constexpr std::string_view tabNames[4] = {"PATTERN", "ENDLESS", "ARP",
                                              "TOMBO"};
    tabs(c, 1, tabNames);
    c.text(24, 69, "TAP NOTE / AGAIN CLEARS / SHIFT+1 CLEARS LOOP", 9,
           kDim);
    const int current = seq.currentStep();
    const int selected = seq.endlessSelectedStep();
    for (int step = 0; step < Sequencer::kEndlessSteps; ++step) {
        const int col = step % 16;
        const int row = step / 16;
        const int x = 24 + col * 36;
        const int y = 84 + row * 30;
        const int note = seq.endlessNote(step);
        const bool playing = seq.enabled() && step == current;
        const bool isSelected = step == selected;
        c.fillRect(x, y, 32, 26,
                   playing ? rgba(0x1c, 0x2a, 0x31)
                           : note >= 0 ? rgba(0x14, 0x20, 0x26)
                                       : rgba(0x0b, 0x0e, 0x12));
        c.strokeRect(x, y, 32, 26,
                     isSelected ? kInk
                                : seq.recording() ? kRed
                                                  : note >= 0 ? kMint
                                                              : kRuleSoft,
                     isSelected ? 2 : 1);
        if (note >= 0) {
            centered(c, x + 16, y + 6, noteName(note), 10, kMint,
                     FW::Medium);
        }
    }

    constexpr std::string_view names[4] = {"VELOCITY", "GATE", "BARS", "BPM"};
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%d%%",
                  int((0.1f + 0.9f * seq.param(4)) * 100.0f + 0.5f));
    std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                  int((0.05f + 0.95f * seq.param(5)) * 100.0f + 0.5f));
    std::snprintf(shown[2], sizeof(shown[2]), "%d", seq.bars());
    std::snprintf(shown[3], sizeof(shown[3]), "%.0f",
                  double(seq.bpm()));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    seqParamRow(c, engine, 1, names, colors, shownPtr);

    c.line(0, 274, kW, 274, kRuleSoft, 2);
    char bar[16] = {};
    std::snprintf(bar, sizeof(bar), "%d / %d",
                  current / 16 + 1, seq.bars());
    smallFooter(c, kBlue, 16, "BAR", bar);
    smallFooter(c, seq.recording() ? kRed : kFaint, 184, "REC",
                seq.recording() ? "ON" : "OFF");
    char notes[16] = {};
    std::snprintf(notes, sizeof(notes), "%d / 64",
                  seqNoteCount(engine, true));
    smallFooter(c, kBone, 352, "NOTES", notes);
    smallFooter(c, kAmber, 520, "LENGTH", "4 BAR");
}

void drawSeqArp(Canvas& c, const Engine& engine) {
    const auto& seq = engine.sequencer();
    header(c, "SEQ", "ARPEGGIO", "HELD " + std::to_string(seq.heldCount()),
           bpmText(engine));
    constexpr std::string_view tabNames[4] = {"PATTERN", "ENDLESS", "ARP",
                                              "TOMBO"};
    tabs(c, 2, tabNames);

    c.fillRect(24, 82, kW - 48, 110, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(24, 82, kW - 48, 110, kRuleSoft, 2);
    const int held = seq.heldCount();
    if (held == 0) {
        c.text(40, 112, "HOLD KEYS TO ARPEGGIATE", 16, kDim, FW::Medium);
        c.text(40, 138, "HOLD KEYS — THE CLOCK RUNS FREE", 12, kFaint);
    } else {
        for (int i = 0; i < held; ++i) {
            const int x = 44 + i * 64;
            c.fillCircle(x + 20, 116, 18, rgba(0x16, 0x22, 0x28));
            c.strokeCircle(x + 20, 116, 18, kMint, 2);
            centered(c, x + 20, 108, noteName(seq.heldNote(i)), 12, kInk,
                     FW::Medium);
        }
    }
    const int current = seq.currentStep();
    for (int i = 0; i < 16; ++i) {
        const int x = 44 + i * 34;
        const bool on = i == current;
        c.fillCircle(x, 174, on ? 4 : 2, on ? kAmber : kFaint);
    }
    constexpr const char* modeNames[4] = {"UP", "DOWN", "UPDOWN",
                                          "RANDOM"};
    const int mode = std::clamp(int(std::lround(seq.param(9) * 3.0f)), 0, 3);
    c.text(40, 190, "MODE", 10, kDim);
    c.text(90, 190, modeNames[mode], 12, kBone, FW::Medium);
    const int octaves =
        std::clamp(1 + int(std::lround(seq.param(10) * 3.0f)), 1, 4);
    char oct[16] = {};
    std::snprintf(oct, sizeof(oct), "%d OCT", octaves);
    c.text(500, 190, oct, 12, kAmber, FW::Medium);

    constexpr std::string_view names[4] = {"RATE", "MODE", "OCTAVES", "GATE"};
    constexpr const char* rateNames[4] = {"1/32", "1/16", "1/8", "1/4"};
    const int rate =
        std::clamp(int(std::lround(seq.param(8) * 3.0f)), 0, 3);
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%s", rateNames[rate]);
    std::snprintf(shown[1], sizeof(shown[1]), "%s", modeNames[mode]);
    std::snprintf(shown[2], sizeof(shown[2]), "%d", octaves);
    std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                  int((0.05f + 0.95f * seq.param(11)) * 100.0f + 0.5f));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    seqParamRow(c, engine, 2, names, colors, shownPtr);

    c.line(0, 274, kW, 274, kRuleSoft, 2);
    char heldText[16] = {};
    std::snprintf(heldText, sizeof(heldText), "%d", held);
    smallFooter(c, kBlue, 16, "HELD", heldText);
    smallFooter(c, kMint, 184, "RATE", rateNames[rate]);
    smallFooter(c, kBone, 352, "MODE", modeNames[mode]);
    char octaveText[16] = {};
    std::snprintf(octaveText, sizeof(octaveText), "%d", octaves);
    smallFooter(c, kAmber, 520, "OCTAVES", octaveText);
}

void drawSeqTombola(Canvas& c, const Engine& engine) {
    const auto& seq = engine.sequencer();
    header(c, "SEQ", "TOMBO", "HELD " + std::to_string(seq.heldCount()),
           bpmText(engine));
    constexpr std::string_view tabNames[4] = {"PATTERN", "ENDLESS", "ARP",
                                              "TOMBO"};
    tabs(c, 3, tabNames);

    c.fillRect(24, 82, kW - 48, 84, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(24, 82, kW - 48, 84, kRuleSoft, 2);
    const float density = 0.05f + 0.95f * seq.param(13);
    const int current = seq.currentStep();
    uint32_t seed = 0x9e3779b9u;
    for (int i = 0; i < 64; ++i) {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        const float roll = float(seed & 0xffffu) / 65535.0f;
        const int col = i % 16;
        const int row = i / 16;
        const int x = 44 + col * 36;
        const int y = 94 + row * 18;
        const bool active = roll < density;
        const bool playing = i == current;
        c.fillCircle(x, y, playing ? 4 : active ? 3 : 1,
                     playing ? kAmber : active ? kMint : kFaint);
    }
    c.text(40, 192, "HELD NOTES FEED THE DICE", 11, kDim);

    constexpr std::string_view names[4] = {"RATE", "DENSITY", "OCTAVES", "GATE"};
    constexpr const char* rateNames[4] = {"1/32", "1/16", "1/8", "1/4"};
    const int rate =
        std::clamp(int(std::lround(seq.param(12) * 3.0f)), 0, 3);
    const int octaves =
        std::clamp(1 + int(std::lround(seq.param(14) * 3.0f)), 1, 4);
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%s", rateNames[rate]);
    std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                  int(density * 100.0f + 0.5f));
    std::snprintf(shown[2], sizeof(shown[2]), "%d", octaves);
    std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                  int((0.05f + 0.95f * seq.param(15)) * 100.0f + 0.5f));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    seqParamRow(c, engine, 3, names, colors, shownPtr);

    c.line(0, 274, kW, 274, kRuleSoft, 2);
    char heldText[16] = {};
    std::snprintf(heldText, sizeof(heldText), "%d", seq.heldCount());
    smallFooter(c, kBlue, 16, "HELD", heldText);
    smallFooter(c, kMint, 184, "RATE", rateNames[rate]);
    char densityText[16] = {};
    std::snprintf(densityText, sizeof(densityText), "%d%%",
                  int(density * 100.0f + 0.5f));
    smallFooter(c, kBone, 352, "DENSITY", densityText);
    char octaveText[16] = {};
    std::snprintf(octaveText, sizeof(octaveText), "%d", octaves);
    smallFooter(c, kAmber, 520, "OCTAVES", octaveText);
}

void drawPulsePage(Canvas& c, const Engine& engine, float morph,
                   uint64_t nowMs) {
    (void)morph;
    header(c, "SYNTH", "PULSE", "A / 00:00:00", bpmText(engine));
    constexpr std::string_view tabNames[4] = {"ENGINE", "ENV", "FX", "LFO"};
    tabs(c, 0, tabNames);
    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);

    engineBadge(c, sx + 8, sy + 6, "PULSE", kBlue);
    c.fillRect(sx + sw - 46, sy + 7, 38, 16, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + sw - 46, sy + 7, 38, 16, kRule, 2);
    c.text(sx + sw - 38, sy + 9, "T1", 12, kBone, FW::Medium);

    const float width = engine.actual(0);
    const float sub = engine.actual(2);
    const int center = sy + 62;
    const int left = sx + 140;
    const int right = sx + sw - 24;
    c.line(left, center, right, center, kRuleSoft, 1);
    int previousY = center;
    const double scroll = double(nowMs) * 0.0007;
    for (int x = left; x <= right; x += 2) {
        const double t = double(x - left) / double(right - left) * 3.0 +
                         scroll;
        const double frac = t - std::floor(t);
        const float value = frac < double(width) ? 1.0f : -1.0f;
        const int y = center - int(value * 34.0f);
        if (x > left) c.line(x - 2, previousY, x, y, kBlue, 2);
        previousY = y;
    }
    if (sub > 0.01f) {
        int subPrev = center + 34;
        for (int x = left; x <= right; x += 2) {
            const double t = double(x - left) / double(right - left) * 1.5;
            const float value =
                (t - std::floor(t)) < 0.5 ? 1.0f : -1.0f;
            const int y = center + 34 - int(value * 10.0f * sub);
            if (x > left) c.line(x - 2, subPrev, x, y, kMint, 2);
            subPrev = y;
        }
    }
    char widthText[16] = {};
    std::snprintf(widthText, sizeof(widthText), "WIDTH %d%%",
                  int(width * 100.0f + 0.5f));
    c.text(right - 100, sy + sh - 18, widthText, 10, kBlue);
    c.text(left, sy + 9, "PULSE / SUB", 10, kFaint);

    constexpr std::string_view names[4] = {"WIDTH", "DETUNE", "SUB", "TONE"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%d%%",
                  int(engine.actual(0) * 100.0f + 0.5f));
    std::snprintf(shown[1], sizeof(shown[1]), "%+.0f CT",
                  double(engine.actual(1) * 100.0f));
    std::snprintf(shown[2], sizeof(shown[2]), "%d%%",
                  int(engine.actual(2) * 100.0f + 0.5f));
    std::snprintf(shown[3], sizeof(shown[3]), "%.0f HZ",
                  double(engine.actual(3)));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, false, 0, names, colors, shownPtr);
    pageFooter(c, engine, "PULSE");
}

void drawStringPage(Canvas& c, const Engine& engine, float morph,
                    uint64_t nowMs) {
    (void)morph;
    header(c, "SYNTH", "STRING", "A / 00:00:00", bpmText(engine));
    constexpr std::string_view tabNames[4] = {"ENGINE", "ENV", "FX", "LFO"};
    tabs(c, 0, tabNames);
    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);

    engineBadge(c, sx + 8, sy + 6, "STRING", kMint);
    c.fillRect(sx + sw - 46, sy + 7, 38, 16, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + sw - 46, sy + 7, 38, 16, kRule, 2);
    c.text(sx + sw - 38, sy + 9, "T1", 12, kBone, FW::Medium);

    const int left = sx + 140;
    const int right = sx + sw - 24;
    const int center = sy + 66;
    c.line(left, center, right, center, kRuleSoft, 1);
    int previousY = center;
    const double phase = double(nowMs) * 0.004;
    const double pulse = 0.45 + 0.55 *
        std::abs(std::sin(phase * 0.7));
    for (int x = left; x <= right; x += 2) {
        const double t = double(x - left) / double(right - left);
        const double envelope = std::exp(-1.8 * t);
        const double value =
            std::sin(t * 26.0 * 3.141592653589793 - phase * 2.0) *
            envelope * pulse;
        const int y = center - int(value * 40.0);
        if (x > left) c.line(x - 2, previousY, x, y, kMint, 2);
        previousY = y;
    }
    const int beadX = left + int((0.5 + 0.5 * std::sin(phase)) *
                                 double(right - left));
    c.fillCircle(beadX, center - 2, 3, kBone);
    c.line(left, sy + 34, left, sy + 92, kBone, 2);
    c.line(right, sy + 34, right, sy + 92, kBone, 2);
    char decayText[16] = {};
    std::snprintf(decayText, sizeof(decayText), "DECAY %.1f S",
                  double(engine.actual(3)));
    c.text(right - 100, sy + sh - 18, decayText, 10, kMint);
    c.text(left, sy + 9, "PLUCK / DELAY", 10, kFaint);

    constexpr std::string_view names[4] = {"DAMP", "BRIGHT", "DETUNE",
                                           "DECAY"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%d%%",
                  int(engine.actual(0) * 100.0f + 0.5f));
    std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                  int(engine.actual(1) * 100.0f + 0.5f));
    std::snprintf(shown[2], sizeof(shown[2]), "%+.0f CT",
                  double(engine.actual(2) * 100.0f));
    std::snprintf(shown[3], sizeof(shown[3]), "%.1f S",
                  double(engine.actual(3)));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, false, 0, names, colors, shownPtr);
    pageFooter(c, engine, "STRING");
}

void drawWavePage(Canvas& c, const Engine& engine, float morph,
                  uint64_t nowMs) {
    (void)morph;
    header(c, "SYNTH", "WAVE", "A / 00:00:00", bpmText(engine));
    constexpr std::string_view tabNames[4] = {"ENGINE", "ENV", "FX", "LFO"};
    tabs(c, 0, tabNames);
    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    engineBadge(c, sx + 8, sy + 6, "WAVE", kBlue);
    c.fillRect(sx + sw - 46, sy + 7, 38, 16, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + sw - 46, sy + 7, 38, 16, kRule, 2);
    c.text(sx + sw - 38, sy + 9, "T1", 12, kBone, FW::Medium);

    const int left = sx + 140;
    const int right = sx + sw - 24;
    const int center = sy + 62;
    c.line(left, center, right, center, kRuleSoft, 1);
    const float shape = engine.actual(0);
    const float sub = engine.actual(2);
    const double scroll = double(nowMs) * 0.0011;
    int previousY = center;
    for (int x = left; x <= right; x += 2) {
        const double t = double(x - left) / double(right - left) * 3.0 +
                         scroll;
        const float frac = float(t - std::floor(t));
        const float sine = std::sin(6.2831853f * frac);
        const float triangle = 1.0f - 4.0f * std::abs(frac - 0.5f);
        const float saw = 2.0f * frac - 1.0f;
        const float square = frac < 0.5f ? 1.0f : -1.0f;
        const float position = shape * 3.0f;
        float value = 0.0f;
        if (position < 1.0f) {
            value = sine + (triangle - sine) * position;
        } else if (position < 2.0f) {
            value = triangle + (saw - triangle) * (position - 1.0f);
        } else {
            value = saw + (square - saw) * (position - 2.0f);
        }
        const int y = center - int(value * 34.0f);
        if (x > left) c.line(x - 2, previousY, x, y, kBlue, 2);
        previousY = y;
    }
    if (sub > 0.01f) {
        int subPrev = center + 36;
        for (int x = left; x <= right; x += 2) {
            const double t = double(x - left) / double(right - left) * 1.5 +
                             scroll * 0.5;
            const float value =
                (t - std::floor(t)) < 0.5 ? 1.0f : -1.0f;
            const int y = center + 36 - int(value * 9.0f * sub);
            if (x > left) c.line(x - 2, subPrev, x, y, kMint, 1);
            subPrev = y;
        }
    }
    c.text(left, sy + 9, "MORPH / SUB", 10, kFaint);

    constexpr std::string_view names[4] = {"SHAPE", "DETUNE", "SUB", "TONE"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%d%%",
                  int(engine.actual(0) * 100.0f + 0.5f));
    std::snprintf(shown[1], sizeof(shown[1]), "%+.0f CT",
                  double(engine.actual(1) * 100.0f));
    std::snprintf(shown[2], sizeof(shown[2]), "%d%%",
                  int(engine.actual(2) * 100.0f + 0.5f));
    std::snprintf(shown[3], sizeof(shown[3]), "%.0f HZ",
                  double(engine.actual(3)));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, false, 0, names, colors, shownPtr);
    pageFooter(c, engine, "WAVE");
}

void drawClusterPage(Canvas& c, const Engine& engine, float morph,
                     uint64_t nowMs) {
    (void)morph;
    header(c, "SYNTH", "CLUSTER", "A / 00:00:00", bpmText(engine));
    constexpr std::string_view tabNames[4] = {"ENGINE", "ENV", "FX", "LFO"};
    tabs(c, 0, tabNames);
    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    engineBadge(c, sx + 8, sy + 6, "CLUSTER", kMint);
    c.fillRect(sx + sw - 46, sy + 7, 38, 16, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + sw - 46, sy + 7, 38, 16, kRule, 2);
    c.text(sx + sw - 38, sy + 9, "T1", 12, kBone, FW::Medium);

    const int left = sx + 140;
    const int right = sx + sw - 24;
    const int center = sy + 62;
    const float spread = engine.actual(0);
    const float fifth = engine.actual(1);
    const float oct = engine.actual(3);
    constexpr Color clusterColors[4] = {kBlue, kMint, kBone, kAmber};
    const float gains[4] = {0.8f, 0.8f, 0.35f + 0.5f * fifth,
                            0.2f + 0.6f * oct};
    for (int voice = 0; voice < 4; ++voice) {
        const double detune = (voice == 0 ? -1.0 : voice == 1 ? 1.0 : 0.0) *
                              double(spread) * 0.12;
        const double scroll = double(nowMs) * 0.0008 * (1.0 + voice * 0.3);
        int previousY = center;
        for (int x = left; x <= right; x += 2) {
            const double t = double(x - left) / double(right - left) *
                                 (2.6 + double(voice == 3) * 0.8) +
                             detune + scroll;
            const float frac = float(t - std::floor(t));
            const float value = 2.0f * frac - 1.0f;
            const int y = center + (voice - 1) * 5 -
                          int(value * 26.0f * gains[voice]);
            if (x > left) c.line(x - 2, previousY, x, y,
                                 rgba(redOf(clusterColors[voice]),
                                      greenOf(clusterColors[voice]),
                                      blueOf(clusterColors[voice]), 0x90),
                                 1);
            previousY = y;
        }
    }
    c.text(left, sy + 9, "UNISON / FIFTH / OCT", 10, kFaint);

    constexpr std::string_view names[4] = {"SPREAD", "FIFTH", "TONE", "OCT"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%d%%",
                  int(engine.actual(0) * 100.0f + 0.5f));
    std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                  int(engine.actual(1) * 100.0f + 0.5f));
    std::snprintf(shown[2], sizeof(shown[2]), "%.0f HZ",
                  double(engine.actual(2)));
    std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                  int(engine.actual(3) * 100.0f + 0.5f));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, false, 0, names, colors, shownPtr);
    pageFooter(c, engine, "CLUSTER");
}

void drawVaPage(Canvas& c, const Engine& engine, float morph,
                uint64_t nowMs) {
    (void)morph;
    header(c, "SYNTH", "VOLT", "A / 00:00:00", bpmText(engine));
    constexpr std::string_view tabNames[4] = {"ENGINE", "ENV", "FX", "LFO"};
    tabs(c, 0, tabNames);
    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    engineBadge(c, sx + 8, sy + 6, "VOLT", kAmber);
    c.fillRect(sx + sw - 46, sy + 7, 38, 16, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + sw - 46, sy + 7, 38, 16, kRule, 2);
    c.text(sx + sw - 38, sy + 9, "T1", 12, kBone, FW::Medium);

    const int left = sx + 140;
    const int waveRight = sx + 360;
    const int filterLeft = sx + 384;
    const int right = sx + sw - 24;
    const int center = sy + 54;
    c.line(sx + 372, sy + 12, sx + 372, sy + sh - 12, kRuleSoft, 1);
    c.line(left, center, waveRight, center, kRuleSoft, 1);

    const float shape = engine.actual(0);
    const float detune = engine.actual(1);
    const float cutoff = engine.actual(2);
    const float res = engine.actual(3);
    constexpr Color voiceColors[3] = {kBlue, kMint, kBone};
    const double scroll = double(nowMs) * 0.0011;
    for (int voice = 0; voice < 3; ++voice) {
        const double offset = (voice == 0 ? -1.0 : voice == 1 ? 1.0 : 0.0) *
                              double(detune) * 0.16;
        int previousY = center + (voice - 1) * 5;
        for (int x = left; x <= waveRight; x += 2) {
            const double t = double(x - left) / double(waveRight - left) *
                                 3.0 + scroll + offset;
            const float frac = float(t - std::floor(t));
            const float saw = 2.0f * frac - 1.0f;
            const float width = 0.48f - 0.40f * shape;
            const float pulse = frac < width ? 1.0f : -1.0f;
            const float value = saw + (pulse - saw) * shape;
            const int y = center + (voice - 1) * 5 -
                          int(value * (18.0f + 10.0f * std::abs(detune) * 2.0f));
            if (x > left) {
                c.line(x - 2, previousY, x, y, voiceColors[voice], 2);
            }
            previousY = y;
        }
    }
    c.text(left, sy + 9, "UNISON / RING / SUB", 10, kFaint);

    const int baseY = sy + sh - 22;
    const int topY = sy + 26;
    c.line(filterLeft, baseY, right, baseY, kRuleSoft, 1);
    int previousX = filterLeft;
    int previousY = baseY;
    const float q = 0.55f + 4.5f * res;
    for (int x = filterLeft; x <= right; x += 2) {
        const float t = float(x - filterLeft) / float(right - filterLeft);
        const float freq = 40.0f * std::pow(450.0f, t);
        const float ratio = freq / std::max(30.0f, cutoff);
        const float denom = std::sqrt(
            std::pow(1.0f - ratio * ratio, 2.0f) +
            std::pow(ratio / q, 2.0f));
        const float mag = 1.0f / std::max(0.0001f, denom);
        const float db = 20.0f * std::log10(std::max(0.0001f, mag));
        const float norm = std::clamp((db + 36.0f) / 48.0f, 0.0f, 1.0f);
        const int y = baseY - int(norm * float(baseY - topY));
        if (x > filterLeft) c.line(previousX, previousY, x, y, kAmber, 2);
        previousX = x;
        previousY = y;
    }
    const float cutT = std::clamp(
        std::log(std::max(30.0f, cutoff) / 40.0f) / std::log(450.0f),
        0.0f, 1.0f);
    const int cutX = filterLeft + int(cutT * float(right - filterLeft));
    c.line(cutX, sy + 14, cutX, baseY + 4, rgba(0xff, 0xb1, 0x5c, 0x80), 1);
    c.text(filterLeft, sy + 9, "24 DB SVF", 10, kFaint);

    constexpr std::string_view names[4] = {"SHAPE", "DETUNE", "CUTOFF",
                                           "RES"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%d%%",
                  int(shape * 100.0f + 0.5f));
    std::snprintf(shown[1], sizeof(shown[1]), "%+.0f CT",
                  double(detune * 100.0f));
    std::snprintf(shown[2], sizeof(shown[2]), "%.0f HZ", double(cutoff));
    std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                  int(res * 100.0f + 0.5f));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, false, 0, names, colors, shownPtr);
    pageFooter(c, engine, "VOLT");
}

void drawNoisePage(Canvas& c, const Engine& engine, float morph,
                   uint64_t nowMs) {
    (void)morph;
    header(c, "SYNTH", "NOISE", "A / 00:00:00", bpmText(engine));
    constexpr std::string_view tabNames[4] = {"ENGINE", "ENV", "FX", "LFO"};
    tabs(c, 0, tabNames);
    const int sx = 24;
    const int sy = 78;
    const int sw = kW - 48;
    const int sh = 116;
    c.fillRect(sx, sy, sw, sh, rgba(0x08, 0x0b, 0x0f));
    c.strokeRect(sx, sy, sw, sh, kRuleSoft, 2);
    engineBadge(c, sx + 8, sy + 6, "NOISE", kBone);
    c.fillRect(sx + sw - 46, sy + 7, 38, 16, rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + sw - 46, sy + 7, 38, 16, kRule, 2);
    c.text(sx + sw - 38, sy + 9, "T1", 12, kBone, FW::Medium);

    const int left = sx + 140;
    const int right = sx + sw - 24;
    const int center = sy + 62;
    const float color = engine.actual(0);
    const float crackle = engine.actual(1);
    c.line(left, center, right, center, kRuleSoft, 1);
    int previousY = center;
    uint32_t seed = uint32_t(nowMs / 11) ^ 0x9e3779b9u;
    for (int x = left; x <= right; x += 2) {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        const float white = float(int32_t(seed)) / 2147483648.0f;
        const float smooth =
            std::sin(float(x - left) * (0.018f + 0.05f * color) +
                     float(nowMs) * 0.002f);
        const float value = white * (0.35f + 0.65f * crackle) +
                            smooth * (0.15f + 0.5f * (1.0f - color));
        const int y = center - int(value * 32.0f);
        if (x > left) c.line(x - 2, previousY, x, y, kBone, 1);
        previousY = y;
    }

    constexpr std::string_view names[4] = {"COLOR", "CRACKLE", "TONE",
                                           "LEVEL"};
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    char shown[4][24] = {};
    std::snprintf(shown[0], sizeof(shown[0]), "%d%%",
                  int(engine.actual(0) * 100.0f + 0.5f));
    std::snprintf(shown[1], sizeof(shown[1]), "%d%%",
                  int(engine.actual(1) * 100.0f + 0.5f));
    std::snprintf(shown[2], sizeof(shown[2]), "%.0f HZ",
                  double(engine.actual(2)));
    std::snprintf(shown[3], sizeof(shown[3]), "%d%%",
                  int(engine.actual(3) * 100.0f + 0.5f));
    const char* shownPtr[4] = {shown[0], shown[1], shown[2], shown[3]};
    paramRow(c, engine, false, 0, names, colors, shownPtr);
    pageFooter(c, engine, "NOISE");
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
        case Mode::Seq:
            drawSeq(canvas, engine, nowMs);
            break;
        case Mode::Synth:
        default:
            drawSynth(canvas, engine, nowMs);
            break;
    }
    const auto& seq = engine.sequencer();
    drawArpChip(canvas, seq.enabled() && seq.type() == SeqType::Arp);
}

void Screen::drawSynth(Canvas& c, const Engine& engine,
                       uint64_t nowMs) const {
    c.clear(kBg);
    if (engine.synthEngine() == int(SynthEngine::Fm)) {
        const float target = std::clamp(engine.actual(2), 0.0f, 3.0f);
        if (!m_fmMorphInit || nowMs < m_fmMorphMs) {
            m_fmMorph = target;
            m_fmMorphMs = nowMs;
            m_fmMorphInit = true;
        } else {
            const float dt =
                std::min(0.25f, float(nowMs - m_fmMorphMs) / 1000.0f);
            m_fmMorphMs = nowMs;
            if (dt >= 0.25f) {
                m_fmMorph = target;
            } else {
                const float alpha = 1.0f - std::exp(-dt / 0.14f);
                m_fmMorph += (target - m_fmMorph) * alpha;
                if (std::abs(target - m_fmMorph) < 0.001f) {
                    m_fmMorph = target;
                }
            }
        }
    }
    switch (m_page) {
        case SynthPage::Env:
            drawEnvPage(c, engine, false);
            break;
        case SynthPage::Fx:
            drawFxPage(c, engine, false, nowMs);
            break;
        case SynthPage::Lfo:
            drawLfoPage(c, engine, false, nowMs);
            break;
        case SynthPage::Fm:
        default:
            switch (SynthEngine(engine.synthEngine())) {
                case SynthEngine::Pulse:
                    drawPulsePage(c, engine, m_fmMorph, nowMs);
                    break;
                case SynthEngine::String:
                    drawStringPage(c, engine, m_fmMorph, nowMs);
                    break;
                case SynthEngine::Wave:
                    drawWavePage(c, engine, m_fmMorph, nowMs);
                    break;
                case SynthEngine::Cluster:
                    drawClusterPage(c, engine, m_fmMorph, nowMs);
                    break;
                case SynthEngine::Noise:
                    drawNoisePage(c, engine, m_fmMorph, nowMs);
                    break;
                case SynthEngine::Va:
                    drawVaPage(c, engine, m_fmMorph, nowMs);
                    break;
                case SynthEngine::Fm:
                default:
                    drawFmPage(c, engine, m_fmMorph);
                    break;
            }
            break;
    }
}

void Screen::drawTape(Canvas& c, const Engine& engine, uint64_t nowMs) const {
    (void)nowMs;
    c.clear(kBg);
    header(c, "TAPE", "PROJECT / TAP", "A / 00:00:00", bpmText(engine));
    constexpr std::string_view tabNames[4] = {"TRK 1", "TRK 2", "TRK 3",
                                              "TRK 4"};
    tabs(c, engine.armedTrack(), tabNames);
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};

    const int sx = 24;
    const int sw = kW - 48;
    const int cassetteY = 72;
    const int cassetteH = 66;
    const Color tapeAccent =
        engine.recording() ? kRed : engine.playing() ? kMint : kDim;
    c.fillRect(sx, cassetteY, sw, cassetteH, rgba(0x0a, 0x0d, 0x11));
    c.strokeRect(sx, cassetteY, sw, cassetteH, kRule, 2);
    c.fillRect(sx + 12, cassetteY + 8, sw - 24, cassetteH - 16,
               rgba(0x0d, 0x11, 0x16));
    c.strokeRect(sx + 12, cassetteY + 8, sw - 24, cassetteH - 16,
                 kRuleSoft, 1);

    const int leftCx = sx + 116;
    const int rightCx = sx + sw - 116;
    const int reelCy = cassetteY + cassetteH / 2 + 3;
    const int reelR = 22;
    c.line(leftCx + 10, reelCy - reelR, rightCx - 10, reelCy - reelR,
           rgba(0x2c, 0x32, 0x3b, 0x80), 1);
    c.line(leftCx + 10, reelCy + reelR, rightCx - 10, reelCy + reelR,
           rgba(0x2c, 0x32, 0x3b, 0x80), 1);
    const double reelAngle =
        double(engine.tapePosition()) / std::max(1.0, engine.sampleRate()) *
        2.6;
    auto drawReel = [&](int cx, double angle, Color color) {
        c.strokeCircle(cx, reelCy, reelR, color, 2);
        c.strokeCircle(cx, reelCy, reelR - 5, kRule, 1);
        c.fillCircle(cx, reelCy, 8, rgba(0x11, 0x16, 0x1c));
        c.strokeCircle(cx, reelCy, 8, color, 1);
        for (int i = 0; i < 3; ++i) {
            const double a = angle + double(i) * 2.09439510239;
            c.line(cx + int(std::cos(a) * 8.0),
                   reelCy + int(std::sin(a) * 8.0),
                   cx + int(std::cos(a) * double(reelR - 5)),
                   reelCy + int(std::sin(a) * double(reelR - 5)), color, 2);
        }
    };
    drawReel(leftCx, reelAngle, tapeAccent);
    drawReel(rightCx, reelAngle, tapeAccent);
    c.line(leftCx + reelR + 8, reelCy, sx + sw / 2 - 54, reelCy, kRuleSoft,
           1);
    c.line(sx + sw / 2 + 54, reelCy, rightCx - reelR - 8, reelCy,
           kRuleSoft, 1);
    c.text(sx + sw / 2 - 52, cassetteY + 8, "NOP-72", 12, kDim);
    std::string mixStatus;
    for (int t = 0; t < Engine::kTracks; ++t) {
        if (engine.trackSolo(t)) {
            mixStatus = "SOLO T" + std::to_string(t + 1);
            break;
        }
    }
    if (mixStatus.empty()) {
        for (int t = 0; t < Engine::kTracks; ++t) {
            if (engine.trackMute(t)) {
                mixStatus = "MUTE T" + std::to_string(t + 1);
                break;
            }
        }
    }
    if (mixStatus.empty()) {
        c.text(sx + sw / 2 - 17, cassetteY + cassetteH - 19, "TAPE", 9,
               kFaint);
    } else {
        c.text(sx + sw / 2 - c.textWidth(mixStatus, 9) / 2,
               cassetteY + cassetteH - 19, mixStatus, 9, kAmber);
    }
    char cassetteStatus[24] = {};
    std::snprintf(cassetteStatus, sizeof(cassetteStatus), "%s",
                  engine.recording() ? "REC" : engine.playing() ? "PLAY"
                                                               : "STOP");
    c.text(sx + 20, cassetteY + 8, cassetteStatus, 11, tapeAccent,
           FW::Medium);
    char cassettePos[24] = {};
    formatTime(cassettePos, sizeof(cassettePos),
               double(engine.tapePosition()) / engine.sampleRate());
    c.text(sx + sw - 20 - c.textWidth(cassettePos, 12),
           cassetteY + 8, cassettePos, 12, kBone);

    const int laneTop = 148;
    const int laneH = 22;
    const int gap = 3;
    int64_t maxUsed = 0;
    for (int t = 0; t < Engine::kTracks; ++t) {
        maxUsed = std::max(maxUsed, engine.tapeUsedLength(t));
    }
    const double displayFrames =
        std::max(48000.0 * 10.0, double(maxUsed) + 48000.0);
    for (int t = 0; t < Engine::kTracks; ++t) {
        const int y = laneTop + t * (laneH + gap);
        const bool audible = engine.trackAudible(t);
        const Color color = audible ? colors[t] : kFaint;
        c.fillRect(sx, y, sw, laneH, rgba(0x0a, 0x0d, 0x11));
        c.strokeRect(sx, y, sw, laneH,
                     t == engine.armedTrack() ? colors[t] : kRuleSoft, 1);
        c.text(sx + 8, y + 3, (t == 0 ? "T1" : t == 1 ? "T2" : t == 2 ? "T3"
                                                                     : "T4"),
               11, color, FW::Medium);
        const int64_t used = engine.tapeUsedLength(t);
        if (used > 0) {
            const int w = std::clamp(int(double(used) / displayFrames *
                                         double(sw - 44)),
                                     2, sw - 44);
            const Color dim = rgba(uint8_t(redOf(color) / 3),
                                   uint8_t(greenOf(color) / 3),
                                   uint8_t(blueOf(color) / 3));
            c.fillRect(sx + 38, y + 3, w, laneH - 6, dim);
            const int center = y + laneH / 2;
            const int half = (laneH - 6) / 2;
            for (int x = 0; x < w; ++x) {
                const int64_t frame = int64_t(
                    double(x) / double(std::max(1, w - 1)) * double(used));
                const int sample = int(engine.tapeSample(t, frame));
                const int h = int(double(sample) / 32768.0 * double(half));
                c.line(sx + 38 + x, center - h, sx + 38 + x, center + h,
                       color, 1);
            }
        }
    }
    const int laneBottom = laneTop + 4 * (laneH + gap) - gap + 1;
    const int64_t loopIn = engine.tapeLoopIn();
    const int64_t loopOut = engine.tapeLoopOut();
    auto markerX = [&](int64_t frame) {
        return std::clamp(
            sx + 38 + int(double(frame) / displayFrames * double(sw - 44)),
            sx + 38, sx + sw - 6);
    };
    if (loopOut > loopIn) {
        const Color markerColor = engine.tapeLoop() ? kAmber : kFaint;
        c.line(markerX(loopIn), laneTop - 2, markerX(loopIn), laneBottom,
               markerColor, 1);
        c.line(markerX(loopOut), laneTop - 2, markerX(loopOut), laneBottom,
               markerColor, 1);
    }
    for (int i = 0; i < engine.tapeSplitCount(); ++i) {
        const int64_t split = engine.tapeSplit(i);
        const int x = markerX(split);
        c.line(x, laneTop - 2, x, laneBottom,
               rgba(0xed, 0xe9, 0xdc, 0x60), 1);
    }

    // One continuous playhead, drawn last so it is always visible.
    const int px = markerX(engine.tapePosition());
    const Color playhead = engine.recording() ? kRed
                           : engine.playing() ? kMint : kAmber;
    c.line(px, laneTop - 8, px, laneBottom, playhead, 2);
    c.line(px - 5, laneTop - 16, px + 5, laneTop - 16, playhead, 2);
    c.line(px - 5, laneTop - 16, px, laneTop - 8, playhead, 2);
    c.line(px + 5, laneTop - 16, px, laneTop - 8, playhead, 2);

    // Tappable tape tricks. The same actions remain on keys 1-8.
    constexpr const char* trickLabels[8] = {
        "1 REV", "2 STOP", "3 SPEED", "4 LOOP",
        "5 REW", "6 UNDO", "7 BITS", "8 BREAK"};
    constexpr Color trickColors[8] = {
        kBlue, kDim, kMint, kAmber, kBlue, kBone, kBone, kRed};
    const bool trickActive[8] = {
        engine.tapeReverse(), false, false, engine.tapeLoop(), false, false,
        engine.tapeBits() > 0.001f, engine.tapeBreak()};
    for (int i = 0; i < 8; ++i) {
        const int x = 24 + i * 73;
        const int y = 248;
        c.fillRect(x, y, 69, 22,
                   trickActive[i] ? rgba(0x1b, 0x24, 0x2c)
                                  : rgba(0x0d, 0x11, 0x16));
        c.strokeRect(x, y, 69, 22,
                     trickActive[i] ? trickColors[i] : kRuleSoft, 1);
        centered(c, x + 34, y + 3, trickLabels[i], 11,
                 trickActive[i] ? trickColors[i] : kDim);
    }
    c.line(0, 274, kW, 274, kRuleSoft, 2);

    char used[24] = {};
    char speed[24] = {};
    formatTime(used, sizeof(used), double(maxUsed) / engine.sampleRate());
    std::snprintf(speed, sizeof(speed), "%.2f X", double(engine.tapeSpeed()));
    smallFooter(c, kBlue, 16, "SPEED", speed);
    smallFooter(c, kMint, 184, "LOOP",
                engine.tapeLoop() ? "ON" : "OFF");
    char armed[16] = {};
    std::snprintf(armed, sizeof(armed), "T%d",
                  std::clamp(engine.armedTrack(), 0, 3) + 1);
    smallFooter(c, kBone, 352, "ARMED", armed);
    smallFooter(c, kAmber, 520, "USED", used);
}

void meterBar(Canvas& c, int x, int y, int w, int h, float level,
              Color color) {
    c.fillRect(x, y, w, h, rgba(0x11, 0x16, 0x1c));
    const int fill = int(std::clamp(std::sqrt(std::max(0.0f, level)),
                                    0.0f, 1.0f) *
                         float(h));
    if (fill > 0) c.fillRect(x, y + h - fill, w, fill, color);
}

void mixerFooter(Canvas& c, const Engine& engine, bool pan, bool eq) {
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    c.line(0, 274, kW, 274, kRuleSoft, 2);
    for (int t = 0; t < 4; ++t) {
        char label[8] = {};
        char value[16] = {};
        std::snprintf(label, sizeof(label), "TRK %d", t + 1);
        const bool audible = engine.trackAudible(t);
        if (engine.trackSolo(t)) {
            std::snprintf(value, sizeof(value), "SOLO");
        } else if (engine.trackMute(t)) {
            std::snprintf(value, sizeof(value), "MUTE");
        } else if (pan) {
            const float p = engine.trackPan(t);
            if (std::abs(p) < 0.05f) {
                std::snprintf(value, sizeof(value), "C");
            } else {
                std::snprintf(value, sizeof(value), "%c%d",
                              p < 0 ? 'L' : 'R',
                              int(std::abs(p) * 100.0f + 0.5f));
            }
        } else if (eq) {
            std::snprintf(value, sizeof(value), "%+d",
                          int((engine.trackEq(t) - 0.5f) * 200.0f +
                              (engine.trackEq(t) >= 0.5f ? 0.5f : -0.5f)));
        } else {
            std::snprintf(value, sizeof(value), "%d%%",
                          int(engine.trackLevel(t) * 100.0f + 0.5f));
        }
        smallFooter(c, audible ? colors[t] : kFaint, 16 + t * 156, label,
                    value);
    }
}

void drawMixerLevels(Canvas& c, const Engine& engine) {
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    const int top = 96;
    const int bottom = 232;
    for (int t = 0; t < 4; ++t) {
        const int x = 56 + t * 110;
        const bool audible = engine.trackAudible(t);
        const bool solo = engine.trackSolo(t);
        const bool muted = engine.trackMute(t);
        const Color color = audible ? colors[t] : kFaint;
        c.text(x, 82, solo ? "SOLO" : muted ? "MUTE" : "TRK", 10, color);
        c.fillRect(x + 28, top, 6, bottom - top, rgba(0x11, 0x16, 0x1c));
        const float level = engine.trackLevel(t);
        const int y = bottom - int((bottom - top) * level);
        c.fillRect(x + 12, y - 5, 38, 11, rgba(0x1a, 0x20, 0x28));
        c.strokeRect(x + 12, y - 5, 38, 11, color, 2);
        c.line(x + 18, y, x + 44, y, color, 2);
        meterBar(c, x + 54, top, 6, bottom - top, engine.trackMeter(t), color);
        char number[8] = {};
        std::snprintf(number, sizeof(number), "%d", t + 1);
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
    meterBar(c, 584, top, 8, bottom - top, engine.masterMeter(), kMint);
    char masterValue[16] = {};
    std::snprintf(masterValue, sizeof(masterValue), "%d%%",
                  int(master * 100.0f + 0.5f));
    c.text(516, 240, masterValue, 16, kInk, FW::Light);
    mixerFooter(c, engine, false, false);
}

void drawMixerPan(Canvas& c, const Engine& engine) {
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    for (int t = 0; t < 4; ++t) {
        const int y = 96 + t * 40;
        const bool audible = engine.trackAudible(t);
        const Color color = audible ? colors[t] : kFaint;
        char label[8] = {};
        std::snprintf(label, sizeof(label), "TRK %d", t + 1);
        c.text(24, y + 8, label, 12, color, FW::Medium);
        c.line(110, y + 14, 470, y + 14, kRuleSoft, 2);
        c.line(290, y + 8, 290, y + 20, kRule, 1);
        const float pan = engine.trackPan(t);
        c.fillCircle(290 + int(pan * 160.0f), y + 14, 5, color);
        c.text(446, y + 2, "R", 10, kFaint);
        c.text(110, y + 2, "L", 10, kFaint);
        char value[16] = {};
        if (std::abs(pan) < 0.05f) {
            std::snprintf(value, sizeof(value), "C");
        } else {
            std::snprintf(value, sizeof(value), "%c%d", pan < 0 ? 'L' : 'R',
                          int(std::abs(pan) * 100.0f + 0.5f));
        }
        c.text(500, y + 4, value, 18, color, FW::Light);
        if (engine.trackSolo(t)) {
            c.text(560, y + 6, "SOLO", 10, colors[t], FW::Medium);
        } else if (engine.trackMute(t)) {
            c.text(560, y + 6, "MUTE", 10, kFaint, FW::Medium);
        }
    }
    mixerFooter(c, engine, true, false);
}

void drawMixerEq(Canvas& c, const Engine& engine) {
    constexpr Color colors[4] = {kBlue, kMint, kBone, kAmber};
    for (int t = 0; t < 4; ++t) {
        const int y = 96 + t * 40;
        const bool audible = engine.trackAudible(t);
        const Color color = audible ? colors[t] : kFaint;
        char label[8] = {};
        std::snprintf(label, sizeof(label), "TRK %d", t + 1);
        c.text(24, y + 8, label, 12, color, FW::Medium);
        c.line(110, y + 14, 400, y + 14, kRuleSoft, 2);
        c.line(255, y + 8, 255, y + 20, kRule, 1);
        const float normalized = engine.trackEq(t);
        const float tilt = (normalized - 0.5f) * 2.0f;
        c.fillCircle(255 + int(tilt * 135.0f), y + 14, 5, color);
        c.text(110, y + 2, "LOW", 9, kFaint);
        c.text(384, y + 2, "HIGH", 9, kFaint);
        c.line(450, y + 14, 590, y + 14, kRuleSoft, 1);
        c.line(450, y + 14 + int(tilt * 8.0f), 590,
               y + 14 - int(tilt * 8.0f), color, 2);
        char value[16] = {};
        std::snprintf(value, sizeof(value), "%+d",
                      int(tilt * 100.0f + (tilt >= 0.0f ? 0.5f : -0.5f)));
        c.text(600, y + 4, value, 16, color, FW::Light);
        if (engine.trackSolo(t)) {
            c.text(540, y + 26, "SOLO", 9, colors[t]);
        } else if (engine.trackMute(t)) {
            c.text(540, y + 26, "MUTE", 9, kFaint);
        }
    }
    mixerFooter(c, engine, false, true);
}

void drawMixerMaster(Canvas& c, const Engine& engine) {
    const int top = 92;
    const int bottom = 238;
    c.text(44, 82, "MASTER", 10, kInk);
    c.fillRect(82, top, 8, bottom - top, rgba(0x11, 0x16, 0x1c));
    const float master = engine.masterLevel();
    const int y = bottom - int((bottom - top) * master);
    c.fillRect(62, y - 6, 48, 13, rgba(0x1a, 0x20, 0x28));
    c.strokeRect(62, y - 6, 48, 13, kMint, 2);
    meterBar(c, 108, top, 10, bottom - top, engine.masterMeter(), kMint);
    char value[16] = {};
    std::snprintf(value, sizeof(value), "%d%%",
                  int(master * 100.0f + 0.5f));
    c.text(54, 246, value, 18, kInk, FW::Light);

    c.text(156, 82, "DRIVE", 10, kBlue);
    const float drive = engine.masterDrive();
    c.fillRect(156, 100, 190, 8, kRuleSoft);
    c.fillRect(156, 100, int(drive * 190.0f), 8, kBlue);
    std::snprintf(value, sizeof(value), "%d%%",
                  int(drive * 100.0f + 0.5f));
    c.text(360, 94, value, 14, kInk, FW::Light);

    c.text(156, 126, "COMP THRESH", 10, kMint);
    const float threshold = engine.compressorThreshold();
    c.fillRect(156, 144, 190, 8, kRuleSoft);
    c.fillRect(156, 144, int(threshold * 190.0f), 8, kMint);
    const float thresholdDb = -24.0f + 24.0f * threshold;
    std::snprintf(value, sizeof(value), "%.1f DB", double(thresholdDb));
    c.text(360, 138, value, 14, kInk, FW::Light);

    c.text(156, 170, "COMP RATIO", 10, kBone);
    const float ratioNorm = engine.compressorRatio();
    c.fillRect(156, 188, 190, 8, kRuleSoft);
    c.fillRect(156, 188, int(ratioNorm * 190.0f), 8, kBone);
    std::snprintf(value, sizeof(value), "%.1f:1",
                  double(1.0f + 7.0f * ratioNorm));
    c.text(360, 182, value, 14, kInk, FW::Light);

    c.text(156, 214, "GAIN REDUCTION", 10, kAmber);
    const float reduction = engine.gainReduction();
    c.fillRect(156, 232, 190, 8, kRuleSoft);
    c.fillRect(156, 232, int(reduction * 190.0f), 8, kAmber);
    std::snprintf(value, sizeof(value), "%.0f%%",
                  double(reduction * 100.0f));
    c.text(360, 226, value, 14, kInk, FW::Light);

    // Compressor transfer curve with a live input/output dot.
    const int curveLeft = 382;
    const int curveRight = 440;
    const int curveTop = 104;
    const int curveBottom = 230;
    c.text(curveLeft, 82, "KNEE", 9, kDim);
    c.line(curveLeft, curveBottom, curveRight, curveTop, kRuleSoft, 1);
    const float thresholdCurve = engine.compressorThreshold();
    const float thresholdLin = std::pow(
        10.0f, (-24.0f + 24.0f * thresholdCurve) / 20.0f);
    const float ratioCurve = 1.0f + 7.0f * engine.compressorRatio();
    int previousX = curveLeft;
    int previousY = curveBottom;
    for (int i = 0; i <= 32; ++i) {
        const float input = float(i) / 32.0f;
        const float output =
            input > thresholdLin
                ? thresholdLin + (input - thresholdLin) / ratioCurve
                : input;
        const int x = curveLeft + int(input * float(curveRight - curveLeft));
        const int y = curveBottom - int(output * float(curveBottom - curveTop));
        if (i > 0) c.line(previousX, previousY, x, y, kMint, 2);
        previousX = x;
        previousY = y;
    }
    const float liveInput = std::clamp(engine.masterMeter(), 0.0f, 1.0f);
    const float liveOutput =
        liveInput > thresholdLin
            ? thresholdLin + (liveInput - thresholdLin) / ratioCurve
            : liveInput;
    c.fillCircle(curveLeft + int(liveInput * float(curveRight - curveLeft)),
                 curveBottom - int(liveOutput * float(curveBottom - curveTop)),
                 4, kAmber);

    constexpr Color trackColors[4] = {kBlue, kMint, kBone, kAmber};
    c.text(452, 82, "TRACKS", 10, kDim);
    for (int t = 0; t < 4; ++t) {
        const int x = 456 + t * 42;
        char number[8] = {};
        std::snprintf(number, sizeof(number), "%d", t + 1);
        c.text(x + 4, 96, number, 10,
               engine.trackAudible(t) ? trackColors[t] : kFaint);
        meterBar(c, x, 110, 12, 128, engine.trackMeter(t),
                 engine.trackAudible(t) ? trackColors[t] : kFaint);
    }

    c.line(0, 274, kW, 274, kRuleSoft, 2);
    char masterDb[16] = {};
    std::snprintf(masterDb, sizeof(masterDb), "%.1f DB",
                  double(20.0f * std::log10(std::max(0.001f, master))));
    smallFooter(c, kMint, 16, "MASTER", masterDb);
    smallFooter(c, kBlue, 184, "DRIVE", "TANH");
    smallFooter(c, kBone, 352, "COMP", "PEAK");
    char reductionText[16] = {};
    if (reduction < 0.001f) {
        std::snprintf(reductionText, sizeof(reductionText), "0.0 DB");
    } else {
        std::snprintf(reductionText, sizeof(reductionText), "%.1f DB",
                      double(20.0f *
                             std::log10(std::max(0.001f, 1.0f - reduction))));
    }
    smallFooter(c, kAmber, 520, "GR", reductionText);
}

void Screen::drawMixer(Canvas& c, const Engine& engine, uint64_t) const {
    c.clear(kBg);
    constexpr std::string_view pageNames[4] = {
        "TRACK LEVELS", "TRACK PAN", "TRACK EQ", "MASTER"};
    constexpr std::string_view tabNames[4] = {"LEVELS", "PAN", "EQ", "MASTER"};
    const int page = std::clamp(int(m_page), 0, 3);
    header(c, "MIXER", pageNames[page], "A / 00:00:00", bpmText(engine));
    tabs(c, page, tabNames);
    switch (page) {
        case 1:
            drawMixerPan(c, engine);
            break;
        case 2:
            drawMixerEq(c, engine);
            break;
        case 3:
            drawMixerMaster(c, engine);
            break;
        case 0:
        default:
            drawMixerLevels(c, engine);
            break;
    }
}

void Screen::drawDrum(Canvas& c, const Engine& engine, uint64_t nowMs) const {
    c.clear(kBg);
    switch (m_page) {
        case SynthPage::Env:
            drawEnvPage(c, engine, true);
            break;
        case SynthPage::Fx:
            drawFxPage(c, engine, true, nowMs);
            break;
        case SynthPage::Lfo:
            drawLfoPage(c, engine, true, nowMs);
            break;
        case SynthPage::Fm:
        default:
            drawDrumKitPage(c, engine, m_drumPad);
            break;
    }
}

void Screen::drawSeq(Canvas& c, const Engine& engine, uint64_t) const {
    c.clear(kBg);
    switch (m_page) {
        case SynthPage::Env:
            drawSeqEndless(c, engine);
            break;
        case SynthPage::Fx:
            drawSeqArp(c, engine);
            break;
        case SynthPage::Lfo:
            drawSeqTombola(c, engine);
            break;
        case SynthPage::Fm:
        default:
            drawSeqPattern(c, engine);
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
