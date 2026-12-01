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

double rmsOf(const std::vector<float>& buffer) {
    double sum = 0.0;
    for (float value : buffer) sum += double(value) * value;
    return buffer.empty() ? 0.0
                          : std::sqrt(sum / double(buffer.size()));
}

bool finite(const std::vector<float>& buffer) {
    for (float value : buffer) {
        if (!std::isfinite(value)) return false;
    }
    return true;
}

int zeroCrossings(const std::vector<float>& buffer) {
    int crossings = 0;
    float previous = 0.0f;
    for (size_t i = 0; i < buffer.size(); i += 2) {
        const float value = buffer[i];
        if ((previous <= 0.0f && value > 0.0f) ||
            (previous >= 0.0f && value < 0.0f)) {
            ++crossings;
        }
        previous = value;
    }
    return crossings;
}

}  // namespace

TEST_CASE("synth: pulse engine is audible, finite and pitched") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setInstrument(nop::Instrument::Pulse);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.setParam(0, 0.5f);
    engine.setParam(2, 0.4f);
    engine.setParam(3, 0.75f);
    engine.noteOn(69, 1.0f);  // A4

    std::vector<float> buffer;
    render(engine, 9600, buffer);
    CHECK(finite(buffer));
    CHECK(rmsOf(buffer) > 0.01);
    CHECK(zeroCrossings(buffer) > 60);

    engine.setParam(3, 1.0f);
    engine.setParam(2, 1.0f);
    engine.allNotesOff();
    engine.noteOn(36, 1.0f);
    render(engine, 9600, buffer);
    CHECK(finite(buffer));
    CHECK(rmsOf(buffer) > 0.001);
}

TEST_CASE("synth: string engine rings and decays") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setInstrument(nop::Instrument::String);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.setParam(0, 0.3f);
    engine.setParam(1, 0.6f);
    engine.setParam(3, 0.10f);
    engine.noteOn(60, 1.0f);

    std::vector<float> early;
    render(engine, 24000, early);
    CHECK(finite(early));
    const double initial = rmsOf(early);
    CHECK(initial > 0.005);

    std::vector<float> late;
    render(engine, 240000, late);
    CHECK(finite(late));
    CHECK(rmsOf(late) < initial);
    CHECK(rmsOf(late) < 0.002);
}

TEST_CASE("synth: engine mapping, banks and selection round-trip") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setSynthEngine(int(nop::SynthEngine::Fm));
    engine.setParam(0, 0.1f);
    engine.setSynthEngine(int(nop::SynthEngine::Pulse));
    CHECK(engine.synthEngine() == int(nop::SynthEngine::Pulse));
    CHECK(engine.instrument() == nop::Instrument::Pulse);
    CHECK(engine.param(0) == doctest::Approx(0.5f));
    engine.setParam(0, 0.5f);
    CHECK(engine.actual(0) == doctest::Approx(0.5f));
    engine.setParam(3, 0.0f);
    CHECK(engine.actual(3) == doctest::Approx(200.0f));

    engine.setSynthEngine(int(nop::SynthEngine::String));
    CHECK(engine.param(0) == doctest::Approx(0.35f));
    engine.setParam(3, 0.0f);
    CHECK(engine.actual(3) == doctest::Approx(0.3f));
    engine.setParam(1, 1.0f);
    CHECK(engine.actual(1) == doctest::Approx(1.0f));

    engine.setSynthEngine(int(nop::SynthEngine::Fm));
    CHECK(engine.param(0) == doctest::Approx(0.1f));
    CHECK(engine.param(1) == doctest::Approx(0.5f));
    engine.setSynthEngine(int(nop::SynthEngine::String));

    const auto dir =
        std::filesystem::temp_directory_path() / "nop-synth-project";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    REQUIRE(engine.saveProject(dir.string()));

    nop::Engine restored;
    restored.prepare(48000.0, 0.0);
    REQUIRE(restored.loadProject(dir.string()));
    CHECK(restored.synthEngine() == int(nop::SynthEngine::String));
    CHECK(restored.param(1) == doctest::Approx(1.0f));
    CHECK(restored.engineParam(int(nop::SynthEngine::Fm), 0) ==
          doctest::Approx(0.1f));
    CHECK(restored.engineParam(int(nop::SynthEngine::Pulse), 0) ==
          doctest::Approx(0.5f));
}

TEST_CASE("synth: volt VA engine is audible, filtered and stable") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setSynthEngine(int(nop::SynthEngine::Va));
    CHECK(engine.instrument() == nop::Instrument::Va);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.setParam(0, 0.65f);
    engine.setParam(1, 0.8f);
    engine.setParam(2, 0.55f);
    engine.setParam(3, 0.7f);
    engine.noteOn(57, 1.0f);

    std::vector<float> buffer;
    render(engine, 19200, buffer);
    CHECK(finite(buffer));
    CHECK(rmsOf(buffer) > 0.005);
    CHECK(zeroCrossings(buffer) > 80);

    engine.setParam(2, 0.0f);
    engine.setParam(3, 1.0f);
    render(engine, 19200, buffer);
    CHECK(finite(buffer));
    CHECK(rmsOf(buffer) > 0.0005);

    engine.setParam(2, 1.0f);
    engine.setParam(3, 1.0f);
    render(engine, 19200, buffer);
    CHECK(finite(buffer));
    CHECK(rmsOf(buffer) > 0.0005);
}

TEST_CASE("synth: volt VA mapping and bank persistence") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setSynthEngine(int(nop::SynthEngine::Va));
    CHECK(engine.synthEngine() == int(nop::SynthEngine::Va));
    CHECK(engine.instrument() == nop::Instrument::Va);
    engine.setParam(0, 0.75f);
    CHECK(engine.actual(0) == doctest::Approx(0.75f));
    engine.setParam(1, 1.0f);
    CHECK(engine.actual(1) == doctest::Approx(0.5f));
    engine.setParam(2, 0.0f);
    CHECK(engine.actual(2) == doctest::Approx(40.0f));
    engine.setParam(2, 1.0f);
    CHECK(engine.actual(2) == doctest::Approx(18000.0f));
    engine.setParam(3, 0.42f);
    CHECK(engine.actual(3) == doctest::Approx(0.42f));

    const auto dir =
        std::filesystem::temp_directory_path() / "nop-volt-project";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    REQUIRE(engine.saveProject(dir.string()));

    nop::Engine restored;
    restored.prepare(48000.0, 0.0);
    REQUIRE(restored.loadProject(dir.string()));
    CHECK(restored.synthEngine() == int(nop::SynthEngine::Va));
    CHECK(restored.param(0) == doctest::Approx(0.75f));
    CHECK(restored.param(2) == doctest::Approx(1.0f));
    CHECK(restored.param(3) == doctest::Approx(0.42f));
}

TEST_CASE("synth: wave, cluster and noise are audible and distinct") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    std::vector<float> previous;
    for (int kind : {int(nop::SynthEngine::Wave),
                     int(nop::SynthEngine::Cluster),
                     int(nop::SynthEngine::Noise)}) {
        engine.allNotesOff();
        (void)render(engine, 4800, previous);
        engine.setSynthEngine(kind);
        engine.noteOn(60, 1.0f);
        std::vector<float> buffer;
        render(engine, 12000, buffer);
        CHECK(finite(buffer));
        CHECK(rmsOf(buffer) > 0.001);
        if (!previous.empty()) {
            bool different = false;
            for (size_t i = 0; i < buffer.size(); ++i) {
                if (std::abs(buffer[i] - previous[i]) > 1.0e-6f) {
                    different = true;
                    break;
                }
            }
            CHECK(different);
        }
        previous = buffer;
        engine.noteOff(60);
    }
}

TEST_CASE("synth: wave, cluster and noise mappings") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setSynthEngine(int(nop::SynthEngine::Wave));
    engine.setParam(1, 1.0f);
    CHECK(engine.actual(1) == doctest::Approx(0.35f));
    engine.setParam(3, 0.0f);
    CHECK(engine.actual(3) == doctest::Approx(200.0f));

    engine.setSynthEngine(int(nop::SynthEngine::Cluster));
    engine.setParam(1, 1.0f);
    CHECK(engine.actual(1) == doctest::Approx(1.0f));
    engine.setParam(3, 0.5f);
    CHECK(engine.actual(3) == doctest::Approx(0.5f));

    engine.setSynthEngine(int(nop::SynthEngine::Noise));
    engine.setParam(3, 0.0f);
    CHECK(engine.actual(3) == doctest::Approx(0.1f));
    engine.setParam(2, 0.0f);
    CHECK(engine.actual(2) == doctest::Approx(200.0f));
}

TEST_CASE("synth: wave and noise banks persist independently") {
    const auto dir =
        std::filesystem::temp_directory_path() / "nop-new-engines";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);

    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setSynthEngine(int(nop::SynthEngine::Wave));
    engine.setParam(0, 0.71f);
    engine.setSynthEngine(int(nop::SynthEngine::Noise));
    engine.setParam(3, 0.22f);
    REQUIRE(engine.saveProject(dir.string()));

    nop::Engine restored;
    restored.prepare(48000.0, 0.0);
    REQUIRE(restored.loadProject(dir.string()));
    CHECK(restored.synthEngine() == int(nop::SynthEngine::Noise));
    CHECK(restored.param(3) == doctest::Approx(0.22f));
    CHECK(restored.engineParam(int(nop::SynthEngine::Wave), 0) ==
          doctest::Approx(0.71f));
}

TEST_CASE("fx: delay, chorus, drive and bitcrush are distinct and banks persist") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.noteOn(69, 1.0f);

    std::vector<float> previous;
    for (int type : {int(nop::InsertFx::Delay),
                     int(nop::InsertFx::Chorus),
                     int(nop::InsertFx::Drive),
                     int(nop::InsertFx::Bitcrush)}) {
        engine.setFxType(type);
        std::vector<float> buffer;
        render(engine, 9600, buffer);
        CHECK(finite(buffer));
        CHECK(rmsOf(buffer) > 0.001);
        if (!previous.empty()) {
            bool different = false;
            for (size_t i = 0; i < buffer.size(); ++i) {
                if (std::abs(buffer[i] - previous[i]) > 1.0e-6f) {
                    different = true;
                    break;
                }
            }
            CHECK(different);
        }
        previous = buffer;
    }

    engine.setFxType(int(nop::InsertFx::Chorus));
    engine.setParam(8, 0.62f);
    engine.setFxType(int(nop::InsertFx::Drive));
    engine.setParam(8, 0.91f);
    engine.setFxType(int(nop::InsertFx::Bitcrush));
    engine.setParam(8, 0.33f);
    engine.setParam(9, 0.77f);
    engine.setFxType(int(nop::InsertFx::Chorus));
    CHECK(engine.fxType() == int(nop::InsertFx::Chorus));
    CHECK(engine.param(8) == doctest::Approx(0.62f));

    const auto dir =
        std::filesystem::temp_directory_path() / "nop-fx-project";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    REQUIRE(engine.saveProject(dir.string()));

    nop::Engine restored;
    restored.prepare(48000.0, 0.0);
    REQUIRE(restored.loadProject(dir.string()));
    CHECK(restored.fxType() == int(nop::InsertFx::Chorus));
    CHECK(restored.param(8) == doctest::Approx(0.62f));
    restored.setFxType(int(nop::InsertFx::Drive));
    CHECK(restored.param(8) == doctest::Approx(0.91f));
    restored.setFxType(int(nop::InsertFx::Bitcrush));
    CHECK(restored.param(8) == doctest::Approx(0.33f));
    CHECK(restored.param(9) == doctest::Approx(0.77f));
}
