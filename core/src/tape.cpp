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
    m_position.store(0, std::memory_order_relaxed);
    m_undo.clear();
    m_undoTrack = -1;
    m_undoUsed = 0;
    m_hasUndo = false;
}

void Tape::clear() {
    for (auto& track : m_tracks) std::fill(track.begin(), track.end(), 0);
    for (auto& used : m_used) used.store(0, std::memory_order_relaxed);
    m_position.store(0, std::memory_order_relaxed);
    m_undo.clear();
    m_undoTrack = -1;
    m_undoUsed = 0;
    m_hasUndo = false;
}

void Tape::setPosition(int64_t frame) {
    m_position.store(std::clamp<int64_t>(frame, 0, m_capacity),
                     std::memory_order_relaxed);
}

int64_t Tape::usedLength(int track) const {
    if (track < 0 || track >= kTracks) return 0;
    return m_used[track].load(std::memory_order_relaxed);
}

int16_t Tape::read(int track) const {
    if (track < 0 || track >= kTracks || m_capacity <= 0) return 0;
    const int64_t pos = m_position.load(std::memory_order_relaxed);
    if (pos < 0 || pos >= m_capacity) return 0;
    return m_tracks[track][size_t(pos)];
}

void Tape::write(int track, float sample) {
    if (track < 0 || track >= kTracks || m_capacity <= 0) return;
    const int64_t pos = m_position.load(std::memory_order_relaxed);
    if (pos < 0 || pos >= m_capacity) return;
    const float clamped = std::clamp(sample, -1.0f, 1.0f);
    m_tracks[track][size_t(pos)] =
        int16_t(std::lround(clamped * 32767.0f));
    const int64_t end = pos + 1;
    int64_t current = m_used[track].load(std::memory_order_relaxed);
    while (end > current &&
           !m_used[track].compare_exchange_weak(
               current, end, std::memory_order_relaxed)) {
    }
}

void Tape::advance() {
    int64_t pos = m_position.load(std::memory_order_relaxed);
    if (pos < m_capacity) ++pos;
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
