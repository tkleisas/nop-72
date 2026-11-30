#include "nop/sample.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>

namespace nop {
namespace {

uint16_t read16(const uint8_t* p) {
    return uint16_t(p[0]) | uint16_t(p[1]) << 8;
}

uint32_t read32(const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 |
           uint32_t(p[3]) << 24;
}

void write16(std::ofstream& out, uint16_t value) {
    const char bytes[2] = {char(value & 0xff), char((value >> 8) & 0xff)};
    out.write(bytes, 2);
}

void write32(std::ofstream& out, uint32_t value) {
    const char bytes[4] = {char(value & 0xff), char((value >> 8) & 0xff),
                           char((value >> 16) & 0xff),
                           char((value >> 24) & 0xff)};
    out.write(bytes, 4);
}

float decodeSample(const uint8_t* p, int format, int bits) {
    if (format == 3) {
        if (bits == 32) {
            uint32_t raw = read32(p);
            float value = 0.0f;
            std::memcpy(&value, &raw, sizeof(value));
            return std::isfinite(value) ? value : 0.0f;
        }
        return 0.0f;
    }
    switch (bits) {
        case 8:
            return (float(p[0]) - 128.0f) / 128.0f;
        case 16:
            return float(int16_t(read16(p))) / 32768.0f;
        case 24: {
            int32_t value = int32_t(p[0]) | int32_t(p[1]) << 8 |
                            int32_t(p[2]) << 16;
            if (value & 0x800000) value |= ~0xffffff;
            return float(value) / 8388608.0f;
        }
        case 32:
            return float(int32_t(read32(p))) / 2147483648.0f;
        default:
            return 0.0f;
    }
}

bool readFile(const std::string& path, std::vector<uint8_t>& bytes) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    in.seekg(0, std::ios::end);
    const auto size = in.tellg();
    if (size <= 12) return false;
    in.seekg(0, std::ios::beg);
    bytes.resize(size_t(size));
    in.read(reinterpret_cast<char*>(bytes.data()), size);
    return bool(in) || in.eof();
}

}  // namespace

bool loadWav(const std::string& path, Sample& sample, std::string* error) {
    auto fail = [&](const char* message) {
        if (error) *error = message;
        return false;
    };

    std::vector<uint8_t> bytes;
    if (!readFile(path, bytes)) return fail("cannot read file");
    if (bytes.size() < 12 || std::memcmp(bytes.data(), "RIFF", 4) != 0 ||
        std::memcmp(bytes.data() + 8, "WAVE", 4) != 0) {
        return fail("not a WAV file");
    }

    uint16_t format = 0;
    uint16_t channels = 0;
    uint32_t rate = 0;
    uint16_t bits = 0;
    const uint8_t* data = nullptr;
    size_t dataBytes = 0;

    size_t offset = 12;
    while (offset + 8 <= bytes.size()) {
        const uint8_t* header = bytes.data() + offset;
        const uint32_t chunkSize = read32(header + 4);
        const size_t body = offset + 8;
        if (body > bytes.size()) break;
        if (std::memcmp(header, "fmt ", 4) == 0 && chunkSize >= 16 &&
            body + 16 <= bytes.size()) {
            format = read16(bytes.data() + body);
            channels = read16(bytes.data() + body + 2);
            rate = read32(bytes.data() + body + 4);
            bits = read16(bytes.data() + body + 14);
            if (format == 0xfffe && chunkSize >= 40 && body + 26 <= bytes.size()) {
                format = read16(bytes.data() + body + 24);
            }
        } else if (std::memcmp(header, "data", 4) == 0) {
            data = bytes.data() + body;
            dataBytes = std::min<size_t>(chunkSize, bytes.size() - body);
            break;
        }
        offset = body + chunkSize + (chunkSize & 1u);
    }

    if (!data || channels == 0 || rate == 0) return fail("missing fmt/data");
    if (format != 1 && format != 3) return fail("unsupported WAV format");
    if (!((format == 1 && (bits == 8 || bits == 16 || bits == 24 ||
                           bits == 32)) ||
          (format == 3 && bits == 32))) {
        return fail("unsupported bit depth");
    }

    const int bytesPerSample = bits / 8;
    const size_t frameBytes = size_t(bytesPerSample) * channels;
    if (frameBytes == 0) return fail("bad frame size");
    const size_t frames = dataBytes / frameBytes;
    const double maxFrames = kMaxSampleSeconds * double(rate);
    if (double(frames) > maxFrames) return fail("sample too long");
    if (frames == 0) return fail("empty sample");

    Sample loaded;
    loaded.name = path;
    loaded.sampleRate = int(rate);
    loaded.data.resize(frames);
    for (size_t i = 0; i < frames; ++i) {
        float sum = 0.0f;
        for (int ch = 0; ch < channels; ++ch) {
            const uint8_t* p =
                data + i * frameBytes + size_t(ch) * size_t(bytesPerSample);
            sum += decodeSample(p, format, bits);
        }
        loaded.data[i] = std::clamp(sum / float(channels), -1.0f, 1.0f);
    }

    sample = std::move(loaded);
    return true;
}

bool saveWav(const std::string& path, const Sample& sample) {
    if (sample.data.empty()) return false;
    const int rate = std::clamp(sample.sampleRate, 1000, 384000);
    const uint32_t frames = uint32_t(sample.data.size());
    const uint32_t dataBytes = frames * 2;

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write("RIFF", 4);
    write32(out, 36 + dataBytes);
    out.write("WAVE", 4);
    out.write("fmt ", 4);
    write32(out, 16);
    write16(out, 1);
    write16(out, 1);
    write32(out, uint32_t(rate));
    write32(out, uint32_t(rate) * 2);
    write16(out, 2);
    write16(out, 16);
    out.write("data", 4);
    write32(out, dataBytes);
    for (float value : sample.data) {
        const float clamped = std::clamp(value, -1.0f, 1.0f);
        const int16_t pcm = int16_t(std::lround(clamped * 32767.0f));
        write16(out, uint16_t(pcm));
    }
    return bool(out);
}

}  // namespace nop
