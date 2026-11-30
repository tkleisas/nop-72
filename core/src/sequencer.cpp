#include "nop/sequencer.hpp"

#include <algorithm>
#include <cmath>

namespace nop {
namespace {
int rateIndexFromParam(float normalized) {
    return std::clamp(int(std::lround(normalized * 3.0f)), 0, 3);
}

double rateMultiplier(int index) {
    constexpr double multipliers[4] = {0.5, 1.0, 2.0, 4.0};
    return multipliers[std::clamp(index, 0, 3)];
}

int octavesFromParam(float normalized) {
    return std::clamp(1 + int(std::lround(normalized * 3.0f)), 1, 4);
}

float gateFromParam(float normalized) {
    return 0.05f + 0.95f * std::clamp(normalized, 0.0f, 1.0f);
}
}  // namespace

Sequencer::Sequencer() {
    const float defaults[kParamCount] = {
        0.78f, 0.50f, 0.00f, 0.40f,  // pattern: vel gate swing bpm
        0.78f, 0.50f, 1.00f, 0.40f,  // endless: vel gate bars bpm
        0.33f, 0.00f, 0.00f, 0.50f,  // arp: rate mode octaves gate
        0.33f, 0.50f, 0.00f, 0.50f,  // tombola: rate density octaves gate
    };
    for (int i = 0; i < kParamCount; ++i) m_params[i].store(defaults[i]);
    for (int t = 0; t < kTracks; ++t) {
        for (int s = 0; s < kSteps; ++s) {
            m_patternNotes[t][s].store(-1);
            m_patternVelocity[t][s].store(0.8f);
        }
    }
    for (int s = 0; s < kEndlessSteps; ++s) {
        m_endlessNotes[s].store(-1);
        m_endlessVelocity[s].store(0.8f);
    }
    for (int i = 0; i < kMaxHeld; ++i) m_held[i].store(-1);
}

float Sequencer::clamp01(float value) {
    return std::clamp(value, 0.0f, 1.0f);
}

void Sequencer::prepare(double sampleRate) {
    if (sampleRate >= 8000.0) m_sampleRate = sampleRate;
}

void Sequencer::start() {
    m_running = true;
    m_countdown = 0.0;
    m_gateCountdown = 0.0;
    m_step = -1;
    m_activeNote = -1;
    m_arpIndex = -1;
    m_arpDirection = 1;
}

void Sequencer::stop() {
    m_running = false;
    m_countdown = 0.0;
    m_gateCountdown = 0.0;
    m_step = -1;
    m_arpIndex = -1;
}

int Sequencer::takeActiveNote() {
    const int note = m_activeNote;
    m_activeNote = -1;
    m_gateCountdown = 0.0;
    return note;
}

void Sequencer::setParam(int index, float normalized) {
    if (index < 0 || index >= kParamCount) return;
    const float value = clamp01(normalized);
    if (index == 3 || index == 7) {
        setBpm(40.0f + 200.0f * value);
        return;
    }
    m_params[index].store(value);
}

float Sequencer::param(int index) const {
    if (index < 0 || index >= kParamCount) return 0.0f;
    if (index == 3 || index == 7) return (bpm() - 40.0f) / 200.0f;
    return m_params[index].load(std::memory_order_relaxed);
}

void Sequencer::setBpm(float bpm) {
    const float clamped = std::clamp(bpm, 40.0f, 240.0f);
    m_bpm.store(clamped, std::memory_order_relaxed);
    const float normalized = (clamped - 40.0f) / 200.0f;
    m_params[3].store(normalized, std::memory_order_relaxed);
    m_params[7].store(normalized, std::memory_order_relaxed);
}

int Sequencer::bars() const {
    return std::clamp(
        1 + int(std::lround(param(6) * 3.0f)), 1, 4);
}

int Sequencer::rateIndex() const {
    const int page = type() == SeqType::Tombola ? 12 : 8;
    return rateIndexFromParam(param(page));
}

int Sequencer::mode() const {
    return std::clamp(int(std::lround(param(9) * 3.0f)), 0, 3);
}

int Sequencer::octaves() const {
    const int index = type() == SeqType::Tombola ? 14 : 10;
    return octavesFromParam(param(index));
}

int Sequencer::trackStepCount(int bars) {
    return std::clamp(bars, 1, 4) * 16;
}

void Sequencer::setStepNote(int track, int step, int note) {
    if (track < 0 || track >= kTracks || step < 0 || step >= kSteps) return;
    m_patternNotes[track][step].store(
        note < 0 ? -1 : std::clamp(note, 0, 127), std::memory_order_relaxed);
}

int Sequencer::stepNote(int track, int step) const {
    if (track < 0 || track >= kTracks || step < 0 || step >= kSteps) return -1;
    return m_patternNotes[track][step].load(std::memory_order_relaxed);
}

void Sequencer::setStepVelocity(int track, int step, float velocity) {
    if (track < 0 || track >= kTracks || step < 0 || step >= kSteps) return;
    m_patternVelocity[track][step].store(
        std::clamp(velocity, 0.0f, 1.0f), std::memory_order_relaxed);
}

float Sequencer::stepVelocity(int track, int step) const {
    if (track < 0 || track >= kTracks || step < 0 || step >= kSteps) return 0.8f;
    return m_patternVelocity[track][step].load(std::memory_order_relaxed);
}

void Sequencer::clearPattern(int track) {
    if (track < 0 || track >= kTracks) return;
    for (int s = 0; s < kSteps; ++s) {
        m_patternNotes[track][s].store(-1, std::memory_order_relaxed);
    }
}

void Sequencer::setEndlessNote(int step, int note) {
    if (step < 0 || step >= kEndlessSteps) return;
    m_endlessNotes[step].store(
        note < 0 ? -1 : std::clamp(note, 0, 127), std::memory_order_relaxed);
}

int Sequencer::endlessNote(int step) const {
    if (step < 0 || step >= kEndlessSteps) return -1;
    return m_endlessNotes[step].load(std::memory_order_relaxed);
}

void Sequencer::selectEndlessStep(int step) {
    m_endlessSelected.store(std::clamp(step, 0, kEndlessSteps - 1),
                            std::memory_order_relaxed);
}

void Sequencer::setEndlessVelocity(int step, float velocity) {
    if (step < 0 || step >= kEndlessSteps) return;
    m_endlessVelocity[step].store(std::clamp(velocity, 0.0f, 1.0f),
                                  std::memory_order_relaxed);
}

float Sequencer::endlessVelocity(int step) const {
    if (step < 0 || step >= kEndlessSteps) return 0.8f;
    return m_endlessVelocity[step].load(std::memory_order_relaxed);
}

void Sequencer::clearEndless() {
    for (int s = 0; s < kEndlessSteps; ++s) {
        m_endlessNotes[s].store(-1, std::memory_order_relaxed);
        m_endlessVelocity[s].store(0.8f, std::memory_order_relaxed);
    }
}

void Sequencer::recordEndless(int note, float velocity) {
    int step = m_currentStep.load(std::memory_order_relaxed);
    if (step < 0) step = 0;
    step %= kEndlessSteps;
    setEndlessNote(step, note);
    m_endlessVelocity[step].store(std::clamp(velocity, 0.0f, 1.0f),
                                  std::memory_order_relaxed);
}

void Sequencer::setRecording(bool recording) {
    if (recording && !m_recording.load(std::memory_order_relaxed)) {
        clearEndless();
    }
    m_recording.store(recording, std::memory_order_relaxed);
}

void Sequencer::selectStep(int step) {
    m_selectedStep.store(std::clamp(step, 0, kSteps - 1),
                         std::memory_order_relaxed);
}

void Sequencer::addHeld(int note) {
    note = std::clamp(note, 0, 127);
    const int count = m_heldCount.load(std::memory_order_relaxed);
    for (int i = 0; i < count; ++i) {
        if (m_held[i].load(std::memory_order_relaxed) == note) return;
    }
    if (count >= kMaxHeld) return;
    int position = 0;
    while (position < count &&
           m_held[position].load(std::memory_order_relaxed) < note) {
        ++position;
    }
    for (int i = count; i > position; --i) {
        m_held[i].store(m_held[i - 1].load(std::memory_order_relaxed),
                        std::memory_order_relaxed);
    }
    m_held[position].store(note, std::memory_order_relaxed);
    m_heldCount.store(count + 1, std::memory_order_relaxed);
}

void Sequencer::removeHeld(int note) {
    const int count = m_heldCount.load(std::memory_order_relaxed);
    int position = -1;
    for (int i = 0; i < count; ++i) {
        if (m_held[i].load(std::memory_order_relaxed) == note) {
            position = i;
            break;
        }
    }
    if (position < 0) return;
    for (int i = position; i < count - 1; ++i) {
        m_held[i].store(m_held[i + 1].load(std::memory_order_relaxed),
                        std::memory_order_relaxed);
    }
    m_held[count - 1].store(-1, std::memory_order_relaxed);
    m_heldCount.store(count - 1, std::memory_order_relaxed);
    if (count - 1 == 0) m_arpIndex = -1;
}

void Sequencer::clearHeld() {
    for (int i = 0; i < kMaxHeld; ++i) m_held[i].store(-1);
    m_heldCount.store(0, std::memory_order_relaxed);
    m_arpIndex = -1;
}

int Sequencer::heldNote(int index) const {
    if (index < 0 || index >= heldCount()) return -1;
    return m_held[index].load(std::memory_order_relaxed);
}

int Sequencer::pickArpNote(int total) {
    if (total <= 0) return -1;
    const int mode = this->mode();
    if (mode == 0) {
        m_arpIndex = (m_arpIndex + 1) % total;
    } else if (mode == 1) {
        m_arpIndex = m_arpIndex <= 0 ? total - 1 : m_arpIndex - 1;
    } else if (mode == 2) {
        if (m_arpIndex < 0) {
            m_arpIndex = 0;
            m_arpDirection = 1;
        } else {
            m_arpIndex += m_arpDirection;
            if (m_arpIndex >= total) {
                m_arpIndex = std::max(0, total - 2);
                m_arpDirection = -1;
            } else if (m_arpIndex < 0) {
                m_arpIndex = total > 1 ? 1 : 0;
                m_arpDirection = 1;
            }
        }
    } else {
        m_random ^= m_random << 13;
        m_random ^= m_random >> 17;
        m_random ^= m_random << 5;
        m_arpIndex = int(m_random % uint32_t(total));
    }
    const int count = std::max(1, heldCount());
    const int index = std::clamp(m_arpIndex, 0, total - 1);
    return heldNote(index % count) + 12 * (index / count);
}

void Sequencer::scheduleNext(int step, double stepSamples) {
    const float swing = 0.6f * param(2);
    double interval = stepSamples;
    if (swing > 0.0f) {
        interval *= step % 2 == 0 ? 1.0 + double(swing) * 0.5
                                  : 1.0 - double(swing) * 0.5;
    }
    m_countdown = std::max(1.0, interval);
}

Sequencer::Event Sequencer::tick(int track) {
    Event event;
    if (!m_running) return event;

    if (m_gateCountdown > 0.0) {
        m_gateCountdown -= 1.0;
        if (m_gateCountdown <= 0.0 && m_activeNote >= 0) {
            event.release = m_activeNote;
            m_activeNote = -1;
        }
    }
    if (m_countdown > 0.0) {
        m_countdown -= 1.0;
        return event;
    }

    const SeqType current = type();
    const double stepSamples =
        60.0 / double(std::max(40.0f, bpm())) / 4.0 * m_sampleRate;

    if (current == SeqType::Pattern || current == SeqType::Endless) {
        if (m_activeNote >= 0) {
            if (event.release < 0) event.release = m_activeNote;
            m_activeNote = -1;
            m_gateCountdown = 0.0;
        }
        const int length = current == SeqType::Pattern
                               ? kSteps
                               : trackStepCount(bars());
        m_step = (m_step + 1) % length;
        m_currentStep.store(m_step, std::memory_order_relaxed);

        int note = -1;
        float velocity = 0.8f;
        if (current == SeqType::Pattern) {
            const int patternTrack = std::clamp(track, 0, kTracks - 1);
            note = stepNote(patternTrack, m_step);
            velocity = stepVelocity(patternTrack, m_step);
        } else {
            note = endlessNote(m_step);
            velocity = m_endlessVelocity[m_step].load(
                std::memory_order_relaxed);
        }
        if (note >= 0) {
            event.trigger = note;
            event.velocity = velocity;
            m_activeNote = note;
            m_gateCountdown =
                double(gateFromParam(param(current == SeqType::Pattern ? 1
                                                                     : 5))) *
                stepSamples;
        }
        scheduleNext(m_step, stepSamples);
        return event;
    }

    const double tickSamples =
        stepSamples * rateMultiplier(rateIndex());
    const int count = heldCount();

    if (current == SeqType::Arp) {
        if (m_activeNote >= 0) {
            if (event.release < 0) event.release = m_activeNote;
            m_activeNote = -1;
            m_gateCountdown = 0.0;
        }
        if (count > 0) {
            const int total = count * octaves();
            const int note = pickArpNote(total);
            if (note >= 0) {
                event.trigger = note;
                event.velocity = 0.8f;
                m_activeNote = note;
                m_gateCountdown =
                    double(gateFromParam(param(11))) * tickSamples;
            }
        }
        m_currentStep.store(m_arpIndex < 0 ? 0 : m_arpIndex % kSteps,
                            std::memory_order_relaxed);
    } else {
        if (m_activeNote >= 0) {
            if (event.release < 0) event.release = m_activeNote;
            m_activeNote = -1;
            m_gateCountdown = 0.0;
        }
        m_random ^= m_random << 13;
        m_random ^= m_random >> 17;
        m_random ^= m_random << 5;
        const float roll = float(m_random & 0xffffu) / 65535.0f;
        const float density = 0.05f + 0.95f * param(13);
        if (count > 0 && roll < density) {
            const int index = int(m_random % uint32_t(count * octaves()));
            const int note = heldNote(index % count) +
                             12 * (index / count);
            event.trigger = note;
            event.velocity = 0.55f + 0.45f *
                (float((m_random >> 16) & 0xffffu) / 65535.0f);
            m_activeNote = note;
            m_gateCountdown = double(gateFromParam(param(15))) * tickSamples;
        }
        m_step = (m_step + 1) % kSteps;
        m_currentStep.store(m_step, std::memory_order_relaxed);
    }

    m_countdown = std::max(1.0, tickSamples);
    return event;
}

}  // namespace nop
