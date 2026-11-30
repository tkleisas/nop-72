#include "doctest.h"

#include "nop/engine.hpp"
#include "nop/ui/canvas.hpp"
#include "nop/ui/screen.hpp"

#include <cstdint>

namespace {

int litPixels(const nop::ui::Canvas& c) {
    int lit = 0;
    for (int i = 0; i < c.width() * c.height(); ++i) {
        lit += c.pixels()[i] != 0 ? 1 : 0;
    }
    return lit;
}

bool hasColor(const nop::ui::Canvas& c, nop::ui::Color color) {
    for (int i = 0; i < c.width() * c.height(); ++i) {
        if (c.pixels()[i] == color) return true;
    }
    return false;
}

}  // namespace

TEST_CASE("screen: boot frame is deterministic and has content") {
    nop::ui::Canvas a(640, 320);
    nop::ui::Canvas b(640, 320);
    nop::ui::Screen screen;
    screen.drawBoot(a, 0);
    screen.drawBoot(b, 0);

    CHECK(a.hash() == b.hash());
    // Update deliberately when the boot frame changes.
    CHECK(a.hash() == 0x62a512efde708addULL);
    CHECK(litPixels(a) > 1000);
    CHECK(hasColor(a, nop::ui::rgba(0x6f, 0xd3, 0xff)));
}

TEST_CASE("screen: synth frame is deterministic and has content") {
    nop::Engine engine;
    engine.prepare(48000.0);
    nop::ui::Canvas a(640, 320);
    nop::ui::Canvas b(640, 320);
    nop::ui::Screen screen;
    screen.drawSynth(a, engine, 2000);
    screen.drawSynth(b, engine, 2000);

    CHECK(a.hash() == b.hash());
    CHECK(litPixels(a) > 1000);
    CHECK(hasColor(a, nop::ui::rgba(0x6f, 0xd3, 0xff)));
}

TEST_CASE("screen: boot gives way to the synth page") {
    nop::Engine engine;
    engine.prepare(48000.0);
    nop::ui::Canvas boot(640, 320);
    nop::ui::Canvas synth(640, 320);
    nop::ui::Screen screen;
    screen.begin(1000);
    screen.draw(boot, engine, 1000);
    screen.draw(synth, engine, 3000);

    CHECK(boot.hash() != synth.hash());
}

TEST_CASE("screen: drum page is deterministic and has content") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    nop::ui::Canvas a(640, 320);
    nop::ui::Canvas b(640, 320);
    nop::ui::Screen screen;
    screen.drawDrum(a, engine, 2000);
    screen.drawDrum(b, engine, 2000);
    CHECK(a.hash() == b.hash());
    CHECK(litPixels(a) > 1000);
}
