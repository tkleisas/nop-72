#pragma once

// Crash-safe recording journal. The audio thread pushes written tape samples
// into a lock-free ring; a background thread appends them to a small binary
// file. A clean project save removes the journal.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <string>
#include <thread>

namespace nop {

class Tape;

class Journal {
public:
    static constexpr int kCapacity = 1 << 16;

    struct Entry {
        int16_t sample = 0;
        uint8_t track = 0;
        int64_t frame = 0;
    };

    Journal();
    ~Journal();
    Journal(const Journal&) = delete;
    Journal& operator=(const Journal&) = delete;

    bool open(const std::string& path);
    void close();
    bool reset();  // close, remove the file and reopen
    bool active() const {
        return m_running.load(std::memory_order_relaxed);
    }
    void push(int track, int64_t frame, int16_t sample);
    uint64_t dropped() const {
        return m_dropped.load(std::memory_order_relaxed);
    }

    // Applies all complete entries from a journal file to the tape. Returns
    // false when there is nothing to recover.
    static bool replay(const std::string& path, Tape& tape);

private:
    void writerLoop();
    static bool writeHeader(std::FILE* file);

    std::string m_path;
    std::atomic<bool> m_running{false};
    std::atomic<uint64_t> m_write{0};
    std::atomic<uint64_t> m_read{0};
    std::atomic<uint64_t> m_dropped{0};
    Entry m_ring[kCapacity]{};
    std::thread m_thread;
};

}  // namespace nop
