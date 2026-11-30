#include "nop/ui/canvas.hpp"

#include "nop/ui/font_data.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace nop::ui {
namespace {

inline uint8_t blendChannel(uint8_t src, uint8_t dst, uint8_t a) {
    return uint8_t((int(src) * a + int(dst) * (255 - a) + 127) / 255);
}

inline Color blend(Color src, Color dst) {
    const int a = alphaOf(src);
    if (a == 255) return src;
    if (a == 0) return dst;
    return rgba(blendChannel(redOf(src), redOf(dst), uint8_t(a)),
                blendChannel(greenOf(src), greenOf(dst), uint8_t(a)),
                blendChannel(blueOf(src), blueOf(dst), uint8_t(a)),
                uint8_t(std::max<int>(alphaOf(dst), a)));
}

}  // namespace

Canvas::Canvas(int width, int height)
    : m_width(std::max(width, 0)),
      m_height(std::max(height, 0)),
      m_pixels(size_t(m_width) * size_t(m_height), 0) {}

void Canvas::clear(Color color) {
    std::fill(m_pixels.begin(), m_pixels.end(), color);
}

void Canvas::pixel(int x, int y, Color color) {
    if (x < 0 || y < 0 || x >= m_width || y >= m_height) return;
    auto& dst = m_pixels[size_t(y) * size_t(m_width) + size_t(x)];
    dst = blend(color, dst);
}

void Canvas::fillRect(int x, int y, int w, int h, Color color) {
    if (w <= 0 || h <= 0) return;
    const int x0 = std::max(x, 0);
    const int y0 = std::max(y, 0);
    const int x1 = std::min(x + w, m_width);
    const int y1 = std::min(y + h, m_height);
    if (x0 >= x1 || y0 >= y1) return;

    if (alphaOf(color) == 255) {
        for (int yy = y0; yy < y1; ++yy) {
            auto* row = m_pixels.data() + size_t(yy) * size_t(m_width);
            std::fill(row + x0, row + x1, color);
        }
        return;
    }
    for (int yy = y0; yy < y1; ++yy) {
        auto* row = m_pixels.data() + size_t(yy) * size_t(m_width);
        for (int xx = x0; xx < x1; ++xx) row[xx] = blend(color, row[xx]);
    }
}

void Canvas::strokeRect(int x, int y, int w, int h, Color color) {
    if (w <= 0 || h <= 0) return;
    line(x, y, x + w - 1, y, color);
    line(x, y + h - 1, x + w - 1, y + h - 1, color);
    line(x, y, x, y + h - 1, color);
    line(x + w - 1, y, x + w - 1, y + h - 1, color);
}

void Canvas::line(int x0, int y0, int x1, int y1, Color color, int thickness) {
    if (thickness < 1) thickness = 1;
    const int half = thickness / 2;
    const int dx = std::abs(x1 - x0);
    const int dy = std::abs(y1 - y0);
    const int sx = x0 < x1 ? 1 : -1;
    const int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;
    for (;;) {
        fillRect(x0 - half, y0 - half, thickness, thickness, color);
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void Canvas::fillCircle(int cx, int cy, int radius, Color color) {
    if (radius <= 0) return;
    const int r2 = radius * radius;
    for (int y = -radius; y <= radius; ++y) {
        const int span = int(std::sqrt(double(r2 - y * y)));
        fillRect(cx - span, cy + y, span * 2 + 1, 1, color);
    }
}

void Canvas::strokeCircle(int cx, int cy, int radius, Color color,
                          int thickness) {
    if (radius <= 0) return;
    if (thickness < 1) thickness = 1;
    int x = radius;
    int y = 0;
    int err = 1 - radius;
    while (x >= y) {
        fillRect(cx + x - thickness / 2, cy + y - thickness / 2, thickness,
                 thickness, color);
        fillRect(cx + y - thickness / 2, cy + x - thickness / 2, thickness,
                 thickness, color);
        fillRect(cx - y - thickness / 2, cy + x - thickness / 2, thickness,
                 thickness, color);
        fillRect(cx - x - thickness / 2, cy + y - thickness / 2, thickness,
                 thickness, color);
        fillRect(cx - x - thickness / 2, cy - y - thickness / 2, thickness,
                 thickness, color);
        fillRect(cx - y - thickness / 2, cy - x - thickness / 2, thickness,
                 thickness, color);
        fillRect(cx + y - thickness / 2, cy - x - thickness / 2, thickness,
                 thickness, color);
        fillRect(cx + x - thickness / 2, cy - y - thickness / 2, thickness,
                 thickness, color);
        ++y;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            --x;
            err += 2 * (y - x) + 1;
        }
    }
}

void Canvas::text(int x, int y, std::string_view s, int scale, Color color) {
    if (scale < 1) scale = 1;
    int cx = x;
    for (char ch : s) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (c >= 'a' && c <= 'z') c = static_cast<unsigned char>(c - 'a' + 'A');
        if (c < 0x20 || c > 0x5a) c = ' ';
        const Glyph& g = kAscii[c - 0x20];
        for (int row = 0; row < 7; ++row) {
            const uint8_t bits = g.rows[row];
            for (int col = 0; col < 5; ++col) {
                if ((bits >> col) & 1u) {
                    fillRect(cx + col * scale, y + row * scale, scale, scale,
                             color);
                }
            }
        }
        cx += 6 * scale;
    }
}

int Canvas::textWidth(std::string_view text, int scale) {
    if (scale < 1) scale = 1;
    if (text.empty()) return 0;
    return int(text.size()) * 6 * scale - scale;
}

void Canvas::copyToRgba8888(uint32_t* dst, int dst_stride_pixels) const {
    if (!dst) return;
    for (int y = 0; y < m_height; ++y) {
        const uint32_t* src = m_pixels.data() + size_t(y) * size_t(m_width);
        uint32_t* out = dst + size_t(y) * size_t(dst_stride_pixels);
        for (int x = 0; x < m_width; ++x) {
            const uint32_t c = src[x];
            const uint32_t a = (c >> 24) & 0xff;
            const uint32_t r = (c >> 16) & 0xff;
            const uint32_t g = (c >> 8) & 0xff;
            const uint32_t b = c & 0xff;
            out[x] = (a << 24) | (b << 16) | (g << 8) | r;
        }
    }
}

uint64_t Canvas::hash() const {
    uint64_t h = 1469598103934665603ull;
    auto mix = [&h](uint8_t b) {
        h ^= b;
        h *= 1099511628211ull;
    };
    mix(uint8_t(m_width & 0xff));
    mix(uint8_t((m_width >> 8) & 0xff));
    mix(uint8_t(m_height & 0xff));
    mix(uint8_t((m_height >> 8) & 0xff));
    const auto* bytes = reinterpret_cast<const uint8_t*>(m_pixels.data());
    const size_t n = m_pixels.size() * sizeof(uint32_t);
    for (size_t i = 0; i < n; ++i) mix(bytes[i]);
    return h;
}

}  // namespace nop::ui
