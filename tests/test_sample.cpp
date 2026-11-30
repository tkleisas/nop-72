#include "doctest.h"

#include "nop/engine.hpp"
#include "nop/sample.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

std::filesystem::path tempDir(const char* name) {
    const auto dir = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    return dir;
}

void put16(std::ofstream& out, uint16_t value) {
    const char bytes[2] = {char(value & 0xff), char((value >> 8) & 0xff)};
    out.write(bytes, 2);
}

void put32(std::ofstream& out, uint32_t value) {
    const char bytes[4] = {char(value & 0xff), char((value >> 8) & 0xff),
                           char((value >> 16) & 0xff),
                           char((value >> 24) & 0xff)};
    out.write(bytes, 4);
}

// Writes a tiny PCM WAV with the given interleaved samples.
void writeWav(const std::filesystem::path& path, int channels, int bits,
              int rate, const std::vector<int32_t>& samples,
              int format = 1) {
    const int bytesPerSample = bits / 8;
    const uint32_t dataBytes =
        uint32_t(samples.size() * size_t(bytesPerSample));
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write("RIFF", 4);
    put32(out, 36 + dataBytes);
    out.write("WAVE", 4);
    out.write("fmt ", 4);
    put32(out, 16);
    put16(out, uint16_t(format));
    put16(out, uint16_t(channels));
    put32(out, uint32_t(rate));
    put32(out, uint32_t(rate * channels * bytesPerSample));
    put16(out, uint16_t(channels * bytesPerSample));
    put16(out, uint16_t(bits));
    out.write("data", 4);
    put32(out, dataBytes);
    for (int32_t value : samples) {
        switch (bits) {
            case 8: {
                const char byte = char(uint8_t(value + 128));
                out.write(&byte, 1);
                break;
            }
            case 16:
                put16(out, uint16_t(int16_t(value)));
                break;
            case 24: {
                const char bytes[3] = {char(value & 0xff),
                                       char((value >> 8) & 0xff),
                                       char((value >> 16) & 0xff)};
                out.write(bytes, 3);
                break;
            }
            case 32:
                put32(out, uint32_t(value));
                break;
            default:
                break;
        }
    }
}

}  // namespace

TEST_CASE("wav: loads 16-bit mono") {
    const auto dir = tempDir("nop-sample-16");
    const auto path = dir / "ramp.wav";
    writeWav(path, 1, 16, 48000, {0, 16384, -16384, 32767});

    nop::Sample sample;
    std::string error;
    REQUIRE(nop::loadWav(path.string(), sample, &error));
    CHECK(error.empty());
    CHECK(sample.sampleRate == 48000);
    CHECK(sample.frames() == 4);
    CHECK(sample.data[0] == doctest::Approx(0.0f));
    CHECK(sample.data[1] == doctest::Approx(0.5f));
    CHECK(sample.data[2] == doctest::Approx(-0.5f));
    CHECK(sample.data[3] == doctest::Approx(32767.0f / 32768.0f));
}

TEST_CASE("wav: downmixes stereo and sign-extends 24-bit") {
    const auto dir = tempDir("nop-sample-stereo");
    const auto path = dir / "stereo.wav";
    writeWav(path, 2, 24, 44100,
             {0x400000, 0, -0x400000, 0, 0x7fffff, 0x7fffff});

    nop::Sample sample;
    REQUIRE(nop::loadWav(path.string(), sample));
    CHECK(sample.sampleRate == 44100);
    CHECK(sample.frames() == 3);
    CHECK(sample.data[0] == doctest::Approx(0.25f));
    CHECK(sample.data[1] == doctest::Approx(-0.25f));
    CHECK(sample.data[2] == doctest::Approx(1.0f));
}

TEST_CASE("wav: loads 32-bit float") {
    const auto dir = tempDir("nop-sample-float");
    const auto path = dir / "float.wav";
    const std::vector<int32_t> bits = {0, int32_t(0x3f000000u),
                                       int32_t(0xbf000000u),
                                       int32_t(0x3f800000u)};
    writeWav(path, 1, 32, 48000, bits, 3);

    nop::Sample sample;
    REQUIRE(nop::loadWav(path.string(), sample));
    CHECK(sample.data[0] == doctest::Approx(0.0f));
    CHECK(sample.data[1] == doctest::Approx(0.5f));
    CHECK(sample.data[2] == doctest::Approx(-0.5f));
    CHECK(sample.data[3] == doctest::Approx(1.0f));
}

TEST_CASE("wav: rejects malformed data") {
    const auto dir = tempDir("nop-sample-bad");
    const auto path = dir / "bad.wav";
    std::ofstream out(path, std::ios::binary);
    out << "NOT A WAV FILE";
    out.close();

    nop::Sample sample;
    std::string error;
    CHECK_FALSE(nop::loadWav(path.string(), sample, &error));
    CHECK_FALSE(error.empty());
}

TEST_CASE("wav: save/load round-trip") {
    const auto dir = tempDir("nop-sample-save");
    const auto path = dir / "saved.wav";
    nop::Sample original;
    original.name = "saved";
    original.sampleRate = 48000;
    original.data = {0.0f, 0.25f, -0.25f, 0.5f};
    REQUIRE(nop::saveWav(path.string(), original));

    nop::Sample loaded;
    REQUIRE(nop::loadWav(path.string(), loaded));
    REQUIRE(loaded.frames() == original.frames());
    for (size_t i = 0; i < original.data.size(); ++i) {
        CHECK(loaded.data[i] == doctest::Approx(original.data[i]).epsilon(
                                    0.001));
    }
}

TEST_CASE("engine: sample pad plays and persists in the project") {
    const auto dir = tempDir("nop-sample-engine");
    const auto path = dir / "hit.wav";
    std::vector<int32_t> pcm(4800);
    for (size_t i = 0; i < pcm.size(); ++i) {
        pcm[i] = int32_t(12000.0 * std::sin(double(i) * 0.08));
    }
    writeWav(path, 1, 16, 48000, pcm);

    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    std::string error;
    REQUIRE(engine.loadDrumSample(0, path.string(), &error));
    CHECK(engine.drumSampleLoaded(0));
    CHECK(engine.drumSampleCount() == 1);
    CHECK(engine.drumSampleName(0) == "hit.wav");

    engine.setInstrument(nop::Instrument::Drum);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.setParam(0, 1.0f);
    engine.noteOn(48, 1.0f);
    std::vector<float> buffer(960 * 2);
    double sum = 0.0;
    for (int block = 0; block < 4; ++block) {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        engine.render(buffer.data(), 960, 2);
        for (float value : buffer) sum += double(value) * value;
    }
    CHECK(std::sqrt(sum / double(buffer.size() * 4)) > 0.01);

    engine.noteOn(48, 1.0f);
    (void)engine.tapeUsedLength(0);
    engine.setTapePosition(0);
    REQUIRE(engine.saveProject(dir.string()));

    nop::Engine restored;
    restored.prepare(48000.0, 0.0);
    REQUIRE(restored.loadProject(dir.string()));
    CHECK(restored.drumSampleLoaded(0));
    CHECK(restored.drumSampleCount() == 1);
    CHECK(restored.drumSampleName(0) == "hit.wav");

    restored.clearDrumSample(0);
    CHECK_FALSE(restored.drumSampleLoaded(0));
}

TEST_CASE("engine: sample pad stops at the end of the sample") {
    const auto dir = tempDir("nop-sample-end");
    const auto path = dir / "short.wav";
    writeWav(path, 1, 16, 48000, std::vector<int32_t>(480, 8000));

    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    REQUIRE(engine.loadDrumSample(0, path.string()));
    engine.setInstrument(nop::Instrument::Drum);
    engine.setParam(0, 1.0f);
    engine.noteOn(48, 1.0f);
    std::vector<float> buffer(960 * 2);
    engine.render(buffer.data(), 960, 2);
    engine.render(buffer.data(), 960, 2);
    CHECK(engine.drumActiveMask() == 0);
}
