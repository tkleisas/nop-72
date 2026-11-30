#include "doctest.h"

#include "nop/ui/canvas.hpp"

#include <cstdint>

using nop::ui::Canvas;
using nop::ui::rgba;

TEST_CASE("canvas: clear fills every pixel") {
    Canvas c(8, 4);
    c.clear(rgba(1, 2, 3));
    CHECK(c.width() == 8);
    CHECK(c.height() == 4);
    for (int i = 0; i < 8 * 4; ++i) CHECK(c.pixels()[i] == rgba(1, 2, 3));
}

TEST_CASE("canvas: fillRect clips to bounds") {
    Canvas c(8, 4);
    c.clear(rgba(0, 0, 0));
    c.fillRect(-2, -1, 5, 3, rgba(255, 0, 0));
    CHECK(c.pixels()[0] == rgba(255, 0, 0));
    CHECK(c.pixels()[1 * 8 + 2] == rgba(255, 0, 0));
    CHECK(c.pixels()[2 * 8 + 2] == rgba(0, 0, 0));
    CHECK(c.pixels()[1 * 8 + 3] == rgba(0, 0, 0));
}

TEST_CASE("canvas: text has deterministic pixels and width") {
    Canvas a(64, 16);
    Canvas b(64, 16);
    a.clear(0);
    b.clear(0);
    a.text(2, 2, "NOP", 14, rgba(255, 255, 255), nop::ui::FontWeight::Medium);
    b.text(2, 2, "NOP", 14, rgba(255, 255, 255), nop::ui::FontWeight::Medium);
    CHECK(a.textWidth("NOP", 14, nop::ui::FontWeight::Medium) > 0);
    CHECK(a.hash() == b.hash());

    int lit = 0;
    for (int i = 0; i < 64 * 16; ++i) lit += a.pixels()[i] != 0 ? 1 : 0;
    CHECK(lit > 0);
}

TEST_CASE("canvas: hash changes with content") {
    Canvas a(16, 16);
    Canvas b(16, 16);
    a.clear(0);
    b.clear(0);
    CHECK(a.hash() == b.hash());
    b.fillRect(4, 4, 2, 2, rgba(255, 255, 255));
    CHECK(a.hash() != b.hash());
}

TEST_CASE("canvas: RGBA copy emits Android byte order") {
    Canvas c(2, 1);
    c.clear(rgba(255, 0, 0, 255));
    uint32_t out[2] = {};
    c.copyToRgba8888(out, 2);
    // On little-endian, bytes are R,G,B,A => 0xAABBGGRR.
    CHECK(out[0] == 0xFF0000FFu);
    CHECK(out[1] == 0xFF0000FFu);
}
