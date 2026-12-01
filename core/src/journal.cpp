#include "nop/journal.hpp"

#include "nop/tape.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace nop {
namespace {
constexpr char kMagic[8] = {'N', 'O', 'P', 'J', 'R', 'N', '0', '1'};

void writeU64(std::FILE* file, uint64_t value) {
    unsigned char bytes[8];
    for (int i = 0; i < 8; ++i) {
        bytes[i] = static_cast<unsigned char>((value >> (i * 8)) & 0xff);
    }
    std::fwrite(bytes, 1, 8, file);
}

void writeU16(std::FILE* file, uint16_t value) {
    const unsigned char bytes[2] = {
        static_cast<unsigned char>(value & 0xff),
        static_cast<unsigned char>((value >> 8) & 0xff)};
    std::fwrite(bytes, 1, 2, file);
}

bool readU64(std::ifstream& in, uint64_t& value) {
    unsigned char bytes[8];
    if (!in.read(reinterpret_cast<char*>(bytes), 8)) return false;
    value = 0;
    for (int i = 0; i < 8; ++i) {
        value |= uint64_t(bytes[i]) << (i * 8);
    }
    return true;
}

bool readU16(std::ifstream& in, uint16_t& value) {
    unsigned char bytes[2];
    if (!in.read(reinterpret_cast<char*>(bytes), 2)) return false;
    value = uint16_t(bytes[0]) | uint16_t(bytes[1]) << 8;
    return true;
}
}  // namespace

Journal::Journal() = default;

Journal::~Journal() { close(); }

bool Journal::open(const std::string& path) {
    close();
    m_path = path;
    m_read.store(0, std::memory_order_relaxed);
    m_write.store(0, std::memory_order_relaxed);
    m_dropped.store(0, std::memory_order_relaxed);
    if (m_path.empty()) return false;

    // A torn final entry from a crash must not hide later appended samples.
    std::error_code ec;
    if (std::filesystem::exists(m_path, ec)) {
        const auto size = std::filesystem::file_size(m_path, ec);
        bool valid = !ec && size >= sizeof(kMagic);
        if (valid) {
            std::ifstream in(m_path, std::ios::binary);
            char magic[sizeof(kMagic)]{};
            in.read(magic, sizeof(magic));
            valid = in && std::equal(std::begin(magic), std::end(magic),
                                     std::begin(kMagic));
        }
        if (!valid) {
            std::filesystem::remove(m_path, ec);
        } else {
            const auto body = size - sizeof(kMagic);
            const auto validSize =
                sizeof(kMagic) + body / 11 * 11;
            if (validSize != size) {
                std::filesystem::resize_file(m_path, validSize, ec);
            }
        }
    }

    m_running.store(true, std::memory_order_relaxed);
    m_thread = std::thread(&Journal::writerLoop, this);
    return true;
}

void Journal::close() {
    const bool wasRunning = m_running.exchange(false);
    if (m_thread.joinable()) m_thread.join();
    if (wasRunning) m_running.store(false);
}

bool Journal::reset() {
    close();
    std::error_code ec;
    std::filesystem::remove(m_path, ec);
    return open(m_path);
}

void Journal::push(int track, int64_t frame, int16_t sample) {
    if (!m_running.load(std::memory_order_relaxed)) return;
    if (track < 0 || track >= Tape::kTracks || frame < 0) return;
    const uint64_t write = m_write.load(std::memory_order_relaxed);
    const uint64_t read = m_read.load(std::memory_order_acquire);
    if (write - read >= uint64_t(kCapacity)) {
        m_dropped.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    m_ring[write % kCapacity] = Entry{sample, uint8_t(track), frame};
    m_write.store(write + 1, std::memory_order_release);
}

bool Journal::writeHeader(std::FILE* file) {
    return std::fwrite(kMagic, 1, sizeof(kMagic), file) == sizeof(kMagic);
}

void Journal::writerLoop() {
    std::FILE* file = nullptr;
    while (true) {
        const bool running = m_running.load(std::memory_order_acquire);
        const uint64_t write = m_write.load(std::memory_order_acquire);
        uint64_t read = m_read.load(std::memory_order_relaxed);
        if (!file && write != read) {
            std::error_code ec;
            std::filesystem::create_directories(
                std::filesystem::path(m_path).parent_path(), ec);
            file = std::fopen(m_path.c_str(), "ab");
            if (file) {
                std::fseek(file, 0, SEEK_END);
                if (std::ftell(file) == 0) writeHeader(file);
            }
        }
        int written = 0;
        while (file && read != write && written < 4096) {
            const Entry entry = m_ring[read % kCapacity];
            const unsigned char track = entry.track;
            std::fwrite(&track, 1, 1, file);
            writeU64(file, uint64_t(entry.frame));
            writeU16(file, uint16_t(entry.sample));
            ++read;
            ++written;
        }
        if (written > 0) {
            std::fflush(file);
            m_read.store(read, std::memory_order_release);
        }
        if (!running && read == write) break;
        if (written == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
        }
    }
    if (file) std::fclose(file);
}

bool Journal::replay(const std::string& path, Tape& tape) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    char magic[sizeof(kMagic)]{};
    if (!in.read(magic, sizeof(magic))) return false;
    if (!std::equal(std::begin(magic), std::end(magic),
                    std::begin(kMagic))) {
        return false;
    }
    bool applied = false;
    while (true) {
        unsigned char track = 0;
        if (!in.read(reinterpret_cast<char*>(&track), 1)) break;
        uint64_t frame = 0;
        uint16_t sample = 0;
        if (!readU64(in, frame) || !readU16(in, sample)) break;
        tape.applySample(int(track), int64_t(frame),
                         int16_t(sample));
        applied = true;
    }
    return applied;
}

}  // namespace nop
