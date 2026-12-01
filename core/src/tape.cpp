#include "nop/tape.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace nop {

Tape::Tape() {
    for (auto& used : m_used) used.store(0, std::memory_order_relaxed);
}

void Tape::prepare(int sampleRate, int seconds) {
    m_sampleRate = sampleRate > 0 ? sampleRate : 48000;
    const int64_t capacity =
        std::max(0, seconds) * int64_t(m_sampleRate);
    if (capacity != m_capacity) {
        m_capacity = capacity;
        for (auto& track : m_tracks) {
            track.assign(size_t(capacity), 0);
        }
    } else {
        for (auto& track : m_tracks) std::fill(track.begin(), track.end(), 0);
    }
    for (auto& used : m_used) used.store(0, std::memory_order_relaxed);
    m_position.store(0.0, std::memory_order_relaxed);
    m_speed.store(1.0f, std::memory_order_relaxed);
    m_reverse.store(false, std::memory_order_relaxed);
    m_loop.store(false, std::memory_order_relaxed);
    m_loopIn.store(0, std::memory_order_relaxed);
    m_loopOut.store(m_capacity, std::memory_order_relaxed);
    m_stopRequested.store(false, std::memory_order_relaxed);
    m_finished.store(false, std::memory_order_relaxed);
    m_stopping = false;
    m_stopRamp = 1.0f;
    m_undo.clear();
    m_undoTrack = -1;
    m_undoUsed = 0;
    m_hasUndo = false;
    m_clipboard.clear();
    m_splits.clear();
}

void Tape::clear() {
    for (auto& track : m_tracks) std::fill(track.begin(), track.end(), 0);
    for (auto& used : m_used) used.store(0, std::memory_order_relaxed);
    m_position.store(0.0, std::memory_order_relaxed);
    m_stopRequested.store(false, std::memory_order_relaxed);
    m_finished.store(false, std::memory_order_relaxed);
    m_stopping = false;
    m_stopRamp = 1.0f;
    m_loopIn.store(0, std::memory_order_relaxed);
    m_loopOut.store(m_capacity, std::memory_order_relaxed);
    m_undo.clear();
    m_undoTrack = -1;
    m_undoUsed = 0;
    m_hasUndo = false;
    m_splits.clear();
}

void Tape::setPosition(int64_t frame) {
    setPositionExact(double(frame));
}

void Tape::setPositionExact(double frame) {
    m_position.store(std::clamp(frame, 0.0, double(m_capacity)),
                     std::memory_order_relaxed);
    m_finished.store(false, std::memory_order_relaxed);
    m_stopping = false;
    m_stopRamp = 1.0f;
    m_stopRequested.store(false, std::memory_order_relaxed);
}

void Tape::setSpeed(float speed) {
    m_speed.store(std::clamp(speed, 0.25f, 2.0f),
                  std::memory_order_relaxed);
}

void Tape::beginPlay() {
    m_finished.store(false, std::memory_order_relaxed);
    m_stopping = false;
    m_stopRamp = 1.0f;
    m_stopRequested.store(false, std::memory_order_relaxed);
}

void Tape::setReverse(bool reverse) {
    m_reverse.store(reverse, std::memory_order_relaxed);
}

void Tape::setLoop(bool loop) {
    m_loop.store(loop, std::memory_order_relaxed);
}

void Tape::setLoopIn(int64_t frame) {
    m_loopIn.store(std::clamp<int64_t>(frame, 0, m_capacity),
                   std::memory_order_relaxed);
}

void Tape::setLoopOut(int64_t frame) {
    m_loopOut.store(std::clamp<int64_t>(frame, 0, m_capacity),
                    std::memory_order_relaxed);
}

void Tape::startStop() {
    m_stopRequested.store(true, std::memory_order_relaxed);
}

int64_t Tape::usedLength(int track) const {
    if (track < 0 || track >= kTracks) return 0;
    return m_used[track].load(std::memory_order_relaxed);
}

int16_t Tape::sampleAt(int track, int64_t frame) const {
    if (track < 0 || track >= kTracks || frame < 0 || frame >= m_capacity) {
        return 0;
    }
    return m_tracks[track][size_t(frame)];
}

int16_t Tape::read(int track) const {
    if (track < 0 || track >= kTracks || m_capacity <= 0) return 0;
    const double exact = m_position.load(std::memory_order_relaxed);
    if (exact < 0.0 || exact >= double(m_capacity)) return 0;
    const int64_t p0 = int64_t(std::floor(exact));
    const float frac = float(exact - double(p0));
    const int16_t a = m_tracks[track][size_t(p0)];
    if (frac <= 0.0f || p0 + 1 >= m_capacity) return a;
    const int16_t b = m_tracks[track][size_t(p0 + 1)];
    const float mixed = float(a) + (float(b) - float(a)) * frac;
    return int16_t(std::lround(mixed));
}

Tape::WrittenSample Tape::write(int track, float sample) {
    WrittenSample written;
    if (track < 0 || track >= kTracks || m_capacity <= 0) return written;
    const double exact = m_position.load(std::memory_order_relaxed);
    const int64_t pos = int64_t(std::llround(exact));
    if (pos < 0 || pos >= m_capacity) return written;
    const float clamped = std::clamp(sample, -1.0f, 1.0f);
    const int16_t value = int16_t(std::lround(clamped * 32767.0f));
    m_tracks[track][size_t(pos)] = value;
    const int64_t end = pos + 1;
    int64_t current = m_used[track].load(std::memory_order_relaxed);
    while (end > current &&
           !m_used[track].compare_exchange_weak(
               current, end, std::memory_order_relaxed)) {
    }
    written.frame = pos;
    written.value = value;
    return written;
}

void Tape::applySample(int track, int64_t frame, int16_t value) {
    if (track < 0 || track >= kTracks || frame < 0 ||
        frame >= m_capacity) {
        return;
    }
    m_tracks[track][size_t(frame)] = value;
    const int64_t end = frame + 1;
    int64_t current = m_used[track].load(std::memory_order_relaxed);
    while (end > current &&
           !m_used[track].compare_exchange_weak(
               current, end, std::memory_order_relaxed)) {
    }
}

bool Tape::lift(int track, int64_t start, int64_t end) {
    if (track < 0 || track >= kTracks || m_capacity <= 0) return false;
    start = std::clamp<int64_t>(start, 0, m_capacity);
    end = std::clamp<int64_t>(end, 0, m_capacity);
    if (end <= start) return false;
    beginUndoSnapshot(track);
    m_clipboard.assign(m_tracks[track].begin() + ptrdiff_t(start),
                        m_tracks[track].begin() + ptrdiff_t(end));
    std::fill(m_tracks[track].begin() + ptrdiff_t(start),
              m_tracks[track].begin() + ptrdiff_t(end), 0);
    return true;
}

bool Tape::drop(int track, int64_t at) {
    if (track < 0 || track >= kTracks || m_capacity <= 0 ||
        m_clipboard.empty()) {
        return false;
    }
    at = std::clamp<int64_t>(at, 0, m_capacity);
    const int64_t length =
        std::min<int64_t>(int64_t(m_clipboard.size()), m_capacity - at);
    if (length <= 0) return false;
    beginUndoSnapshot(track);
    std::copy(m_clipboard.begin(), m_clipboard.begin() + ptrdiff_t(length),
              m_tracks[track].begin() + ptrdiff_t(at));
    const int64_t end = at + length;
    int64_t current = m_used[track].load(std::memory_order_relaxed);
    while (end > current &&
           !m_used[track].compare_exchange_weak(
               current, end, std::memory_order_relaxed)) {
    }
    return true;
}

void Tape::addSplit(int64_t frame) {
    if (frame <= 0 || frame >= m_capacity) return;
    auto it = std::lower_bound(m_splits.begin(), m_splits.end(), frame);
    if (it == m_splits.end() || *it != frame) m_splits.insert(it, frame);
}

void Tape::advance() {
    if (m_capacity <= 0) {
        m_finished.store(true, std::memory_order_relaxed);
        return;
    }
    if (m_stopRequested.exchange(false, std::memory_order_relaxed)) {
        m_stopping = true;
        m_stopRamp = 1.0f;
    }
    double delta = double(m_speed.load(std::memory_order_relaxed));
    if (m_reverse.load(std::memory_order_relaxed)) delta = -delta;
    if (m_stopping) {
        delta *= double(m_stopRamp);
        m_stopRamp -= 1.0f / (0.12f * float(m_sampleRate));
        if (m_stopRamp <= 0.0f) {
            m_stopping = false;
            m_finished.store(true, std::memory_order_relaxed);
            return;
        }
    }

    const double length =
        double(std::max<int64_t>(1, m_loopOut.load(std::memory_order_relaxed) -
                                      m_loopIn.load(std::memory_order_relaxed)));
    const double in = double(m_loopIn.load(std::memory_order_relaxed));
    const double out = double(m_loopOut.load(std::memory_order_relaxed));
    const bool loop = m_loop.load(std::memory_order_relaxed) && out > in;

    double pos = m_position.load(std::memory_order_relaxed) + delta;
    if (loop) {
        if (delta >= 0.0) {
            while (pos >= out) pos -= length;
        } else {
            while (pos < in) pos += length;
        }
    } else if (pos < 0.0) {
        pos = 0.0;
        m_finished.store(true, std::memory_order_relaxed);
    } else if (pos >= double(m_capacity)) {
        pos = double(m_capacity);
        m_finished.store(true, std::memory_order_relaxed);
    }
    m_position.store(pos, std::memory_order_relaxed);
}

void Tape::beginUndoSnapshot(int track) {
    if (track < 0 || track >= kTracks || m_capacity <= 0) return;
    const int64_t used = std::min<int64_t>(
        m_used[track].load(std::memory_order_relaxed), m_capacity);
    m_undo.assign(m_tracks[track].begin(),
                  m_tracks[track].begin() + ptrdiff_t(used));
    m_undoTrack = track;
    m_undoUsed = used;
    m_hasUndo = true;
}

bool Tape::undo() {
    if (!m_hasUndo || m_undoTrack < 0 || m_undoTrack >= kTracks) return false;
    auto& track = m_tracks[m_undoTrack];
    std::copy(m_undo.begin(), m_undo.end(), track.begin());
    std::fill(track.begin() + ptrdiff_t(m_undoUsed), track.end(), 0);
    m_used[m_undoTrack].store(m_undoUsed, std::memory_order_relaxed);
    m_position.store(0, std::memory_order_relaxed);
    m_hasUndo = false;
    m_undo.clear();
    m_undoTrack = -1;
    m_undoUsed = 0;
    return true;
}

bool Tape::savePcm(const std::string& directory) const {
    if (m_capacity <= 0) return false;
    std::error_code ec;
    std::filesystem::create_directories(directory, ec);
    if (ec) return false;
    for (int i = 0; i < kTracks; ++i) {
        const int64_t used = m_used[i].load(std::memory_order_relaxed);
        const auto path = std::filesystem::path(directory) /
                          ("tape" + std::to_string(i + 1) + ".pcm");
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        if (used > 0) {
            out.write(reinterpret_cast<const char*>(m_tracks[i].data()),
                      std::streamsize(used * int64_t(sizeof(int16_t))));
        }
        if (!out) return false;
    }
    return true;
}

bool Tape::loadPcm(const std::string& directory) {
    if (m_capacity <= 0) return false;
    bool allOk = true;
    for (int i = 0; i < kTracks; ++i) {
        std::fill(m_tracks[i].begin(), m_tracks[i].end(), 0);
        const auto path = std::filesystem::path(directory) /
                          ("tape" + std::to_string(i + 1) + ".pcm");
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            m_used[i].store(0, std::memory_order_relaxed);
            continue;
        }
        in.seekg(0, std::ios::end);
        const auto bytes = in.tellg();
        in.seekg(0, std::ios::beg);
        if (bytes <= 0) {
            m_used[i].store(0, std::memory_order_relaxed);
            continue;
        }
        const int64_t frames = std::min<int64_t>(
            m_capacity, int64_t(bytes) / int64_t(sizeof(int16_t)));
        in.read(reinterpret_cast<char*>(m_tracks[i].data()),
                std::streamsize(frames * int64_t(sizeof(int16_t))));
        if (!in && !in.eof()) allOk = false;
        m_used[i].store(frames, std::memory_order_relaxed);
    }
    m_position.store(0, std::memory_order_relaxed);
    m_undo.clear();
    m_undoTrack = -1;
    m_undoUsed = 0;
    m_hasUndo = false;
    return allOk;
}

}  // namespace nop
