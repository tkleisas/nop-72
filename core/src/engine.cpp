#include "nop/engine.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <vector>

namespace nop {
namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 6.283185307179586476925286766559;

void panGains(float pan, float& left, float& right) {
    pan = std::clamp(pan, -1.0f, 1.0f);
    const float angle = (pan + 1.0f) * float(kPi) * 0.25f;
    left = std::cos(angle);
    right = std::sin(angle);
}
}  // namespace

Engine::Engine() {
    const float defaults[kParamCount] = {
        0.35f, 0.50f, 0.00f, 0.50f,  // FM: amount ratio topology detune
        0.15f, 0.50f, 0.70f, 0.50f,  // ENV: A D S R
        0.30f, 0.30f, 0.60f, 0.20f,  // FX: time feedback tone mix
        0.40f, 0.00f, 0.00f, 0.00f,  // LFO: rate depth shape destination
    };
    for (int i = 0; i < kParamCount; ++i) m_params[i].store(defaults[i]);
    for (int i = 0; i < kTracks; ++i) {
        m_trackLevel[i].store(0.8f);
        m_trackPan[i].store(0.0f);
        m_trackMute[i].store(false);
    }
}

void Engine::prepare(double sampleRate, double tapeSeconds) {
    if (!(sampleRate >= 8000.0) || sampleRate > 384000.0) sampleRate = 48000.0;
    m_sampleRate.store(sampleRate, std::memory_order_relaxed);
    m_sr = float(sampleRate);
    m_tapeSeconds = std::max(0.0, tapeSeconds);
    const int seconds = int(m_tapeSeconds);
    m_tape.prepare(int(m_sr), seconds);
    m_delay.assign(size_t(std::max(2, int(m_sr))), 0.0f);
    reset();
}

void Engine::prepareStream(double sampleRate) {
    if (m_delay.size() > 1 && sampleRate == m_sr) return;
    prepare(sampleRate, m_tapeSeconds);
}

void Engine::reset() {
    for (auto& voice : m_voices) voice = Voice{};
    m_queueRead.store(0, std::memory_order_relaxed);
    m_queueWrite.store(0, std::memory_order_relaxed);
    m_activeVoices.store(0, std::memory_order_relaxed);
    m_age = 0;
    m_delayWrite = 0;
    m_delayLp = 0.0f;
    std::fill(m_delay.begin(), m_delay.end(), 0.0f);
    m_lfoPhase = 0.0f;
    m_tape.setPosition(int64_t(0));
}

void Engine::noteOn(int midiNote, float velocity) {
    NoteEvent event;
    event.note = std::clamp(midiNote, 0, 127);
    event.velocity = clamp01(velocity);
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
    if (write - read >= kQueueSize) return;
    m_queue[write % kQueueSize] = event;
    m_queueWrite.store(write + 1, std::memory_order_release);
}

void Engine::drainEvents() {
    uint32_t read = m_queueRead.load(std::memory_order_relaxed);
    const uint32_t write = m_queueWrite.load(std::memory_order_acquire);
    const Block block = readBlock();
    while (read != write) {
        const NoteEvent event = m_queue[read % kQueueSize];
        if (event.note < 0) {
            for (auto& voice : m_voices) voice = Voice{};
        } else if (event.on) {
            startVoice(event.note, event.velocity, block);
        } else {
            releaseVoice(event.note, block.release);
        }
        ++read;
    }
    m_queueRead.store(read, std::memory_order_release);
}

float Engine::clamp01(float value) {
    if (!std::isfinite(value)) return 0.0f;
    return std::clamp(value, 0.0f, 1.0f);
}

float Engine::mapActual(int index, float normalized) {
    const float v = clamp01(normalized);
    switch (index) {
        case 0:
            return v;
        case 1:
            return 0.25f * std::pow(32.0f, v);
        case 2:
            return std::round(v * 3.0f);
        case 3:
            return (v * 2.0f - 1.0f) * 0.25f;
        case 4:
            return 0.001f * std::pow(2000.0f, v);
        case 5:
            return 0.005f * std::pow(400.0f, v);
        case 6:
            return v;
        case 7:
            return 0.005f * std::pow(800.0f, v);
        case 8:
            return 0.02f * std::pow(50.0f, v);
        case 9:
            return v * 0.95f;
        case 10:
            return 200.0f * std::pow(60.0f, v);
        case 11:
            return v;
        case 12:
            return 0.05f * std::pow(400.0f, v);
        case 13:
            return v;
        case 14:
            return std::round(v * 3.0f);
        case 15:
            return std::round(v * 3.0f);
        default:
            return v;
    }
}

void Engine::setParam(int index, float normalized) {
    if (index < 0 || index >= kParamCount) return;
    m_params[index].store(clamp01(normalized), std::memory_order_relaxed);
}

float Engine::param(int index) const {
    if (index < 0 || index >= kParamCount) return 0.0f;
    return m_params[index].load(std::memory_order_relaxed);
}

float Engine::actual(int index) const {
    if (index < 0 || index >= kParamCount) return 0.0f;
    return mapActual(index, param(index));
}

Engine::Block Engine::readBlock() const {
    Block block;
    block.fmAmount = mapActual(0, param(0));
    block.fmRatio = mapActual(1, param(1));
    block.topology = mapActual(2, param(2));
    block.detune = mapActual(3, param(3));
    block.attack = std::max(0.001f, mapActual(4, param(4)));
    block.decay = std::max(0.005f, mapActual(5, param(5)));
    block.sustain = clamp01(mapActual(6, param(6)));
    block.release = std::max(0.005f, mapActual(7, param(7)));
    block.fxTime = mapActual(8, param(8));
    block.fxFeedback = mapActual(9, param(9));
    block.fxTone = mapActual(10, param(10));
    block.fxMix = mapActual(11, param(11));
    block.lfoRate = mapActual(12, param(12));
    block.lfoDepth = mapActual(13, param(13));
    block.lfoShape = int(std::lround(mapActual(14, param(14))));
    block.lfoDest = int(std::lround(mapActual(15, param(15))));
    return block;
}

void Engine::setTrackLevel(int track, float normalized) {
    if (track < 0 || track >= kTracks) return;
    m_trackLevel[track].store(clamp01(normalized));
}

float Engine::trackLevel(int track) const {
    if (track < 0 || track >= kTracks) return 0.0f;
    return m_trackLevel[track].load(std::memory_order_relaxed);
}

void Engine::setTrackPan(int track, float pan) {
    if (track < 0 || track >= kTracks) return;
    if (!std::isfinite(pan)) pan = 0.0f;
    m_trackPan[track].store(std::clamp(pan, -1.0f, 1.0f));
}

float Engine::trackPan(int track) const {
    if (track < 0 || track >= kTracks) return 0.0f;
    return m_trackPan[track].load(std::memory_order_relaxed);
}

void Engine::setTrackMute(int track, bool mute) {
    if (track < 0 || track >= kTracks) return;
    m_trackMute[track].store(mute);
}

bool Engine::trackMute(int track) const {
    if (track < 0 || track >= kTracks) return false;
    return m_trackMute[track].load(std::memory_order_relaxed);
}

void Engine::setLiveLevel(float normalized) {
    m_liveLevel.store(clamp01(normalized));
}

float Engine::liveLevel() const {
    return m_liveLevel.load(std::memory_order_relaxed);
}

void Engine::setMasterLevel(float normalized) {
    m_masterLevel.store(clamp01(normalized));
}

float Engine::masterLevel() const {
    return m_masterLevel.load(std::memory_order_relaxed);
}

void Engine::setPlaying(bool playing) {
    m_playing.store(playing, std::memory_order_relaxed);
    if (!playing) m_recording.store(false, std::memory_order_relaxed);
    else m_tape.beginPlay();
}

void Engine::setRecording(bool recording) {
    if (recording) {
        if (!m_tape.ready() || m_recording.load(std::memory_order_relaxed)) {
            return;
        }
        m_playing.store(false, std::memory_order_relaxed);
        m_recording.store(false, std::memory_order_relaxed);
        m_tape.beginUndoSnapshot(armedTrack());
        m_tape.beginPlay();
        m_recording.store(true, std::memory_order_relaxed);
        m_playing.store(true, std::memory_order_relaxed);
    } else {
        m_recording.store(false, std::memory_order_relaxed);
        m_playing.store(false, std::memory_order_relaxed);
    }
}

void Engine::setArmedTrack(int track) {
    m_armedTrack.store(std::clamp(track, 0, kTracks - 1));
}

void Engine::setTapePosition(int64_t frame) {
    m_playing.store(false, std::memory_order_relaxed);
    m_recording.store(false, std::memory_order_relaxed);
    m_tape.setPosition(frame);
}

void Engine::rewind() {
    m_playing.store(false, std::memory_order_relaxed);
    m_recording.store(false, std::memory_order_relaxed);
    m_tape.setPosition(int64_t(0));
}

void Engine::undoTape() {
    m_playing.store(false, std::memory_order_relaxed);
    m_recording.store(false, std::memory_order_relaxed);
    m_tape.undo();
}

void Engine::liftTape() {
    m_playing.store(false, std::memory_order_relaxed);
    m_recording.store(false, std::memory_order_relaxed);
    const int track = armedTrack();
    const int64_t used = m_tape.usedLength(track);
    int64_t start = 0;
    int64_t end = used;
    if (m_tape.loop() && m_tape.loopOut() > m_tape.loopIn()) {
        start = m_tape.loopIn();
        end = m_tape.loopOut();
    }
    if (end <= start) return;
    m_tape.lift(track, start, end);
}

void Engine::dropTape() {
    m_playing.store(false, std::memory_order_relaxed);
    m_recording.store(false, std::memory_order_relaxed);
    m_tape.drop(armedTrack(), tapePosition());
}

void Engine::splitTape() { m_tape.addSplit(tapePosition()); }

int64_t Engine::tapeSplit(int index) const {
    const auto& splits = m_tape.splits();
    if (index < 0 || index >= int(splits.size())) return 0;
    return splits[size_t(index)];
}

float Engine::noteFrequency(int note, float detuneSemitones) const {
    const double semitones = double(note - 69) + double(detuneSemitones);
    return float(440.0 * std::pow(2.0, semitones / 12.0));
}

void Engine::startVoice(int note, float velocity, const Block& block) {
    Voice* target = nullptr;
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
        target = &m_voices[0];
        for (auto& voice : m_voices) {
            if (voice.env < target->env ||
                (voice.env == target->env && voice.age < target->age)) {
                target = &voice;
            }
        }
    }

    *target = Voice{};
    target->active = true;
    target->gate = true;
    target->note = note;
    target->velocity = velocity;
    target->stage = 1;
    target->attackStep = 1.0f / (std::max(0.001f, block.attack) * m_sr);
    target->env = 0.0f;
    target->age = ++m_age;
    const float freq = noteFrequency(note, block.detune);
    target->inc[0] = freq / m_sr;
    target->inc[1] = freq * block.fmRatio / m_sr;
    target->inc[2] = freq * block.fmRatio * 2.0f / m_sr;
    target->inc[3] = freq * block.fmRatio * 3.0f / m_sr;
    m_lastNote.store(note, std::memory_order_relaxed);
}

void Engine::releaseVoice(int note, float release) {
    const float rel = std::max(0.005f, release);
    for (auto& voice : m_voices) {
        if (!voice.active || voice.note != note || voice.stage == 4) continue;
        voice.gate = false;
        voice.stage = 4;
        if (voice.env <= 0.0f) {
            voice.active = false;
        } else {
            voice.releaseStep = voice.env / (rel * m_sr);
        }
    }
}

void Engine::updateVoiceIncrements(const Block& block, float pitchLfo) {
    for (auto& voice : m_voices) {
        if (!voice.active) continue;
        const float freq = noteFrequency(voice.note, block.detune + pitchLfo);
        voice.inc[0] = freq / m_sr;
        voice.inc[1] = freq * block.fmRatio / m_sr;
        voice.inc[2] = freq * block.fmRatio * 2.0f / m_sr;
        voice.inc[3] = freq * block.fmRatio * 3.0f / m_sr;
    }
}

void Engine::updateEnvelopeSteps(const Block& block) {
    for (auto& voice : m_voices) {
        if (!voice.active) continue;
        if (voice.stage == 1) {
            voice.attackStep = 1.0f / (std::max(0.001f, block.attack) * m_sr);
        } else if (voice.stage == 2) {
            const float span = std::max(0.0f, 1.0f - block.sustain);
            voice.decayStep = span /
                              (std::max(0.005f, block.decay) * m_sr);
        } else if (voice.stage == 3) {
            voice.env = block.sustain;
            if (block.sustain <= 0.0f) voice.active = false;
        }
    }
}

float Engine::renderVoice(Voice& voice, const Block& block, float fmAmount) {
    const float index = std::clamp(fmAmount, 0.0f, 1.0f) * 8.0f;
    const int topology = int(std::lround(block.topology));
    const float p1 = std::sin(float(kTwoPi) * float(voice.phase[1]));
    const float p2 = std::sin(float(kTwoPi) * float(voice.phase[2]));
    const float p3 = std::sin(float(kTwoPi) * float(voice.phase[3]));
    float out = 0.0f;
    switch (topology) {
        case 0: {
            const float m3 = std::sin(float(kTwoPi) * float(voice.phase[3]));
            const float m2 = std::sin(float(kTwoPi) * float(voice.phase[2]) +
                                      index * m3);
            const float m1 = std::sin(float(kTwoPi) * float(voice.phase[1]) +
                                      index * m2);
            out = std::sin(float(kTwoPi) * float(voice.phase[0]) +
                           index * m1);
            break;
        }
        case 1:
            out = std::sin(float(kTwoPi) * float(voice.phase[0]) +
                           index * (0.60f * p1 + 0.30f * p2 + 0.15f * p3));
            break;
        case 2:
            out = 0.5f *
                  (std::sin(float(kTwoPi) * float(voice.phase[0]) +
                            index * p1) +
                   std::sin(float(kTwoPi) * float(voice.phase[2]) +
                            index * p3));
            break;
        default:
            out = std::sin(float(kTwoPi) * float(voice.phase[0]) +
                           index * (p1 + 0.5f * p2));
            break;
    }

    for (int i = 0; i < 4; ++i) {
        voice.phase[i] += voice.inc[i];
        voice.phase[i] -= std::floor(voice.phase[i]);
    }

    if (voice.stage == 1) {
        voice.env += voice.attackStep;
        if (voice.env >= 1.0f) {
            voice.env = 1.0f;
            voice.stage = 2;
            const float span = std::max(0.0f, 1.0f - block.sustain);
            voice.decayStep = span /
                              (std::max(0.005f, block.decay) * m_sr);
        }
    } else if (voice.stage == 2) {
        voice.env -= voice.decayStep;
        if (voice.env <= block.sustain) {
            voice.env = block.sustain;
            voice.stage = 3;
            if (voice.env <= 0.0f) voice.active = false;
        }
    } else if (voice.stage == 3) {
        voice.env = block.sustain;
        if (voice.env <= 0.0f) voice.active = false;
    } else if (voice.stage == 4) {
        voice.env -= voice.releaseStep;
        if (voice.env <= 0.0f) {
            voice.env = 0.0f;
            voice.active = false;
        }
    }

    return out * voice.env * voice.velocity;
}

float Engine::lfoValue(int shape) {
    const float phase = m_lfoPhase;
    switch (shape) {
        case 1:
            return 1.0f - 4.0f * std::abs(phase - 0.5f);
        case 2:
            return 2.0f * phase - 1.0f;
        case 3:
            return phase < 0.5f ? 1.0f : -1.0f;
        default:
            return std::sin(float(kTwoPi) * phase);
    }
}

float Engine::processFx(float dry, const Block& block) {
    if (m_delay.size() < 2) return dry;
    const int size = int(m_delay.size());
    const int delaySamples = std::clamp(
        int(block.fxTime * m_sr), 1, size - 1);
    int read = m_delayWrite - delaySamples;
    if (read < 0) read += size;
    const float delayed = m_delay[size_t(read)];
    const float cutoff = std::clamp(block.fxTone, 100.0f, m_sr * 0.45f);
    const float coeff =
        1.0f - std::exp(-float(kTwoPi) * cutoff / m_sr);
    m_delayLp += coeff * (delayed - m_delayLp);
    m_delay[size_t(m_delayWrite)] =
        std::clamp(dry + m_delayLp * block.fxFeedback, -2.0f, 2.0f);
    ++m_delayWrite;
    if (m_delayWrite >= size) m_delayWrite = 0;
    return dry * (1.0f - block.fxMix) + m_delayLp * block.fxMix;
}

void Engine::render(float* interleaved, int frames, int channels) {
    if (!interleaved || frames <= 0 || (channels != 1 && channels != 2)) return;

    drainEvents();
    const Block block = readBlock();
    const float pitchLfo =
        block.lfoDest == 0 ? lfoValue(block.lfoShape) * block.lfoDepth * 2.0f
                           : 0.0f;
    updateVoiceIncrements(block, pitchLfo);
    updateEnvelopeSteps(block);

    const float liveLevel = m_liveLevel.load(std::memory_order_relaxed);
    const float master = m_masterLevel.load(std::memory_order_relaxed);
    const int armed = m_armedTrack.load(std::memory_order_relaxed);
    const bool playing = m_playing.load(std::memory_order_relaxed);
    const bool recording = m_recording.load(std::memory_order_relaxed);
    const int64_t capacity = m_tape.capacity();

    for (int frame = 0; frame < frames; ++frame) {
        const float lfo = lfoValue(block.lfoShape) * block.lfoDepth;
        m_lfoPhase += block.lfoRate / m_sr;
        m_lfoPhase -= std::floor(m_lfoPhase);

        float fmAmount = block.fmAmount;
        if (block.lfoDest == 1) fmAmount += lfo * 0.5f;
        fmAmount = std::clamp(fmAmount, 0.0f, 1.0f);

        float live = 0.0f;
        for (auto& voice : m_voices) {
            if (voice.active) live += renderVoice(voice, block, fmAmount);
        }
        live = processFx(live, block);
        if (block.lfoDest == 2) live *= 1.0f + lfo * 0.5f;

        float tapeL = 0.0f;
        float tapeR = 0.0f;
        if (playing && capacity > 0) {
            for (int track = 0; track < kTracks; ++track) {
                if (recording && track == armed) continue;
                if (m_trackMute[track].load(std::memory_order_relaxed)) {
                    continue;
                }
                const float sample =
                    float(m_tape.read(track)) / 32768.0f *
                    m_trackLevel[track].load(std::memory_order_relaxed);
                float l = 0.0f;
                float r = 0.0f;
                panGains(m_trackPan[track].load(std::memory_order_relaxed),
                         l, r);
                tapeL += sample * l;
                tapeR += sample * r;
            }
            if (recording) m_tape.write(armed, live);
            m_tape.advance();
            if (m_tape.finished() || m_tape.position() >= capacity) {
                m_playing.store(false, std::memory_order_relaxed);
                m_recording.store(false, std::memory_order_relaxed);
            }
        }

        const float livePan =
            block.lfoDest == 3 ? std::clamp(lfo * 0.8f, -1.0f, 1.0f) : 0.0f;
        float liveL = 0.0f;
        float liveR = 0.0f;
        panGains(livePan, liveL, liveR);
        const float liveOut = live * liveLevel;
        float outL = tapeL + liveOut * liveL;
        float outR = tapeR + liveOut * liveR;
        outL = std::clamp(outL * master, -1.0f, 1.0f);
        outR = std::clamp(outR * master, -1.0f, 1.0f);
        if (channels == 2) {
            interleaved[frame * 2] = outL;
            interleaved[frame * 2 + 1] = outR;
        } else {
            interleaved[frame] = 0.5f * (outL + outR);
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

bool Engine::saveProject(const std::string& directory) {
    m_playing.store(false);
    m_recording.store(false);
    std::error_code ec;
    std::filesystem::create_directories(directory, ec);
    if (ec) return false;

    nlohmann::json j;
    j["version"] = 1;
    j["params"] = nlohmann::json::array();
    for (int i = 0; i < kParamCount; ++i) j["params"].push_back(param(i));
    j["mixer"]["levels"] = nlohmann::json::array();
    j["mixer"]["pans"] = nlohmann::json::array();
    for (int i = 0; i < kTracks; ++i) {
        j["mixer"]["levels"].push_back(trackLevel(i));
        j["mixer"]["pans"].push_back(trackPan(i));
    }
    j["mixer"]["live"] = liveLevel();
    j["mixer"]["master"] = masterLevel();
    j["mixer"]["mutes"] = nlohmann::json::array();
    for (int i = 0; i < kTracks; ++i) {
        j["mixer"]["mutes"].push_back(trackMute(i));
    }
    j["tape"]["position"] = m_tape.position();
    j["tape"]["armed"] = armedTrack();
    j["tape"]["speed"] = m_tape.speed();
    j["tape"]["reverse"] = m_tape.reverse();
    j["tape"]["loop"] = m_tape.loop();
    j["tape"]["loopIn"] = m_tape.loopIn();
    j["tape"]["loopOut"] = m_tape.loopOut();
    j["tape"]["used"] = nlohmann::json::array();
    for (int i = 0; i < kTracks; ++i) {
        j["tape"]["used"].push_back(m_tape.usedLength(i));
    }

    const auto path = std::filesystem::path(directory) / "project.json";
    std::ofstream out(path);
    if (!out) return false;
    out << j.dump(2);
    if (!out) return false;
    if (m_tape.capacity() > 0 && !m_tape.savePcm(directory)) return false;
    return true;
}

bool Engine::loadProject(const std::string& directory) {
    m_playing.store(false);
    m_recording.store(false);
    const auto path = std::filesystem::path(directory) / "project.json";
    std::ifstream in(path);
    if (!in) return false;
    nlohmann::json j;
    try {
        in >> j;
    } catch (...) {
        return false;
    }
    if (j.value("version", 1) != 1) return false;

    if (j.contains("params") && j["params"].is_array()) {
        const auto& params = j["params"];
        for (int i = 0; i < kParamCount && i < int(params.size()); ++i) {
            if (params[i].is_number()) setParam(i, params[i].get<float>());
        }
    }
    if (j.contains("mixer")) {
        const auto& mixer = j["mixer"];
        if (mixer.contains("levels") && mixer["levels"].is_array()) {
            for (int i = 0; i < kTracks &&
                            i < int(mixer["levels"].size()); ++i) {
                setTrackLevel(i, mixer["levels"][i].get<float>());
            }
        }
        if (mixer.contains("pans") && mixer["pans"].is_array()) {
            for (int i = 0; i < kTracks &&
                            i < int(mixer["pans"].size()); ++i) {
                setTrackPan(i, mixer["pans"][i].get<float>());
            }
        }
        if (mixer.contains("live")) setLiveLevel(mixer["live"].get<float>());
        if (mixer.contains("master")) {
            setMasterLevel(mixer["master"].get<float>());
        }
        if (mixer.contains("mutes") && mixer["mutes"].is_array()) {
            for (int i = 0; i < kTracks &&
                            i < int(mixer["mutes"].size()); ++i) {
                setTrackMute(i, mixer["mutes"][i].get<bool>());
            }
        }
    }
    if (m_tape.capacity() > 0) m_tape.loadPcm(directory);
    if (j.contains("tape")) {
        const auto& tape = j["tape"];
        if (tape.contains("armed")) setArmedTrack(tape["armed"].get<int>());
        if (tape.contains("position")) {
            m_tape.setPosition(tape["position"].get<int64_t>());
        }
        if (tape.contains("speed")) {
            m_tape.setSpeed(tape["speed"].get<float>());
        }
        if (tape.contains("reverse")) {
            m_tape.setReverse(tape["reverse"].get<bool>());
        }
        if (tape.contains("loop")) {
            m_tape.setLoop(tape["loop"].get<bool>());
        }
        if (tape.contains("loopIn")) {
            m_tape.setLoopIn(tape["loopIn"].get<int64_t>());
        }
        if (tape.contains("loopOut")) {
            m_tape.setLoopOut(tape["loopOut"].get<int64_t>());
        }
    }
    return true;
}

}  // namespace nop
