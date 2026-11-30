#pragma once

// Minimal WAV sample support. PCM 8/16/24/32-bit, IEEE float 32-bit, mono or
// multi-channel (downmixed to mono). No external dependencies.

#include <cstdint>
#include <string>
#include <vector>

namespace nop {

struct Sample {
    std::string name;
    int sampleRate = 48000;
    std::vector<float> data;

    bool empty() const { return data.empty(); }
    int64_t frames() const { return int64_t(data.size()); }
};

// Loads the first audio stream of a RIFF/WAVE file. Returns false on malformed
// input, unsupported formats, or samples longer than kMaxSampleSeconds.
bool loadWav(const std::string& path, Sample& sample,
             std::string* error = nullptr);

// Writes 16-bit mono PCM. Returns false when the sample is empty or the file
// cannot be created.
bool saveWav(const std::string& path, const Sample& sample);

// 10 seconds at the source rate, enough for drum kits and short phrases.
constexpr double kMaxSampleSeconds = 10.0;

}  // namespace nop
