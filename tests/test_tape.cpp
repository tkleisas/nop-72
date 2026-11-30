#include "doctest.h"

#include "nop/tape.hpp"

#include <cmath>
#include <filesystem>

TEST_CASE("tape: record and read back samples") {
    nop::Tape tape;
    tape.prepare(48000, 10);
    CHECK(tape.capacity() == 480000);
    for (int i = 0; i < 1000; ++i) {
        tape.write(0, float(i) / 1000.0f);
        tape.advance();
    }
    CHECK(tape.usedLength(0) == 1000);
    for (int i = 0; i < 1000; ++i) {
        tape.setPosition(i);
        CHECK(tape.read(0) ==
              int16_t(std::lround(float(i) / 1000.0f * 32767.0f)));
    }
}

TEST_CASE("tape: undo restores the previous region") {
    nop::Tape tape;
    tape.prepare(48000, 1);
    for (int i = 0; i < 100; ++i) {
        tape.setPosition(i);
        tape.write(0, 0.25f);
    }
    CHECK(tape.usedLength(0) == 100);
    tape.beginUndoSnapshot(0);
    for (int i = 0; i < 50; ++i) {
        tape.setPosition(i);
        tape.write(0, -0.5f);
    }
    CHECK(tape.undo());
    CHECK(tape.usedLength(0) == 100);
    tape.setPosition(0);
    CHECK(tape.read(0) == int16_t(std::lround(0.25f * 32767.0f)));
    CHECK(!tape.canUndo());
}

TEST_CASE("tape: save and load raw PCM") {
    const auto dir = std::filesystem::temp_directory_path() /
                     "nop72_tape_test";
    std::filesystem::remove_all(dir);

    nop::Tape tape;
    tape.prepare(48000, 1);
    for (int i = 0; i < 2048; ++i) {
        tape.write(2, float(i) / 4096.0f);
        tape.advance();
    }
    CHECK(tape.savePcm(dir.string()));

    nop::Tape restored;
    restored.prepare(48000, 1);
    CHECK(restored.loadPcm(dir.string()));
    CHECK(restored.usedLength(2) == 2048);
    restored.setPosition(100);
    CHECK(restored.read(2) ==
          int16_t(std::lround(float(100) / 4096.0f * 32767.0f)));
    std::filesystem::remove_all(dir);
}

TEST_CASE("tape: capacity and clear") {
    nop::Tape tape;
    tape.prepare(48000, 0);
    CHECK(tape.capacity() == 0);
    CHECK(tape.read(0) == 0);
    tape.write(0, 1.0f);
    tape.advance();
    CHECK(tape.position() == 0);

    tape.prepare(48000, 1);
    tape.setPosition(int64_t(47999));
    tape.advance();
    CHECK(tape.position() == 48000);
    tape.clear();
    CHECK(tape.position() == 0);
    CHECK(tape.usedLength(0) == 0);
}

TEST_CASE("tape: varispeed advances the playhead") {
    nop::Tape tape;
    tape.prepare(48000, 10);
    tape.setPosition(0);
    tape.setSpeed(0.5f);
    for (int i = 0; i < 100; ++i) tape.advance();
    CHECK(tape.position() == 50);
    tape.setSpeed(2.0f);
    tape.setPosition(0);
    for (int i = 0; i < 100; ++i) tape.advance();
    CHECK(tape.position() == 200);
}

TEST_CASE("tape: loop wraps forward and reverse") {
    nop::Tape tape;
    tape.prepare(48000, 1);
    tape.setLoopIn(100);
    tape.setLoopOut(200);
    tape.setLoop(true);
    tape.setPosition(190);
    for (int i = 0; i < 20; ++i) tape.advance();
    CHECK(tape.position() == 110);

    tape.setReverse(true);
    tape.setPosition(199);
    for (int i = 0; i < 10; ++i) tape.advance();
    CHECK(tape.position() == 189);
    tape.setPosition(100);
    tape.advance();
    CHECK(tape.position() == 199);
}

TEST_CASE("tape: tape stop ramps to a stop") {
    nop::Tape tape;
    tape.prepare(48000, 1);
    tape.setPosition(0);
    tape.setSpeed(1.0f);
    tape.startStop();
    for (int i = 0; i < 10000 && !tape.finished(); ++i) tape.advance();
    CHECK(tape.finished());
    CHECK(tape.position() > 0);
    CHECK(tape.position() < 6000);
    tape.beginPlay();
    CHECK(!tape.finished());
}

TEST_CASE("tape: fractional read interpolates") {
    nop::Tape tape;
    tape.prepare(48000, 1);
    tape.setPosition(0);
    tape.write(0, 0.0f);
    tape.advance();
    tape.write(0, 1.0f);
    tape.setPositionExact(0.5);
    CHECK(tape.read(0) == 16384);
}

TEST_CASE("tape: lift, drop and undo") {
    nop::Tape tape;
    tape.prepare(48000, 1);
    for (int i = 0; i < 1000; ++i) {
        tape.setPosition(i);
        tape.write(0, float(i) / 1000.0f);
    }
    CHECK(tape.lift(0, 100, 200));
    CHECK(tape.clipboardLength() == 100);
    tape.setPosition(150);
    CHECK(tape.read(0) == 0);
    CHECK(tape.undo());
    tape.setPosition(150);
    CHECK(tape.read(0) != 0);

    CHECK(tape.lift(0, 100, 200));
    CHECK(tape.drop(0, 500));
    tape.setPosition(500);
    CHECK(tape.read(0) != 0);
    CHECK(tape.undo());
    tape.setPosition(500);
    CHECK(tape.read(0) != 0);
}

TEST_CASE("tape: split markers are sorted and unique") {
    nop::Tape tape;
    tape.prepare(48000, 1);
    tape.addSplit(500);
    tape.addSplit(100);
    tape.addSplit(500);
    CHECK(tape.splits().size() == 2);
    CHECK(tape.splits()[0] == 100);
    CHECK(tape.splits()[1] == 500);
}

TEST_CASE("tape: reverse recording writes before the start point") {
    nop::Tape tape;
    tape.prepare(48000, 1);
    tape.setPosition(1000);
    tape.setReverse(true);
    tape.setSpeed(1.0f);
    tape.write(0, 0.5f);
    tape.advance();
    tape.write(0, 0.25f);
    CHECK(tape.position() == 999);
    CHECK(tape.sampleAt(0, 1000) != 0);
    CHECK(tape.sampleAt(0, 999) != 0);
}

TEST_CASE("tape: sampleAt reads by absolute frame") {
    nop::Tape tape;
    tape.prepare(48000, 1);
    tape.setPosition(42);
    tape.write(0, -0.5f);
    CHECK(tape.sampleAt(0, 42) ==
          int16_t(std::lround(-0.5f * 32767.0f)));
    CHECK(tape.sampleAt(0, 43) == 0);
    CHECK(tape.sampleAt(9, 42) == 0);
}
