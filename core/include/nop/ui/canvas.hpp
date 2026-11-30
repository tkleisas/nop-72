#pragma once

// Immediate-mode RGBA canvas for the NOP-72 screen.
//
// Pixels are stored as 0xAARRGGBB. copyToRgba8888() emits the byte order
// Android's RGBA_8888 bitmap expects. The canvas is deliberately small and
// dependency-free: the same drawing code runs in the Android app, the JUCE
// editor, headless tests, and the render tool.

#include <cstdint>
#include <string_view>
#include <vector>

namespace nop::ui {

using Color = uint32_t;

constexpr Color rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return (uint32_t(a) << 24) | (uint32_t(r) << 16) | (uint32_t(g) << 8) |
           uint32_t(b);
}

constexpr uint8_t redOf(Color c) { return uint8_t((c >> 16) & 0xff); }
constexpr uint8_t greenOf(Color c) { return uint8_t((c >> 8) & 0xff); }
constexpr uint8_t blueOf(Color c) { return uint8_t(c & 0xff); }
constexpr uint8_t alphaOf(Color c) { return uint8_t((c >> 24) & 0xff); }

class Canvas {
public:
    Canvas(int width, int height);

    int width() const { return m_width; }
    int height() const { return m_height; }
    int stride() const { return m_width; }

    uint32_t* pixels() { return m_pixels.data(); }
    const uint32_t* pixels() const { return m_pixels.data(); }

    void clear(Color color);
    void pixel(int x, int y, Color color);
    void fillRect(int x, int y, int w, int h, Color color);
    void strokeRect(int x, int y, int w, int h, Color color);
    void line(int x0, int y0, int x1, int y1, Color color, int thickness = 1);
    void fillCircle(int cx, int cy, int radius, Color color);
    void strokeCircle(int cx, int cy, int radius, Color color,
                      int thickness = 1);
    void text(int x, int y, std::string_view text, int scale, Color color);

    static int textWidth(std::string_view text, int scale);

    // Android RGBA_8888 byte order (R,G,B,A in memory).
    void copyToRgba8888(uint32_t* dst, int dst_stride_pixels) const;

    // Deterministic FNV-1a over the pixel buffer and dimensions.
    uint64_t hash() const;

private:
    int m_width = 0;
    int m_height = 0;
    std::vector<uint32_t> m_pixels;
};

}  // namespace nop::ui
