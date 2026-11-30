#include "doctest.h"

#include "alloc_counter.hpp"
#include "nop/engine.hpp"

#include <cmath>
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

double estimateHz(const std::vector<float>& buffer, int channels,
                  int sampleRate) {
    int rising = 0;
    float prev = buffer[128 * size_t(channels)];
    for (size_t i = 128; i < buffer.size() / size_t(channels); ++i) {
        const float cur = buffer[i * size_t(channels)];
        if (prev < 0.0f && cur >= 0.0f) ++rising;
        prev = cur;
    }
    const double seconds = double(buffer.size() / size_t(channels) - 128) /
                           double(sampleRate);
    return double(rising) / seconds;
}

}  // namespace

TEST_CASE("engine: silence before note-on") {
    nop::Engine engine;
    engine.prepare(48000.0);
    auto buffer = renderInterleaved(engine, 512);
    for (float sample : buffer) CHECK(sample == 0.0f);
    CHECK(engine.activeVoices() == 0);
}

TEST_CASE("engine: A4 renders at 440 Hz") {
    nop::Engine engine;
    engine.prepare(48000.0);
    engine.setParam(nop::Engine::ParamLevel, 1.0f);
    engine.setParam(nop::Engine::ParamAttack, 0.001f);
    engine.noteOn(69, 1.0f);

    auto buffer = renderInterleaved(engine, 48000);
    CHECK(engine.activeVoices() == 1);
    CHECK(engine.lastNote() == 69);

    const double hz = estimateHz(buffer, 2, 48000);
    CHECK(hz == doctest::Approx(440.0).epsilon(0.01));
}

TEST_CASE("engine: note-off releases to silence") {
    nop::Engine engine;
    engine.prepare(48000.0);
    engine.setParam(nop::Engine::ParamRelease, 0.08f);
    engine.noteOn(69, 1.0f);
    (void)renderInterleaved(engine, 9600);
    engine.noteOff(69);
    auto tail = renderInterleaved(engine, 24000);
    CHECK(engine.activeVoices() == 0);

    const int n = int(tail.size() / 2);
    for (int i = n - 256; i < n; ++i) {
        CHECK(std::abs(tail[size_t(i) * 2]) < 1e-6f);
    }
}

TEST_CASE("engine: level scales output linearly") {
    auto measure = [](float level) {
        nop::Engine engine;
        engine.prepare(48000.0);
        engine.setParam(nop::Engine::ParamLevel, level);
        engine.setParam(nop::Engine::ParamAttack, 0.001f);
        engine.noteOn(69, 1.0f);
        auto buffer = renderInterleaved(engine, 9600);
        return rms(buffer, 2, 2400);
    };

    const double loud = measure(1.0f);
    const double quiet = measure(0.5f);
    CHECK(quiet > 0.0);
    CHECK(loud / quiet == doctest::Approx(2.0).epsilon(0.02));
}

TEST_CASE("engine: parameters clamp to their ranges") {
    nop::Engine engine;
    engine.setParam(nop::Engine::ParamPitch, 100.0f);
    engine.setParam(nop::Engine::ParamLevel, 2.0f);
    engine.setParam(nop::Engine::ParamAttack, -1.0f);
    engine.setParam(nop::Engine::ParamRelease, 0.0f);

    CHECK(engine.param(nop::Engine::ParamPitch) == 24.0f);
    CHECK(engine.param(nop::Engine::ParamLevel) == 1.0f);
    CHECK(engine.param(nop::Engine::ParamAttack) == 0.001f);
    CHECK(engine.param(nop::Engine::ParamRelease) == 0.005f);
}

TEST_CASE("engine: six voices, then steal") {
    nop::Engine engine;
    engine.prepare(48000.0);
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

TEST_CASE("engine: render performs no allocations") {
    nop::Engine engine;
    engine.prepare(48000.0);
    engine.noteOn(69, 0.8f);
    std::vector<float> buffer(512 * 2, 0.0f);

    test::setAllocationCounting(true);
    for (int i = 0; i < 32; ++i) engine.render(buffer.data(), 512, 2);
    test::setAllocationCounting(false);

    CHECK(test::allocationCount() == 0);
}

TEST_CASE("engine: stereo convenience matches interleaved") {
    nop::Engine engine;
    engine.prepare(44100.0);
    engine.noteOn(57, 0.5f);
    constexpr int n = 1024;
    std::vector<float> left(n), right(n);
    engine.render(left.data(), right.data(), n);
    for (int i = 0; i < n; ++i) CHECK(left[i] == right[i]);
}
