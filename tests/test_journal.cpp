#include "doctest.h"

#include "nop/engine.hpp"
#include "nop/journal.hpp"
#include "nop/tape.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <vector>

namespace {
std::filesystem::path tempDir(const char* name) {
    const auto dir = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    return dir;
}
}  // namespace

TEST_CASE("journal: mirrors and replays written samples") {
    const auto dir = tempDir("nop-journal");
    const auto path = (dir / "record.journal").string();

    nop::Tape tape;
    tape.prepare(48000, 1);
    nop::Journal journal;
    REQUIRE(journal.open(path));
    journal.push(0, 10, 1234);
    journal.push(2, 11, -4321);
    journal.push(0, 12, 999);
    journal.close();
    CHECK(journal.dropped() == 0);
    CHECK(std::filesystem::exists(path));

    REQUIRE(nop::Journal::replay(path, tape));
    CHECK(tape.sampleAt(0, 10) == 1234);
    CHECK(tape.sampleAt(2, 11) == -4321);
    CHECK(tape.sampleAt(0, 12) == 999);
    CHECK(tape.usedLength(0) == 13);
    CHECK(tape.usedLength(2) == 12);
}

TEST_CASE("journal: reset removes the recovery file") {
    const auto dir = tempDir("nop-journal-reset");
    const auto path = (dir / "record.journal").string();
    nop::Journal journal;
    REQUIRE(journal.open(path));
    journal.push(1, 4, 7);
    journal.close();
    REQUIRE(std::filesystem::exists(path));
    REQUIRE(journal.open(path));
    REQUIRE(journal.reset());
    journal.close();
    CHECK_FALSE(std::filesystem::exists(path));
}

TEST_CASE("journal: missing file has nothing to recover") {
    nop::Tape tape;
    tape.prepare(48000, 1);
    CHECK_FALSE(nop::Journal::replay(
        (std::filesystem::temp_directory_path() / "nop-no-journal.journal")
            .string(),
        tape));
}

TEST_CASE("engine: journal recovers a take after a simulated crash") {
    const auto dir = tempDir("nop-journal-engine");
    int64_t recordedFrames = 0;
    {
        nop::Engine engine;
        engine.prepare(48000.0, 2.0);
        engine.setLiveLevel(1.0f);
        engine.setMasterLevel(1.0f);
        engine.setArmedTrack(0);
        REQUIRE(engine.saveProject(dir.string()));

        engine.setRecording(true);
        engine.setPlaying(true);
        engine.noteOn(69, 1.0f);
        std::vector<float> buffer(480 * 2);
        for (int block = 0; block < 20; ++block) {
            std::fill(buffer.begin(), buffer.end(), 0.0f);
            engine.render(buffer.data(), 480, 2);
        }
        recordedFrames = engine.tapeUsedLength(0);
        CHECK(recordedFrames > 4000);
        // No saveProject here: the destructor closes the journal but keeps
        // the file, which is what a force-stop leaves behind.
    }
    const auto journalPath = dir / "record.journal";
    REQUIRE(std::filesystem::exists(journalPath));

    nop::Engine restored;
    restored.prepare(48000.0, 2.0);
    REQUIRE(restored.loadProject(dir.string()));
    CHECK(restored.tapeUsedLength(0) == recordedFrames);
    bool audible = false;
    for (int64_t frame = 0; frame < recordedFrames; frame += 97) {
        if (restored.tapeSample(0, frame) != 0) {
            audible = true;
            break;
        }
    }
    CHECK(audible);
}

TEST_CASE("journal: torn tail is truncated before appending") {
    const auto dir = tempDir("nop-journal-torn");
    const auto path = (dir / "record.journal").string();
    {
        nop::Journal journal;
        REQUIRE(journal.open(path));
        journal.push(0, 1, 11);
        journal.close();
    }
    {
        std::ofstream tail(path, std::ios::binary | std::ios::app);
        tail.put('X');
        tail.put('Y');
    }
    {
        nop::Journal journal;
        REQUIRE(journal.open(path));
        journal.push(0, 2, 22);
        journal.close();
    }
    nop::Tape tape;
    tape.prepare(48000, 1);
    REQUIRE(nop::Journal::replay(path, tape));
    CHECK(tape.sampleAt(0, 1) == 11);
    CHECK(tape.sampleAt(0, 2) == 22);
}
