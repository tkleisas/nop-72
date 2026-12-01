#include "doctest.h"

#include "alloc_counter.hpp"
#include "nop/engine.hpp"

#include <cmath>
#include <filesystem>
#include <vector>

namespace {

std::vector<float> renderInterleaved(nop::Engine& engine, int frames,
                                     int channels = 2) {
    std::vector<float> buffer(size_t(frames) * size_t(channels), 0.0f);
    engine.render(buffer.data(), frames, channels);
    return buffer;
}

double rms(const std::vector<float>& buffer, int channels, int startFrame = 0,
           int endFrame = -1) {
    if (endFrame < 0) endFrame = int(buffer.size() / size_t(channels));
    double sum = 0.0;
    int n = 0;
    for (int i = startFrame; i < endFrame; ++i) {
        for (int c = 0; c < channels; ++c) {
            const double s = buffer[size_t(i) * size_t(channels) + size_t(c)];
            sum += s * s;
            ++n;
        }
    }
    return n > 0 ? std::sqrt(sum / double(n)) : 0.0;
}

int risingCrossings(const std::vector<float>& buffer, int channels,
                    int startFrame = 128) {
    int rising = 0;
    float prev = buffer[size_t(startFrame) * size_t(channels)];
    for (size_t i = size_t(startFrame); i < buffer.size() / size_t(channels);
         ++i) {
        const float cur = buffer[i * size_t(channels)];
        if (prev < 0.0f && cur >= 0.0f) ++rising;
        prev = cur;
    }
    return rising;
}

void prepareFastEnvelope(nop::Engine& engine, float sustain = 1.0f) {
    engine.prepare(48000.0, 0.0);
    engine.setParam(0, 0.0f);    // FM amount
    engine.setParam(4, 0.02f);   // attack ~1 ms
    engine.setParam(5, 0.30f);   // decay ~30 ms
    engine.setParam(6, sustain); // sustain
    engine.setParam(7, 0.0f);    // release 5 ms
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
}

}  // namespace

TEST_CASE("engine: silence before note-on") {
    nop::Engine engine;
    prepareFastEnvelope(engine);
    auto buffer = renderInterleaved(engine, 512);
    for (float sample : buffer) CHECK(sample == 0.0f);
    CHECK(engine.activeVoices() == 0);
}

TEST_CASE("engine: FM carrier at A4 is 440 Hz") {
    nop::Engine engine;
    prepareFastEnvelope(engine);
    engine.setParam(1, 0.5f);  // ratio ~1.41, but amount is zero
    engine.setParam(3, 0.5f);  // detune 0
    engine.noteOn(69, 1.0f);
    auto buffer = renderInterleaved(engine, 48000);
    CHECK(engine.activeVoices() == 1);
    CHECK(engine.lastNote() == 69);
    const double hz = double(risingCrossings(buffer, 2)) /
                      (48000.0 / 48000.0);
    CHECK(hz == doctest::Approx(440.0).epsilon(0.01));
}

TEST_CASE("engine: FM amount changes the spectrum") {
    auto crossings = [](float amount) {
        nop::Engine engine;
        prepareFastEnvelope(engine);
        engine.setParam(0, amount);
        engine.setParam(1, 0.5f);
        engine.setParam(2, 0.0f);
        engine.noteOn(60, 1.0f);
        auto buffer = renderInterleaved(engine, 12000);
        return risingCrossings(buffer, 2, 1000);
    };
    const int clean = crossings(0.0f);
    const int bright = crossings(0.9f);
    CHECK(bright > clean);
}

TEST_CASE("engine: ADSR reaches sustain and releases to silence") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setParam(0, 0.0f);
    engine.setParam(4, 0.6f);  // long attack
    engine.setParam(5, 0.4f);
    engine.setParam(6, 0.5f);
    engine.setParam(7, 0.5f);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.noteOn(69, 1.0f);

    auto early = renderInterleaved(engine, 480);
    (void)renderInterleaved(engine, 4320);
    auto middle = renderInterleaved(engine, 480);
    CHECK(rms(middle, 2) > rms(early, 2));

    engine.noteOff(69);
    auto tail = renderInterleaved(engine, 48000);
    CHECK(engine.activeVoices() == 0);
    CHECK(rms(tail, 2, 40000) < 1e-5);
}

TEST_CASE("engine: live and master levels control the output") {
    nop::Engine engine;
    prepareFastEnvelope(engine);
    engine.setLiveLevel(0.0f);
    engine.noteOn(69, 1.0f);
    auto silent = renderInterleaved(engine, 4800);
    CHECK(rms(silent, 2) == doctest::Approx(0.0).epsilon(1e-6));

    engine.allNotesOff();
    (void)renderInterleaved(engine, 2048);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(0.25f);
    engine.noteOn(69, 1.0f);
    auto quiet = renderInterleaved(engine, 4800);
    CHECK(rms(quiet, 2) > 0.0);
}

TEST_CASE("engine: six voices, then steal") {
    nop::Engine engine;
    prepareFastEnvelope(engine);
    for (int note = 60; note < 66; ++note) engine.noteOn(note, 0.7f);
    (void)renderInterleaved(engine, 256);
    CHECK(engine.activeVoices() == 6);

    engine.noteOn(72, 0.7f);
    (void)renderInterleaved(engine, 256);
    CHECK(engine.activeVoices() == 6);

    engine.allNotesOff();
    (void)renderInterleaved(engine, 4096);
    CHECK(engine.activeVoices() == 0);
}

TEST_CASE("engine: records live FM to tape and plays it back") {
    nop::Engine engine;
    engine.prepare(48000.0, 1.0);
    engine.setParam(0, 0.5f);
    engine.setParam(4, 0.02f);
    engine.setParam(6, 1.0f);
    engine.setParam(7, 0.0f);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.setArmedTrack(0);
    engine.noteOn(69, 1.0f);
    engine.setRecording(true);
    auto recorded = renderInterleaved(engine, 12000);
    CHECK(engine.recording());
    CHECK(engine.tapeUsedLength(0) > 10000);
    CHECK(rms(recorded, 2) > 0.01);

    engine.setPlaying(false);
    engine.allNotesOff();
    engine.setLiveLevel(0.0f);
    (void)renderInterleaved(engine, 4096);
    engine.rewind();
    engine.setPlaying(true);
    auto played = renderInterleaved(engine, 12000);
    CHECK(rms(played, 2) > 0.005);
    CHECK(engine.tapePosition() > 0);
}

TEST_CASE("engine: tape undo restores the armed track") {
    nop::Engine engine;
    engine.prepare(48000.0, 1.0);
    engine.setParam(0, 0.0f);
    engine.setLiveLevel(1.0f);
    engine.setArmedTrack(0);
    engine.noteOn(69, 1.0f);
    engine.setRecording(true);
    (void)renderInterleaved(engine, 4800);
    engine.setPlaying(false);
    engine.setLiveLevel(0.0f);
    engine.allNotesOff();
    (void)renderInterleaved(engine, 4096);
    const int64_t used = engine.tapeUsedLength(0);
    engine.undoTape();
    CHECK(engine.tapeUsedLength(0) == 0);
    engine.rewind();
    engine.setPlaying(true);
    auto after = renderInterleaved(engine, 4096);
    CHECK(rms(after, 2) < 1e-5);
    CHECK(used > 0);
}

TEST_CASE("engine: project save/load round-trips parameters and tape") {
    const auto dir = std::filesystem::temp_directory_path() /
                     "nop72_engine_project_test";
    std::filesystem::remove_all(dir);

    nop::Engine engine;
    engine.prepare(48000.0, 1.0);
    engine.setParam(0, 0.77f);
    engine.setParam(6, 0.42f);
    engine.setTrackLevel(1, 0.33f);
    engine.setTrackPan(1, 0.5f);
    engine.setArmedTrack(2);
    engine.setLiveLevel(0.66f);
    engine.setMasterLevel(0.55f);
    engine.setTapeSpeed(0.5f);
    engine.setTapeReverse(true);
    engine.setTapeLoop(true);
    engine.setTapeLoopIn(1000);
    engine.setTapeLoopOut(9000);
    engine.setTrackMute(1, true);
    engine.setDrumParam(0, 0.25f);
    engine.setDrumParam(3, 0.75f);
    engine.noteOn(64, 1.0f);
    engine.setRecording(true);
    (void)renderInterleaved(engine, 6000);
    engine.setPlaying(false);

    CHECK(engine.saveProject(dir.string()));

    nop::Engine restored;
    restored.prepare(48000.0, 1.0);
    CHECK(restored.loadProject(dir.string()));
    CHECK(restored.param(0) == doctest::Approx(0.77f));
    CHECK(restored.param(6) == doctest::Approx(0.42f));
    CHECK(restored.trackLevel(1) == doctest::Approx(0.33f));
    CHECK(restored.trackPan(1) == doctest::Approx(0.5f));
    CHECK(restored.armedTrack() == 2);
    CHECK(restored.liveLevel() == doctest::Approx(0.66f));
    CHECK(restored.masterLevel() == doctest::Approx(0.55f));
    CHECK(restored.tapeSpeed() == doctest::Approx(0.5f));
    CHECK(restored.tapeReverse());
    CHECK(restored.tapeLoop());
    CHECK(restored.tapeLoopIn() == 1000);
    CHECK(restored.tapeLoopOut() == 9000);
    CHECK(restored.trackMute(1));
    CHECK(restored.drumParam(0) == doctest::Approx(0.25f));
    CHECK(restored.drumParam(3) == doctest::Approx(0.75f));
    CHECK(restored.tapeUsedLength(2) > 0);

    std::filesystem::remove_all(dir);
}

TEST_CASE("engine: drum pads are audible and distinct") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setInstrument(nop::Instrument::Drum);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);

    engine.noteOn(48, 1.0f);
    (void)renderInterleaved(engine, 480);
    CHECK((engine.drumActiveMask() & 1) != 0);
    auto kick = renderInterleaved(engine, 4320);
    CHECK(rms(kick, 2) > 0.001);

    engine.allNotesOff();
    (void)renderInterleaved(engine, 4096);
    engine.noteOn(49, 1.0f);
    auto snare = renderInterleaved(engine, 4800);
    CHECK(rms(snare, 2) > 0.01);
    CHECK(kick != snare);

    engine.setInstrument(nop::Instrument::Fm);
    (void)renderInterleaved(engine, 256);
    CHECK(engine.drumActiveMask() == 0);
}

TEST_CASE("engine: drum envelope is one-shot") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setInstrument(nop::Instrument::Drum);
    engine.setLiveLevel(1.0f);
    engine.setDrumParam(1, 0.0f);  // shortest decay
    engine.noteOn(48, 1.0f);
    auto hit = renderInterleaved(engine, 4800);
    CHECK(rms(hit, 2) > 0.001);
    (void)renderInterleaved(engine, 48000);
    CHECK(engine.drumActiveMask() == 0);
}

TEST_CASE("engine: muted tape tracks are silent") {
    nop::Engine engine;
    engine.prepare(48000.0, 1.0);
    engine.setParam(0, 0.5f);
    engine.setLiveLevel(0.0f);
    engine.setMasterLevel(1.0f);
    engine.setArmedTrack(0);
    engine.noteOn(69, 1.0f);
    engine.setRecording(true);
    (void)renderInterleaved(engine, 9600);
    engine.setPlaying(false);
    engine.allNotesOff();
    engine.rewind();
    engine.setTrackMute(0, true);
    engine.setPlaying(true);
    auto muted = renderInterleaved(engine, 4800);
    CHECK(rms(muted, 2) < 1e-5);
    engine.setTrackMute(0, false);
    engine.rewind();
    engine.setPlaying(true);
    auto audible = renderInterleaved(engine, 4800);
    CHECK(rms(audible, 2) > 0.001);
}

TEST_CASE("engine: render performs no allocations") {
    nop::Engine engine;
    prepareFastEnvelope(engine);
    engine.noteOn(69, 0.8f);
    std::vector<float> buffer(512 * 2, 0.0f);

    test::setAllocationCounting(true);
    for (int i = 0; i < 32; ++i) engine.render(buffer.data(), 512, 2);
    test::setAllocationCounting(false);

    CHECK(test::allocationCount() == 0);
}

TEST_CASE("engine: stereo convenience matches interleaved") {
    nop::Engine engine;
    prepareFastEnvelope(engine);
    engine.noteOn(57, 0.5f);
    constexpr int n = 1024;
    std::vector<float> left(n), right(n);
    engine.render(left.data(), right.data(), n);
    for (int i = 0; i < n; ++i) CHECK(left[i] == right[i]);
}

TEST_CASE("tape: bits crusher and break gate shape playback") {
    nop::Engine engine;
    engine.prepare(48000.0, 1.0);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.setArmedTrack(0);
    engine.setRecording(true);
    engine.noteOn(69, 1.0f);
    (void)renderInterleaved(engine, 24000);
    engine.setRecording(false);
    engine.allNotesOff();
    (void)renderInterleaved(engine, 4800);
    engine.setLiveLevel(0.0f);

    engine.setTapePosition(0);
    engine.setPlaying(true);
    const auto clean = renderInterleaved(engine, 20000);
    const double cleanRms = rms(clean, 2);
    CHECK(cleanRms > 0.001);

    engine.setTapePosition(0);
    engine.setTapeBits(0.9f);
    engine.setPlaying(true);
    const auto crushed = renderInterleaved(engine, 20000);
    int differences = 0;
    for (size_t i = 0; i < clean.size(); ++i) {
        if (std::abs(clean[i] - crushed[i]) > 1.0e-6f) ++differences;
    }
    CHECK(differences > 100);
    CHECK(rms(crushed, 2) > 0.0005);

    engine.setTapeBits(0.0f);
    engine.setTapeBreak(true);
    engine.setTapePosition(0);
    engine.setPlaying(true);
    const auto broken = renderInterleaved(engine, 20000);
    CHECK(rms(broken, 2) < cleanRms * 0.9);

    engine.setTapeBreak(false);
    engine.setTapePosition(0);
    engine.setPlaying(true);
    const auto restored = renderInterleaved(engine, 20000);
    CHECK(rms(restored, 2) > cleanRms * 0.95);
}

TEST_CASE("tape: bits and break round-trip in the project") {
    const auto dir =
        std::filesystem::temp_directory_path() / "nop-tape-fx";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);

    nop::Engine engine;
    engine.prepare(48000.0, 1.0);
    engine.setTapeBits(0.75f);
    engine.setTapeBreak(true);
    REQUIRE(engine.saveProject(dir.string()));

    nop::Engine restored;
    restored.prepare(48000.0, 1.0);
    REQUIRE(restored.loadProject(dir.string()));
    CHECK(restored.tapeBits() == doctest::Approx(0.75f));
    CHECK(restored.tapeBreak());
}
