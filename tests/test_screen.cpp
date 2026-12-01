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

TEST_CASE("screen: sequencer pages are deterministic and have content") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.sequencer().setStepNote(0, 0, 60);
    engine.sequencer().setStepNote(0, 4, 64);
    engine.sequencer().setEndlessNote(2, 67);
    nop::ui::Screen screen;
    screen.setMode(nop::ui::Mode::Seq);
    for (int page = 0; page < 4; ++page) {
        screen.setPage(nop::ui::SynthPage(page));
        nop::ui::Canvas a(640, 320);
        nop::ui::Canvas b(640, 320);
        screen.drawSeq(a, engine, 2000);
        screen.drawSeq(b, engine, 2000);
        CHECK(a.hash() == b.hash());
        CHECK(litPixels(a) > 1000);
    }
}

TEST_CASE("screen: FM topology morphs instead of snapping") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    nop::ui::Canvas canvas(640, 320);
    nop::ui::Screen screen;

    engine.setParam(2, 0.0f);  // serial
    screen.drawSynth(canvas, engine, 1000);
    const uint64_t serial = canvas.hash();

    engine.setParam(2, 1.0f / 3.0f);  // parallel
    screen.drawSynth(canvas, engine, 1020);
    const uint64_t beginning = canvas.hash();
    screen.drawSynth(canvas, engine, 1200);
    const uint64_t middle = canvas.hash();
    screen.drawSynth(canvas, engine, 4000);
    const uint64_t settled = canvas.hash();

    CHECK(serial != settled);
    CHECK(beginning != serial);
    CHECK(beginning != middle);
    CHECK(middle != settled);

    // Same instant and parameters are deterministic.
    nop::ui::Canvas other(640, 320);
    screen.drawSynth(other, engine, 4000);
    CHECK(other.hash() == settled);
}

TEST_CASE("screen: mixer pages are deterministic and have content") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setTrackSolo(1, true);
    engine.setTrackEq(2, 0.72f);
    engine.setMasterDrive(0.4f);
    engine.setCompressorThreshold(0.5f);
    engine.setCompressorRatio(0.6f);
    nop::ui::Screen screen;
    screen.setMode(nop::ui::Mode::Mixer);
    for (int page = 0; page < 4; ++page) {
        screen.setPage(nop::ui::SynthPage(page));
        nop::ui::Canvas a(640, 320);
        nop::ui::Canvas b(640, 320);
        screen.drawMixer(a, engine, 2000);
        screen.drawMixer(b, engine, 2000);
        CHECK(a.hash() == b.hash());
        CHECK(litPixels(a) > 1000);
    }
}

TEST_CASE("screen: pulse and string engine pages are deterministic") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setParam(0, 0.35f);
    engine.setParam(2, 0.4f);
    nop::ui::Screen screen;
    screen.setMode(nop::ui::Mode::Synth);
    screen.setPage(nop::ui::SynthPage::Fm);

    engine.setSynthEngine(int(nop::SynthEngine::Pulse));
    nop::ui::Canvas a(640, 320);
    nop::ui::Canvas b(640, 320);
    screen.drawSynth(a, engine, 2000);
    screen.drawSynth(b, engine, 2000);
    CHECK(a.hash() == b.hash());
    CHECK(litPixels(a) > 1000);

    engine.setSynthEngine(int(nop::SynthEngine::String));
    screen.drawSynth(a, engine, 3000);
    screen.drawSynth(b, engine, 3000);
    CHECK(a.hash() == b.hash());
    CHECK(litPixels(a) > 1000);
}

TEST_CASE("screen: wave, cluster and noise pages animate") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    nop::ui::Screen screen;
    screen.setMode(nop::ui::Mode::Synth);
    screen.setPage(nop::ui::SynthPage::Fm);
    for (int kind : {int(nop::SynthEngine::Wave),
                     int(nop::SynthEngine::Cluster),
                     int(nop::SynthEngine::Noise),
                     int(nop::SynthEngine::Va),
                     int(nop::SynthEngine::String)}) {
        engine.setSynthEngine(kind);
        nop::ui::Canvas a(640, 320);
        nop::ui::Canvas b(640, 320);
        nop::ui::Canvas later(640, 320);
        screen.drawSynth(a, engine, 1000);
        screen.drawSynth(b, engine, 1000);
        screen.drawSynth(later, engine, 1300);
        CHECK(a.hash() == b.hash());
        CHECK(a.hash() != later.hash());
        CHECK(litPixels(a) > 1000);
    }
}

TEST_CASE("screen: delay and LFO pages animate") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    nop::ui::Screen screen;
    screen.setMode(nop::ui::Mode::Synth);
    for (int page : {int(nop::ui::SynthPage::Fx),
                     int(nop::ui::SynthPage::Lfo)}) {
        screen.setPage(nop::ui::SynthPage(page));
        nop::ui::Canvas a(640, 320);
        nop::ui::Canvas b(640, 320);
        screen.drawSynth(a, engine, 1000);
        screen.drawSynth(b, engine, 1300);
        CHECK(a.hash() != b.hash());
    }
}

TEST_CASE("screen: tape cassette and playhead follow the transport") {
    nop::Engine engine;
    engine.prepare(48000.0, 10.0);
    nop::ui::Screen screen;
    screen.setMode(nop::ui::Mode::Tape);
    nop::ui::Canvas a(640, 320);
    nop::ui::Canvas b(640, 320);
    engine.setTapePosition(0);
    screen.drawTape(a, engine, 1000);
    engine.setTapePosition(48000);
    screen.drawTape(b, engine, 1000);
    CHECK(a.hash() != b.hash());
    CHECK(litPixels(a) > 1000);
    engine.setPlaying(true);
    nop::ui::Canvas playing(640, 320);
    screen.drawTape(playing, engine, 1200);
    CHECK(playing.hash() != b.hash());
}

TEST_CASE("screen: tape mix warning shows solo state") {
    nop::Engine engine;
    engine.prepare(48000.0, 2.0);
    engine.setTrackSolo(2, true);
    nop::ui::Screen screen;
    screen.setMode(nop::ui::Mode::Tape);
    nop::ui::Canvas a(640, 320);
    nop::ui::Canvas b(640, 320);
    screen.drawTape(a, engine, 1000);
    engine.setTrackSolo(2, false);
    screen.drawTape(b, engine, 1000);
    CHECK(a.hash() != b.hash());
}

TEST_CASE("screen: insert FX pages are deterministic and animate") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    nop::ui::Screen screen;
    screen.setMode(nop::ui::Mode::Synth);
    screen.setPage(nop::ui::SynthPage::Fx);
    for (int type = 0; type < 4; ++type) {
        engine.setFxType(type);
        nop::ui::Canvas a(640, 320);
        nop::ui::Canvas b(640, 320);
        nop::ui::Canvas later(640, 320);
        screen.drawSynth(a, engine, 1000);
        screen.drawSynth(b, engine, 1000);
        screen.drawSynth(later, engine, 1300);
        CHECK(a.hash() == b.hash());
        CHECK(a.hash() != later.hash());
        CHECK(litPixels(a) > 1000);
    }
}

TEST_CASE("screen: global arp chip follows the arp enable state") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.sequencer().setType(nop::SeqType::Arp);
    nop::ui::Screen screen;
    screen.setMode(nop::ui::Mode::Synth);
    screen.setPage(nop::ui::SynthPage::Fm);
    screen.begin(0);

    engine.sequencer().setEnabled(false);
    nop::ui::Canvas off(640, 320);
    screen.draw(off, engine, 2000);

    engine.sequencer().setEnabled(true);
    nop::ui::Canvas on(640, 320);
    screen.draw(on, engine, 2000);
    CHECK(off.hash() != on.hash());

    screen.setMode(nop::ui::Mode::Tape);
    nop::ui::Canvas tapeOff(640, 320);
    engine.sequencer().setEnabled(false);
    screen.draw(tapeOff, engine, 2000);
    nop::ui::Canvas tapeOn(640, 320);
    engine.sequencer().setEnabled(true);
    screen.draw(tapeOn, engine, 2000);
    CHECK(tapeOff.hash() != tapeOn.hash());
}
