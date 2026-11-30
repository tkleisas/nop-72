#include "nop/ui/canvas.hpp"

#include "nop/ui/font_barlow.hpp"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <unordered_map>

namespace nop::ui {
namespace {

constexpr int kSS = 2;

// ---------------------------------------------------------------------------
// Fonts
// ---------------------------------------------------------------------------

struct Face {
    const unsigned char* data = nullptr;
    unsigned int size = 0;
    stbtt_fontinfo info{};
    bool ok = false;
};

Face makeFace(const unsigned char* data, unsigned int size) {
    Face face;
    face.data = data;
    face.size = size;
    face.ok = stbtt_InitFont(&face.info, data, 0) != 0;
    return face;
}

const Face& faceFor(FontWeight weight) {
    static const Face light =
        makeFace(font::kBarlowLight, font::kBarlowLightSize);
    static const Face regular =
        makeFace(font::kBarlowRegular, font::kBarlowRegularSize);
    static const Face medium =
        makeFace(font::kBarlowMedium, font::kBarlowMediumSize);
    switch (weight) {
        case FontWeight::Light:
            return light;
        case FontWeight::Medium:
            return medium;
        default:
            return regular;
    }
}

struct Atlas {
    int w = 0;
    int h = 0;
    std::vector<unsigned char> bitmap;
    stbtt_bakedchar chars[96]{};
    int ascent = 0;
};

std::unique_ptr<Atlas> bakeAtlas(int pixelHeight, FontWeight weight) {
    const Face& face = faceFor(weight);
    if (!face.ok || pixelHeight < 1) return nullptr;

    auto atlas = std::make_unique<Atlas>();
    int dim = pixelHeight > 64 ? 2048 : 1024;
    for (;;) {
        atlas->w = dim;
        atlas->h = dim;
        atlas->bitmap.assign(size_t(dim) * size_t(dim), 0);
        const int result = stbtt_BakeFontBitmap(
            face.data, 0, float(pixelHeight), atlas->bitmap.data(), dim, dim,
            32, 95, atlas->chars);
        if (result > 0) break;
        if (dim >= 2048) return nullptr;
        dim *= 2;
    }

    int ascent = 0;
    int descent = 0;
    int lineGap = 0;
    stbtt_GetFontVMetrics(&face.info, &ascent, &descent, &lineGap);
    const float scale = stbtt_ScaleForPixelHeight(&face.info,
                                                  float(pixelHeight));
    atlas->ascent = int(std::ceil(float(ascent) * scale));
    return atlas;
}

Atlas& atlasFor(int pixelHeight, FontWeight weight) {
    static std::unordered_map<int, std::unique_ptr<Atlas>> cache;
    const int key = (pixelHeight << 2) | int(weight);
    const auto found = cache.find(key);
    if (found != cache.end()) return *found->second;

    auto atlas = bakeAtlas(pixelHeight, weight);
    if (!atlas) {
        static Atlas empty{};
        return empty;
    }
    Atlas& ref = *atlas;
    cache.emplace(key, std::move(atlas));
    return ref;
}

// ---------------------------------------------------------------------------
// Colour helpers
// ---------------------------------------------------------------------------

inline uint8_t blendChannel(uint8_t src, uint8_t dst, int a) {
    return uint8_t((int(src) * a + int(dst) * (255 - a) + 127) / 255);
}

inline Color blend(Color src, Color dst, int alpha) {
    if (alpha <= 0) return dst;
    if (alpha >= 255 && alphaOf(src) == 255) return src;
    const int a = (int(alphaOf(src)) * alpha) / 255;
    if (a <= 0) return dst;
    return rgba(blendChannel(redOf(src), redOf(dst), a),
                blendChannel(greenOf(src), greenOf(dst), a),
                blendChannel(blueOf(src), blueOf(dst), a),
                uint8_t(std::max<int>(alphaOf(dst), a)));
}

}  // namespace

// ---------------------------------------------------------------------------
// Canvas
// ---------------------------------------------------------------------------

Canvas::Canvas(int width, int height)
    : m_width(std::max(width, 0)),
      m_height(std::max(height, 0)),
      m_iw(m_width * kSS),
      m_ih(m_height * kSS),
      m_internal(size_t(m_iw) * size_t(m_ih), 0),
      m_output(size_t(m_width) * size_t(m_height), 0) {}

void Canvas::resolve() const {
    if (!m_dirty || m_width <= 0 || m_height <= 0) return;
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            const int iy = y * kSS;
            const int ix = x * kSS;
            const uint32_t c00 = m_internal[size_t(iy) * m_iw + ix];
            const uint32_t c10 = m_internal[size_t(iy) * m_iw + ix + 1];
            const uint32_t c01 = m_internal[size_t(iy + 1) * m_iw + ix];
            const uint32_t c11 = m_internal[size_t(iy + 1) * m_iw + ix + 1];
            const int a = (int(alphaOf(c00)) + alphaOf(c10) + alphaOf(c01) +
                           alphaOf(c11) + 2) / 4;
            const int r = (int(redOf(c00)) + redOf(c10) + redOf(c01) +
                           redOf(c11) + 2) / 4;
            const int g = (int(greenOf(c00)) + greenOf(c10) + greenOf(c01) +
                           greenOf(c11) + 2) / 4;
            const int b = (int(blueOf(c00)) + blueOf(c10) + blueOf(c01) +
                           blueOf(c11) + 2) / 4;
            m_output[size_t(y) * m_width + x] =
                rgba(uint8_t(r), uint8_t(g), uint8_t(b), uint8_t(a));
        }
    }
    m_dirty = false;
}

uint32_t* Canvas::pixels() {
    resolve();
    return m_output.data();
}

const uint32_t* Canvas::pixels() const {
    resolve();
    return m_output.data();
}

void Canvas::clear(Color color) {
    std::fill(m_internal.begin(), m_internal.end(), color);
    m_dirty = true;
}

void Canvas::fillInternal(int x, int y, int w, int h, Color color) {
    if (w <= 0 || h <= 0) return;
    const int x0 = std::max(x, 0);
    const int y0 = std::max(y, 0);
    const int x1 = std::min(x + w, m_iw);
    const int y1 = std::min(y + h, m_ih);
    if (x0 >= x1 || y0 >= y1) return;

    if (alphaOf(color) == 255) {
        for (int yy = y0; yy < y1; ++yy) {
            auto* row = m_internal.data() + size_t(yy) * size_t(m_iw);
            std::fill(row + x0, row + x1, color);
        }
        m_dirty = true;
        return;
    }
    for (int yy = y0; yy < y1; ++yy) {
        auto* row = m_internal.data() + size_t(yy) * size_t(m_iw);
        for (int xx = x0; xx < x1; ++xx) {
            row[xx] = blend(color, row[xx], alphaOf(color));
        }
    }
    m_dirty = true;
}

void Canvas::blendInternal(int x, int y, Color color, uint8_t coverage) {
    if (x < 0 || y < 0 || x >= m_iw || y >= m_ih || coverage == 0) return;
    auto& dst = m_internal[size_t(y) * size_t(m_iw) + size_t(x)];
    dst = blend(color, dst, coverage);
    m_dirty = true;
}

void Canvas::pixel(int x, int y, Color color) {
    fillInternal(x * kSS, y * kSS, kSS, kSS, color);
}

void Canvas::fillRect(int x, int y, int w, int h, Color color) {
    fillInternal(x * kSS, y * kSS, w * kSS, h * kSS, color);
}

void Canvas::strokeRect(int x, int y, int w, int h, Color color,
                        int thickness) {
    if (w <= 0 || h <= 0) return;
    line(x, y, x + w - 1, y, color, thickness);
    line(x, y + h - 1, x + w - 1, y + h - 1, color, thickness);
    line(x, y, x, y + h - 1, color, thickness);
    line(x + w - 1, y, x + w - 1, y + h - 1, color, thickness);
}

void Canvas::line(int x0, int y0, int x1, int y1, Color color,
                  int thickness) {
    int t = std::max(1, thickness) * kSS;
    int ix0 = x0 * kSS;
    int iy0 = y0 * kSS;
    const int ix1 = x1 * kSS;
    const int iy1 = y1 * kSS;
    const int dx = std::abs(ix1 - ix0);
    const int dy = std::abs(iy1 - iy0);
    const int sx = ix0 < ix1 ? 1 : -1;
    const int sy = iy0 < iy1 ? 1 : -1;
    int err = dx - dy;
    const int half = t / 2;
    for (;;) {
        fillInternal(ix0 - half, iy0 - half, t, t, color);
        if (ix0 == ix1 && iy0 == iy1) break;
        const int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            ix0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            iy0 += sy;
        }
    }
}

void Canvas::fillCircle(int cx, int cy, int radius, Color color) {
    if (radius <= 0) return;
    const int icx = cx * kSS;
    const int icy = cy * kSS;
    const int ir = radius * kSS;
    const int r2 = ir * ir;
    for (int y = -ir; y <= ir; ++y) {
        const int span = int(std::sqrt(double(r2 - y * y)));
        fillInternal(icx - span, icy + y, span * 2 + 1, 1, color);
    }
}

void Canvas::strokeCircle(int cx, int cy, int radius, Color color,
                          int thickness) {
    if (radius <= 0) return;
    int x = radius * kSS;
    int y = 0;
    int err = 1 - x;
    int t = std::max(1, thickness) * kSS;
    const int icx = cx * kSS;
    const int icy = cy * kSS;
    while (x >= y) {
        fillInternal(icx + x - t / 2, icy + y - t / 2, t, t, color);
        fillInternal(icx + y - t / 2, icy + x - t / 2, t, t, color);
        fillInternal(icx - y - t / 2, icy + x - t / 2, t, t, color);
        fillInternal(icx - x - t / 2, icy + y - t / 2, t, t, color);
        fillInternal(icx - x - t / 2, icy - y - t / 2, t, t, color);
        fillInternal(icx - y - t / 2, icy - x - t / 2, t, t, color);
        fillInternal(icx + y - t / 2, icy - x - t / 2, t, t, color);
        fillInternal(icx + x - t / 2, icy - y - t / 2, t, t, color);
        ++y;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            --x;
            err += 2 * (y - x) + 1;
        }
    }
}

void Canvas::text(int x, int y, std::string_view string, int pixelHeight,
                  Color color, FontWeight weight) {
    if (string.empty() || pixelHeight <= 0) return;
    Atlas& atlas = atlasFor(pixelHeight * kSS, weight);
    if (atlas.w == 0) return;

    float xpos = float(x * kSS);
    float ypos = float(y * kSS + atlas.ascent);
    for (char raw : string) {
        unsigned char ch = static_cast<unsigned char>(raw);
        if (ch < 32 || ch > 126) ch = ' ';
        stbtt_aligned_quad q{};
        stbtt_GetBakedQuad(atlas.chars, atlas.w, atlas.h, int(ch) - 32, &xpos,
                           &ypos, &q, 1);

        const float qw = q.x1 - q.x0;
        const float qh = q.y1 - q.y0;
        if (qw <= 0.0f || qh <= 0.0f) continue;

        const int ix0 = int(std::floor(q.x0));
        const int iy0 = int(std::floor(q.y0));
        const int ix1 = int(std::ceil(q.x1));
        const int iy1 = int(std::ceil(q.y1));
        for (int py = iy0; py < iy1; ++py) {
            const float v = (float(py) + 0.5f - q.y0) / qh;
            if (v < 0.0f || v > 1.0f) continue;
            const int sy = std::clamp(
                int((q.t0 + v * (q.t1 - q.t0)) * float(atlas.h)), 0,
                atlas.h - 1);
            for (int px = ix0; px < ix1; ++px) {
                const float u = (float(px) + 0.5f - q.x0) / qw;
                if (u < 0.0f || u > 1.0f) continue;
                const int sx = std::clamp(
                    int((q.s0 + u * (q.s1 - q.s0)) * float(atlas.w)), 0,
                    atlas.w - 1);
                const uint8_t coverage =
                    atlas.bitmap[size_t(sy) * size_t(atlas.w) + size_t(sx)];
                blendInternal(px, py, color, coverage);
            }
        }
    }
}

int Canvas::textWidth(std::string_view string, int pixelHeight,
                      FontWeight weight) const {
    if (string.empty() || pixelHeight <= 0) return 0;
    const Atlas& atlas = atlasFor(pixelHeight * kSS, weight);
    if (atlas.w == 0) return 0;
    float width = 0.0f;
    for (char raw : string) {
        unsigned char ch = static_cast<unsigned char>(raw);
        if (ch < 32 || ch > 126) ch = ' ';
        width += atlas.chars[int(ch) - 32].xadvance;
    }
    return int(std::lround(width / float(kSS)));
}

void Canvas::copyToRgba8888(uint32_t* dst, int dst_stride_pixels) const {
    if (!dst) return;
    resolve();
    for (int y = 0; y < m_height; ++y) {
        const uint32_t* src = m_output.data() + size_t(y) * size_t(m_width);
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
    resolve();
    uint64_t h = 1469598103934665603ull;
    auto mix = [&h](uint8_t b) {
        h ^= b;
        h *= 1099511628211ull;
    };
    mix(uint8_t(m_width & 0xff));
    mix(uint8_t((m_width >> 8) & 0xff));
    mix(uint8_t(m_height & 0xff));
    mix(uint8_t((m_height >> 8) & 0xff));
    const auto* bytes = reinterpret_cast<const uint8_t*>(m_output.data());
    const size_t n = m_output.size() * sizeof(uint32_t);
    for (size_t i = 0; i < n; ++i) mix(bytes[i]);
    return h;
}

}  // namespace nop::ui
