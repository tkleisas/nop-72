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
    tape.setPosition(47999);
    tape.advance();
    CHECK(tape.position() == 48000);
    tape.clear();
    CHECK(tape.position() == 0);
    CHECK(tape.usedLength(0) == 0);
}
