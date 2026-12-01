#pragma once

// Four-track mono tape. The audio thread reads/writes at the playhead; the
// UI reads position and used lengths through atomics. PCM is stored as raw
// int16 little-endian files beside the project JSON.

#include <array>
#include <atomic>
#include <cmath>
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
        return int64_t(std::floor(
            m_position.load(std::memory_order_relaxed)));
    }
    double positionExact() const {
        return m_position.load(std::memory_order_relaxed);
    }
    void setPosition(int64_t frame);
    void setPositionExact(double frame);

    void setSpeed(float speed);
    float speed() const {
        return m_speed.load(std::memory_order_relaxed);
    }
    void beginPlay();
    void setReverse(bool reverse);
    bool reverse() const {
        return m_reverse.load(std::memory_order_relaxed);
    }
    void setLoop(bool loop);
    bool loop() const {
        return m_loop.load(std::memory_order_relaxed);
    }
    void setLoopIn(int64_t frame);
    void setLoopOut(int64_t frame);
    int64_t loopIn() const {
        return m_loopIn.load(std::memory_order_relaxed);
    }
    int64_t loopOut() const {
        return m_loopOut.load(std::memory_order_relaxed);
    }
    void startStop();
    bool finished() const {
        return m_finished.load(std::memory_order_relaxed);
    }

    int64_t usedLength(int track) const;
    int16_t read(int track) const;
    int16_t sampleAt(int track, int64_t frame) const;
    struct WrittenSample {
        int64_t frame = -1;
        int16_t value = 0;
    };
    WrittenSample write(int track, float sample);
    void applySample(int track, int64_t frame, int16_t value);
    void advance();

    bool lift(int track, int64_t start, int64_t end);
    bool drop(int track, int64_t at);
    bool hasClipboard() const { return !m_clipboard.empty(); }
    int64_t clipboardLength() const { return int64_t(m_clipboard.size()); }
    void addSplit(int64_t frame);
    void clearSplits() { m_splits.clear(); }
    const std::vector<int64_t>& splits() const { return m_splits; }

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
    std::atomic<double> m_position{0.0};
    std::atomic<float> m_speed{1.0f};
    std::atomic<bool> m_reverse{false};
    std::atomic<bool> m_loop{false};
    std::atomic<int64_t> m_loopIn{0};
    std::atomic<int64_t> m_loopOut{0};
    std::atomic<bool> m_stopRequested{false};
    std::atomic<bool> m_finished{false};
    bool m_stopping = false;
    float m_stopRamp = 1.0f;

    std::vector<int16_t> m_clipboard;
    std::vector<int64_t> m_splits;
    std::vector<int16_t> m_undo;
    int m_undoTrack = -1;
    int64_t m_undoUsed = 0;
    bool m_hasUndo = false;
};

}  // namespace nop
