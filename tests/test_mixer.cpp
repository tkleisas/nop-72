#include "doctest.h"

#include "nop/engine.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <vector>

namespace {

void render(nop::Engine& engine, int frames, std::vector<float>& buffer) {
    buffer.assign(size_t(frames) * 2, 0.0f);
    engine.render(buffer.data(), frames, 2);
}

bool finite(const std::vector<float>& buffer) {
    for (float value : buffer) {
        if (!std::isfinite(value)) return false;
    }
    return true;
}

}  // namespace

TEST_CASE("mixer: solo overrides mute and silences other tracks") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    CHECK(engine.trackAudible(0));
    CHECK(engine.trackAudible(1));

    engine.setTrackSolo(0, true);
    CHECK(engine.trackAudible(0));
    CHECK_FALSE(engine.trackAudible(1));
    CHECK_FALSE(engine.trackAudible(2));

    engine.setTrackSolo(1, true);
    CHECK(engine.trackAudible(0));
    CHECK(engine.trackAudible(1));
    CHECK_FALSE(engine.trackAudible(2));

    engine.setTrackSolo(0, false);
    CHECK_FALSE(engine.trackAudible(0));
    CHECK(engine.trackAudible(1));

    engine.setTrackMute(1, true);
    CHECK(engine.trackAudible(1));  // solo wins over mute

    engine.setTrackSolo(0, false);
    engine.setTrackSolo(1, false);
    CHECK(engine.trackAudible(0));
    CHECK_FALSE(engine.trackAudible(1));
    CHECK(engine.trackAudible(2));
}

TEST_CASE("mixer: eq defaults, clamping and master parameters") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    for (int t = 0; t < nop::Engine::kTracks; ++t) {
        CHECK(engine.trackEq(t) == doctest::Approx(0.5f));
    }
    engine.setTrackEq(2, -1.0f);
    CHECK(engine.trackEq(2) == doctest::Approx(0.0f));
    engine.setTrackEq(2, 2.0f);
    CHECK(engine.trackEq(2) == doctest::Approx(1.0f));

    engine.setMasterDrive(0.5f);
    engine.setCompressorThreshold(0.25f);
    engine.setCompressorRatio(0.75f);
    CHECK(engine.masterDrive() == doctest::Approx(0.5f));
    CHECK(engine.compressorThreshold() == doctest::Approx(0.25f));
    CHECK(engine.compressorRatio() == doctest::Approx(0.75f));
}

TEST_CASE("mixer: live output feeds the master meter") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.noteOn(69, 1.0f);

    std::vector<float> buffer;
    render(engine, 960, buffer);
    CHECK(finite(buffer));
    CHECK(engine.masterMeter() > 0.001f);
    CHECK(engine.trackMeter(0) == doctest::Approx(0.0f));
}

TEST_CASE("mixer: tape track meters follow playback") {
    nop::Engine engine;
    engine.prepare(48000.0, 1.0);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.setArmedTrack(0);
    engine.setRecording(true);
    engine.setPlaying(true);
    engine.noteOn(69, 1.0f);

    std::vector<float> buffer;
    render(engine, 9600, buffer);
    engine.noteOff(69);
    engine.setRecording(false);
    engine.setPlaying(false);
    engine.setTapePosition(0);
    engine.setPlaying(true);
    render(engine, 960, buffer);
    CHECK(engine.trackMeter(0) > 0.001f);

    engine.setTrackSolo(1, true);
    for (int block = 0; block < 80; ++block) {
        render(engine, 480, buffer);
    }
    CHECK(engine.trackMeter(0) < 0.001f);
}

TEST_CASE("mixer: drive and compressor stay finite and report reduction") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.setMasterDrive(1.0f);
    engine.setCompressorThreshold(0.0f);  // -24 dB
    engine.setCompressorRatio(1.0f);      // 8:1
    engine.setParam(0, 1.0f);             // bright FM
    engine.noteOn(69, 1.0f);

    std::vector<float> buffer;
    for (int block = 0; block < 12; ++block) {
        render(engine, 960, buffer);
        CHECK(finite(buffer));
        for (float value : buffer) {
            CHECK(std::abs(value) <= 1.0f);
        }
    }
    CHECK(engine.gainReduction() > 0.01f);
    CHECK(engine.masterMeter() > 0.001f);
}

TEST_CASE("mixer: solo, eq and master settings round-trip") {
    const auto dir =
        std::filesystem::temp_directory_path() / "nop-mixer-project";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);

    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setTrackMute(1, true);
    engine.setTrackSolo(2, true);
    engine.setTrackEq(0, 0.1f);
    engine.setTrackEq(3, 0.9f);
    engine.setMasterDrive(0.6f);
    engine.setCompressorThreshold(0.3f);
    engine.setCompressorRatio(0.8f);
    REQUIRE(engine.saveProject(dir.string()));

    nop::Engine restored;
    restored.prepare(48000.0, 0.0);
    REQUIRE(restored.loadProject(dir.string()));
    CHECK(restored.trackMute(1));
    CHECK(restored.trackSolo(2));
    CHECK(restored.trackEq(0) == doctest::Approx(0.1f));
    CHECK(restored.trackEq(3) == doctest::Approx(0.9f));
    CHECK(restored.masterDrive() == doctest::Approx(0.6f));
    CHECK(restored.compressorThreshold() == doctest::Approx(0.3f));
    CHECK(restored.compressorRatio() == doctest::Approx(0.8f));
}
