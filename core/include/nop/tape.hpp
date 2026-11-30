#pragma once

// Four-track mono tape. The audio thread reads/writes at the playhead; the
// UI reads position and used lengths through atomics. PCM is stored as raw
// int16 little-endian files beside the project JSON.

#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace nop {

class Tape {
public:
    static constexpr int kTracks = 4;

    Tape();

    void prepare(int sampleRate, int seconds);
    void clear();

    bool ready() const { return m_capacity > 0; }
    int sampleRate() const { return m_sampleRate; }
    int64_t capacity() const { return m_capacity; }
    int64_t position() const {
        return m_position.load(std::memory_order_relaxed);
    }
    void setPosition(int64_t frame);

    int64_t usedLength(int track) const;
    int16_t read(int track) const;
    void write(int track, float sample);
    void advance();

    void beginUndoSnapshot(int track);
    bool undo();
    bool canUndo() const { return m_hasUndo; }

    bool savePcm(const std::string& directory) const;
    bool loadPcm(const std::string& directory);

private:
    int m_sampleRate = 48000;
    int64_t m_capacity = 0;
    std::array<std::vector<int16_t>, kTracks> m_tracks;
    std::array<std::atomic<int64_t>, kTracks> m_used;
    std::atomic<int64_t> m_position{0};

    std::vector<int16_t> m_undo;
    int m_undoTrack = -1;
    int64_t m_undoUsed = 0;
    bool m_hasUndo = false;
};

}  // namespace nop
