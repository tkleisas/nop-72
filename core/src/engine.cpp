#include "nop/engine.hpp"

#include <algorithm>
#include <cmath>

namespace nop {
namespace {
constexpr double kTwoPi = 6.283185307179586476925286766559;
}

Engine::Engine() {
    m_params[ParamPitch].store(0.0f);
    m_params[ParamLevel].store(0.7f);
    m_params[ParamAttack].store(0.004f);
    m_params[ParamRelease].store(0.15f);
}

void Engine::prepare(double sampleRate) {
    if (!(sampleRate > 0.0) || sampleRate > 384000.0) sampleRate = 48000.0;
    m_sampleRate.store(sampleRate, std::memory_order_relaxed);
    m_sr = float(sampleRate);
    reset();
}

void Engine::reset() {
    for (auto& voice : m_voices) voice = Voice{};
    m_queueRead.store(0, std::memory_order_relaxed);
    m_queueWrite.store(0, std::memory_order_relaxed);
    m_activeVoices.store(0, std::memory_order_relaxed);
    m_age = 0;
}

void Engine::noteOn(int midiNote, float velocity) {
    NoteEvent event;
    event.note = std::clamp(midiNote, 0, 127);
    event.velocity = std::clamp(velocity, 0.0f, 1.0f);
    event.on = true;
    pushEvent(event);
}

void Engine::noteOff(int midiNote) {
    NoteEvent event;
    event.note = std::clamp(midiNote, 0, 127);
    event.on = false;
    pushEvent(event);
}

void Engine::allNotesOff() {
    NoteEvent event;
    event.note = -1;
    event.on = false;
    pushEvent(event);
}

void Engine::pushEvent(const NoteEvent& event) {
    const uint32_t write = m_queueWrite.load(std::memory_order_relaxed);
    const uint32_t read = m_queueRead.load(std::memory_order_acquire);
    if (write - read >= kQueueSize) return;  // UI is ahead; drop, never block.
    m_queue[write % kQueueSize] = event;
    m_queueWrite.store(write + 1, std::memory_order_release);
}

void Engine::drainEvents() {
    uint32_t read = m_queueRead.load(std::memory_order_relaxed);
    const uint32_t write = m_queueWrite.load(std::memory_order_acquire);
    while (read != write) {
        const NoteEvent event = m_queue[read % kQueueSize];
        if (event.note < 0) {
            for (auto& voice : m_voices) voice = Voice{};
        } else if (event.on) {
            startVoice(event.note, event.velocity);
        } else {
            releaseVoice(event.note);
        }
        ++read;
    }
    m_queueRead.store(read, std::memory_order_release);
}

double Engine::noteFrequency(int note, float pitchSemitones) const {
    const double semitones = double(note - 69) + double(pitchSemitones);
    return 440.0 * std::pow(2.0, semitones / 12.0);
}

void Engine::startVoice(int note, float velocity) {
    Voice* target = nullptr;
    // Retrigger an existing voice for the same note.
    for (auto& voice : m_voices) {
        if (voice.active && voice.note == note) {
            target = &voice;
            break;
        }
    }
    if (!target) {
        for (auto& voice : m_voices) {
            if (!voice.active) {
                target = &voice;
                break;
            }
        }
    }
    if (!target) {
        // Steal the quietest voice; ties break on age.
        target = &m_voices[0];
        for (auto& voice : m_voices) {
            if (voice.env < target->env ||
                (voice.env == target->env && voice.age < target->age)) {
                target = &voice;
            }
        }
    }

    const float attack = std::max(0.001f, m_params[ParamAttack].load(
                                              std::memory_order_relaxed));
    *target = Voice{};
    target->active = true;
    target->note = note;
    target->velocity = velocity;
    target->phase = 0.0;
    target->inc = noteFrequency(note, m_params[ParamPitch].load(
                                          std::memory_order_relaxed)) /
                  double(m_sr);
    target->env = 0.0f;
    target->envStepUp = 1.0f / (attack * m_sr);
    target->age = ++m_age;
    m_lastNote.store(note, std::memory_order_relaxed);
}

void Engine::releaseVoice(int note) {
    const float release = std::max(0.005f, m_params[ParamRelease].load(
                                                std::memory_order_relaxed));
    for (auto& voice : m_voices) {
        if (!voice.active || voice.note != note || voice.releasing) continue;
        voice.releasing = true;
        if (voice.env <= 0.0f) {
            voice.active = false;
        } else {
            voice.envStepDown = voice.env / (release * m_sr);
        }
    }
}

void Engine::setParam(int index, float value) {
    if (index < 0 || index >= kParamCount) return;
    m_params[index].store(clampParam(index, value), std::memory_order_relaxed);
}

float Engine::param(int index) const {
    if (index < 0 || index >= kParamCount) return 0.0f;
    return m_params[index].load(std::memory_order_relaxed);
}

float Engine::clampParam(int index, float value) {
    if (!std::isfinite(value)) value = 0.0f;
    switch (index) {
        case ParamPitch:
            return std::clamp(value, -24.0f, 24.0f);
        case ParamLevel:
            return std::clamp(value, 0.0f, 1.0f);
        case ParamAttack:
            return std::clamp(value, 0.001f, 2.0f);
        case ParamRelease:
            return std::clamp(value, 0.005f, 4.0f);
        default:
            return value;
    }
}

void Engine::setMasterGain(float gain) {
    if (!std::isfinite(gain)) gain = 0.0f;
    m_masterGain.store(std::clamp(gain, 0.0f, 1.0f),
                       std::memory_order_relaxed);
}

float Engine::masterGain() const {
    return m_masterGain.load(std::memory_order_relaxed);
}

void Engine::render(float* interleaved, int frames, int channels) {
    if (!interleaved || frames <= 0 || (channels != 1 && channels != 2)) return;

    drainEvents();

    const float pitch = m_params[ParamPitch].load(std::memory_order_relaxed);
    const float level = m_params[ParamLevel].load(std::memory_order_relaxed);
    const float attack = std::max(0.001f, m_params[ParamAttack].load(
                                              std::memory_order_relaxed));
    const float master = m_masterGain.load(std::memory_order_relaxed);
    const float outGain = level * master;

    for (auto& voice : m_voices) {
        if (!voice.active) continue;
        voice.inc = noteFrequency(voice.note, pitch) / double(m_sr);
        if (!voice.releasing) {
            voice.envStepUp = 1.0f / (attack * m_sr);
        }
    }

    for (int frame = 0; frame < frames; ++frame) {
        float mix = 0.0f;
        for (auto& voice : m_voices) {
            if (!voice.active) continue;
            const float sample =
                std::sin(float(kTwoPi) * float(voice.phase));
            mix += sample * voice.env * voice.velocity;

            voice.phase += voice.inc;
            if (voice.phase >= 1.0) voice.phase -= 1.0;

            if (voice.releasing) {
                voice.env -= voice.envStepDown;
                if (voice.env <= 0.0f) {
                    voice.env = 0.0f;
                    voice.active = false;
                }
            } else if (voice.env < 1.0f) {
                voice.env = std::min(1.0f, voice.env + voice.envStepUp);
            }
        }

        mix = std::clamp(mix * outGain, -1.0f, 1.0f);
        if (channels == 2) {
            interleaved[frame * 2] = mix;
            interleaved[frame * 2 + 1] = mix;
        } else {
            interleaved[frame] = mix;
        }
    }

    int active = 0;
    for (const auto& voice : m_voices) active += voice.active ? 1 : 0;
    m_activeVoices.store(active, std::memory_order_relaxed);
}

void Engine::render(float* left, float* right, int frames) {
    if (!left || !right || frames <= 0) return;
    constexpr int kChunk = 256;
    float temp[kChunk * 2];
    int done = 0;
    while (done < frames) {
        const int n = std::min(kChunk, frames - done);
        render(temp, n, 2);
        for (int i = 0; i < n; ++i) {
            left[done + i] = temp[i * 2];
            right[done + i] = temp[i * 2 + 1];
        }
        done += n;
    }
}

}  // namespace nop
