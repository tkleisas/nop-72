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
    const float engineDefaults[kSynthEngineCount][kSlots] = {
        {0.35f, 0.50f, 0.00f, 0.50f},  // FM amount ratio topology detune
        {0.50f, 0.50f, 0.00f, 0.50f},  // pulse width detune sub tone
        {0.35f, 0.55f, 0.50f, 0.45f},  // string damp bright detune decay
        {0.35f, 0.50f, 0.00f, 0.55f},  // wave shape detune sub tone
        {0.50f, 0.00f, 0.55f, 0.00f},  // cluster spread fifth tone oct
        {0.50f, 0.20f, 0.60f, 0.70f},  // noise color crackle tone level
        {0.55f, 0.50f, 0.62f, 0.30f},  // VA shape detune cutoff reso
    };
    for (int e = 0; e < kSynthEngineCount; ++e) {
        for (int i = 0; i < kSlots; ++i) {
            m_engineParams[e][i].store(engineDefaults[e][i]);
        }
    }
    const float fxDefaults[4][kSlots] = {
        {0.30f, 0.30f, 0.60f, 0.20f},  // delay time feedback tone mix
        {0.25f, 0.50f, 0.60f, 0.35f},  // chorus rate depth tone mix
        {0.35f, 0.55f, 0.50f, 0.50f},  // drive drive tone asym mix
        {0.75f, 0.40f, 0.60f, 0.50f},  // crush bits rate tone mix
    };
    for (int e = 0; e < 4; ++e) {
        for (int i = 0; i < kSlots; ++i) {
            m_fxParams[e][i].store(fxDefaults[e][i]);
        }
    }
    const float drumDefaults[kParamCount] = {
        0.50f, 0.35f, 0.55f, 0.30f,  // TUNE DECAY TONE NOISE
        0.05f, 0.35f, 0.00f, 0.20f,  // A D S R (one-shot sustain 0)
        0.30f, 0.30f, 0.60f, 0.20f,  // FX
        0.40f, 0.00f, 0.00f, 0.00f,  // LFO
    };
    for (int i = 0; i < kParamCount; ++i) {
        m_drumParams[i].store(drumDefaults[i]);
    }
    for (int i = 0; i < kTracks; ++i) {
        m_trackLevel[i].store(0.8f);
        m_trackPan[i].store(0.0f);
        m_trackMute[i].store(false);
        m_trackSolo[i].store(false);
        m_trackEq[i].store(0.5f);
        m_trackMeter[i].store(0.0f);
    }
    m_masterDrive.store(0.0f);
    m_compThreshold.store(1.0f);
    m_compRatio.store(0.14f);
}

Engine::~Engine() { m_journal.close(); }

void Engine::prepare(double sampleRate, double tapeSeconds) {
    if (!(sampleRate >= 8000.0) || sampleRate > 384000.0) sampleRate = 48000.0;
    m_sampleRate.store(sampleRate, std::memory_order_relaxed);
    m_sr = float(sampleRate);
    m_tapeSeconds = std::max(0.0, tapeSeconds);
    const int seconds = int(m_tapeSeconds);
    m_tape.prepare(int(m_sr), seconds);
    m_seq.prepare(sampleRate);
    m_delay.assign(size_t(std::max(2, int(m_sr))), 0.0f);
    m_eqCoeff = 1.0f - std::exp(-2.0f * float(kTwoPi) * 700.0f / m_sr);
    reset();
}

void Engine::prepareStream(double sampleRate) {
    if (m_delay.size() > 1 && sampleRate == m_sr) return;
    prepare(sampleRate, m_tapeSeconds);
}

void Engine::reset() {
    for (auto& voice : m_voices) voice = Voice{};
    for (auto& voice : m_drumVoices) voice = DrumVoice{};
    m_activeVoices.store(0, std::memory_order_relaxed);
    m_drumActiveMask.store(0, std::memory_order_relaxed);
    m_lastInstrument = int(instrument());
    m_queueRead.store(0, std::memory_order_relaxed);
    m_queueWrite.store(0, std::memory_order_relaxed);
    m_activeVoices.store(0, std::memory_order_relaxed);
    m_age = 0;
    m_delayWrite = 0;
    m_delayLp = 0.0f;
    std::fill(m_delay.begin(), m_delay.end(), 0.0f);
    m_lfoPhase = 0.0f;
    for (float& state : m_eqState) state = 0.0f;
    m_compEnv = 0.0f;
    m_breakPhase = 0;
    for (auto& meter : m_trackMeter) meter.store(0.0f);
    m_masterMeter.store(0.0f);
    m_gainReduction.store(0.0f);
    m_tape.setPosition(int64_t(0));
    m_seq.stop();
    m_seq.clearHeld();
    m_seqClockRunning = false;
    m_lastSeqType = -1;
    m_lastSeqEnabled = false;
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
    const Instrument instr = instrument();
    const Block block = instr == Instrument::Drum ? readDrumBlock()
                                                   : readBlock();
    const bool playingNow = m_playing.load(std::memory_order_relaxed);
    const bool arpLike =
        m_seq.enabled() &&
        (m_seq.type() == SeqType::Arp || m_seq.type() == SeqType::Tombola);
    while (read != write) {
        const NoteEvent event = m_queue[read % kQueueSize];
        if (event.note < 0) {
            for (auto& voice : m_voices) voice = Voice{};
            for (auto& voice : m_drumVoices) voice = DrumVoice{};
            m_seq.clearHeld();
        } else if (event.on) {
            if (arpLike) {
                m_seq.addHeld(event.note);
            } else {
                if (instr == Instrument::Drum) {
                    startDrum(event.note, event.velocity, block);
                } else {
                    startVoice(event.note, event.velocity, block);
                }
            }
            if (playingNow && m_seq.recording() &&
                m_seq.type() == SeqType::Endless) {
                m_seq.recordEndless(event.note, event.velocity);
            }
        } else {
            if (arpLike) {
                m_seq.removeHeld(event.note);
            } else if (instr != Instrument::Drum) {
                releaseVoice(event.note, block.release);
            }
        }
        ++read;
    }
    m_queueRead.store(read, std::memory_order_release);
}

float Engine::clamp01(float value) {
    if (!std::isfinite(value)) return 0.0f;
    return std::clamp(value, 0.0f, 1.0f);
}

float Engine::mapDrumActual(int index, float normalized) {
    const float v = clamp01(normalized);
    switch (index) {
        case 0:
            return 0.5f + 1.5f * v;
        case 1:
            return 0.02f * std::pow(75.0f, v);
        case 2:
            return 200.0f * std::pow(60.0f, v);
        case 3:
            return v;
        default:
            return mapActual(index, normalized);
    }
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
    if (index < kSlots) {
        m_engineParams[synthEngine()][index].store(
            clamp01(normalized), std::memory_order_relaxed);
        return;
    }
    if (index >= 8 && index < 12) {
        m_fxParams[fxType()][index - 8].store(
            clamp01(normalized), std::memory_order_relaxed);
        return;
    }
    m_params[index].store(clamp01(normalized), std::memory_order_relaxed);
}

float Engine::param(int index) const {
    if (index < 0 || index >= kParamCount) return 0.0f;
    if (index < kSlots) {
        return m_engineParams[synthEngine()][index].load(
            std::memory_order_relaxed);
    }
    if (index >= 8 && index < 12) {
        return m_fxParams[fxType()][index - 8].load(
            std::memory_order_relaxed);
    }
    return m_params[index].load(std::memory_order_relaxed);
}

float Engine::engineParam(int engine, int index) const {
    if (engine < 0 || engine >= kSynthEngineCount || index < 0 ||
        index >= kSlots) {
        return 0.0f;
    }
    return m_engineParams[engine][index].load(std::memory_order_relaxed);
}

void Engine::setEngineParam(int engine, int index, float normalized) {
    if (engine < 0 || engine >= kSynthEngineCount || index < 0 ||
        index >= kSlots) {
        return;
    }
    m_engineParams[engine][index].store(clamp01(normalized),
                                        std::memory_order_relaxed);
}

float Engine::actual(int index) const {
    if (index < 0 || index >= kParamCount) return 0.0f;
    if (index < 4) {
        const int engine = synthEngine();
        if (engine == int(SynthEngine::Pulse)) {
            return mapPulseActual(index, param(index));
        }
        if (engine == int(SynthEngine::String)) {
            return mapStringActual(index, param(index));
        }
        if (engine == int(SynthEngine::Wave)) {
            return mapWaveActual(index, param(index));
        }
        if (engine == int(SynthEngine::Cluster)) {
            return mapClusterActual(index, param(index));
        }
        if (engine == int(SynthEngine::Noise)) {
            return mapNoiseActual(index, param(index));
        }
        if (engine == int(SynthEngine::Va)) {
            return mapVaActual(index, param(index));
        }
    }
    if (index >= 8 && index < 12) {
        return mapFxActual(index, param(index), fxType());
    }
    return mapActual(index, param(index));
}

float Engine::mapPulseActual(int index, float normalized) {
    const float v = clamp01(normalized);
    switch (index) {
        case 0:
            return 0.05f + 0.90f * v;
        case 1:
            return (v * 2.0f - 1.0f) * 0.35f;
        case 2:
            return v;
        case 3:
            return 200.0f * std::pow(60.0f, v);
        default:
            return mapActual(index, normalized);
    }
}

float Engine::mapStringActual(int index, float normalized) {
    const float v = clamp01(normalized);
    switch (index) {
        case 0:
            return v;
        case 1:
            return v;
        case 2:
            return (v * 2.0f - 1.0f) * 0.20f;
        case 3:
            return 0.3f + 5.0f * v;
        default:
            return mapActual(index, normalized);
    }
}

float Engine::mapWaveActual(int index, float normalized) {
    const float v = clamp01(normalized);
    switch (index) {
        case 0:
            return v;
        case 1:
            return (v * 2.0f - 1.0f) * 0.35f;
        case 2:
            return v;
        case 3:
            return 200.0f * std::pow(60.0f, v);
        default:
            return mapActual(index, normalized);
    }
}

float Engine::mapClusterActual(int index, float normalized) {
    const float v = clamp01(normalized);
    switch (index) {
        case 0:
            return v;
        case 1:
            return v;
        case 2:
            return 200.0f * std::pow(60.0f, v);
        case 3:
            return v;
        default:
            return mapActual(index, normalized);
    }
}

float Engine::mapNoiseActual(int index, float normalized) {
    const float v = clamp01(normalized);
    switch (index) {
        case 0:
            return v;
        case 1:
            return v;
        case 2:
            return 200.0f * std::pow(60.0f, v);
        case 3:
            return 0.1f + 0.9f * v;
        default:
            return mapActual(index, normalized);
    }
}

float Engine::mapVaActual(int index, float normalized) {
    const float v = clamp01(normalized);
    switch (index) {
        case 0:
            return v;
        case 1:
            return (v * 2.0f - 1.0f) * 0.50f;
        case 2:
            return 40.0f * std::pow(450.0f, v);
        case 3:
            return v;
        default:
            return mapActual(index, normalized);
    }
}

float Engine::mapFxActual(int index, float normalized, int type) {
    const float v = clamp01(normalized);
    const int slot = index - 8;
    if (type == int(InsertFx::Chorus)) {
        switch (slot) {
            case 0:
                return 0.05f * std::pow(100.0f, v);
            case 1:
                return v;
            case 2:
                return 200.0f * std::pow(60.0f, v);
            case 3:
                return v;
            default:
                break;
        }
    } else if (type == int(InsertFx::Drive)) {
        switch (slot) {
            case 0:
                return v;
            case 1:
                return 200.0f * std::pow(60.0f, v);
            case 2:
                return v;
            case 3:
                return v;
            default:
                break;
        }
    } else if (type == int(InsertFx::Bitcrush)) {
        switch (slot) {
            case 0:
                return 16.0f - 12.0f * v;
            case 1:
                return 1.0f + 31.0f * v;
            case 2:
                return 200.0f * std::pow(60.0f, v);
            case 3:
                return v;
            default:
                break;
        }
    }
    return mapActual(index, normalized);
}

void Engine::setInstrument(Instrument value) {
    m_instrument.store(int(value), std::memory_order_relaxed);
    if (value != Instrument::Drum) {
        m_synthEngine.store(int(value), std::memory_order_relaxed);
    }
}

void Engine::setSynthEngine(int engine) {
    const int clamped = std::clamp(engine, 0, kSynthEngineCount - 1);
    m_synthEngine.store(clamped, std::memory_order_relaxed);
    if (instrument() != Instrument::Drum) {
        m_instrument.store(clamped, std::memory_order_relaxed);
    }
}

void Engine::setFxType(int type) {
    m_fxType.store(std::clamp(type, 0, 3), std::memory_order_relaxed);
    m_fxPhase = 0.0f;
    m_delayLp = 0.0f;
    m_crushHold = 0.0f;
    m_crushCounter = 0;
}

void Engine::setDrumParam(int index, float normalized) {
    if (index < 0 || index >= kParamCount) return;
    m_drumParams[index].store(clamp01(normalized),
                              std::memory_order_relaxed);
}

float Engine::drumParam(int index) const {
    if (index < 0 || index >= kParamCount) return 0.0f;
    return m_drumParams[index].load(std::memory_order_relaxed);
}

float Engine::drumActual(int index) const {
    if (index < 0 || index >= kParamCount) return 0.0f;
    if (index >= 8 && index < 12) {
        return mapFxActual(index, drumParam(index), fxType());
    }
    return mapDrumActual(index, drumParam(index));
}

bool Engine::loadDrumSample(int pad, const std::string& path,
                            std::string* error) {
    if (pad < 0 || pad >= 8) return false;
    auto sample = std::make_unique<Sample>();
    if (!loadWav(path, *sample, error)) return false;
    sample->name = std::filesystem::path(path).filename().string();
    m_drumSampleNames[pad] = sample->name;
    const Sample* raw = sample.get();
    m_sampleStorage.push_back(std::move(sample));
    m_drumSamples[pad].store(raw, std::memory_order_release);
    return true;
}

void Engine::clearDrumSample(int pad) {
    if (pad < 0 || pad >= 8) return;
    m_drumSampleNames[pad].clear();
    m_drumSamples[pad].store(nullptr, std::memory_order_release);
}

bool Engine::drumSampleLoaded(int pad) const {
    if (pad < 0 || pad >= 8) return false;
    return m_drumSamples[pad].load(std::memory_order_acquire) != nullptr;
}

std::string Engine::drumSampleName(int pad) const {
    if (pad < 0 || pad >= 8) return {};
    return m_drumSampleNames[size_t(pad)];
}

int Engine::drumSampleCount() const {
    int count = 0;
    for (int i = 0; i < 8; ++i) {
        if (drumSampleLoaded(i)) ++count;
    }
    return count;
}

Engine::Block Engine::readDrumBlock() const {
    Block block;
    block.drumTune = mapDrumActual(0, drumParam(0));
    block.drumDecay = mapDrumActual(1, drumParam(1));
    block.drumTone = mapDrumActual(2, drumParam(2));
    block.drumNoise = mapDrumActual(3, drumParam(3));
    block.attack = std::max(0.001f, mapDrumActual(4, drumParam(4)));
    block.decay = std::max(0.005f, mapDrumActual(5, drumParam(5)));
    block.sustain = clamp01(mapDrumActual(6, drumParam(6)));
    block.release = std::max(0.005f, mapDrumActual(7, drumParam(7)));
    block.fxType = fxType();
    block.fxA = drumActual(8);
    block.fxB = drumActual(9);
    block.fxC = drumActual(10);
    block.fxD = drumActual(11);
    block.lfoRate = mapActual(12, drumParam(12));
    block.lfoDepth = mapActual(13, drumParam(13));
    block.lfoShape = int(std::lround(mapActual(14, drumParam(14))));
    block.lfoDest = int(std::lround(mapActual(15, drumParam(15))));
    return block;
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
    block.fxType = fxType();
    block.fxA = actual(8);
    block.fxB = actual(9);
    block.fxC = actual(10);
    block.fxD = actual(11);
    block.lfoRate = mapActual(12, param(12));
    block.lfoDepth = mapActual(13, param(13));
    block.lfoShape = int(std::lround(mapActual(14, param(14))));
    block.lfoDest = int(std::lround(mapActual(15, param(15))));
    block.pulseWidth = mapPulseActual(0, param(0));
    block.pulseDetune = mapPulseActual(1, param(1));
    block.pulseSub = mapPulseActual(2, param(2));
    block.pulseTone = mapPulseActual(3, param(3));
    block.stringDamp = mapStringActual(0, param(0));
    block.stringBright = mapStringActual(1, param(1));
    block.stringDetune = mapStringActual(2, param(2));
    block.stringDecay = mapStringActual(3, param(3));
    block.waveShape = mapWaveActual(0, param(0));
    block.waveDetune = mapWaveActual(1, param(1));
    block.waveSub = mapWaveActual(2, param(2));
    block.waveTone = mapWaveActual(3, param(3));
    block.clusterSpread = mapClusterActual(0, param(0));
    block.clusterFifth = mapClusterActual(1, param(1));
    block.clusterTone = mapClusterActual(2, param(2));
    block.clusterOct = mapClusterActual(3, param(3));
    block.noiseColor = mapNoiseActual(0, param(0));
    block.noiseCrackle = mapNoiseActual(1, param(1));
    block.noiseTone = mapNoiseActual(2, param(2));
    block.noiseLevel = mapNoiseActual(3, param(3));
    block.vaShape = mapVaActual(0, param(0));
    block.vaDetune = mapVaActual(1, param(1));
    block.vaCutoff = mapVaActual(2, param(2));
    block.vaReso = mapVaActual(3, param(3));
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

void Engine::setTrackSolo(int track, bool solo) {
    if (track < 0 || track >= kTracks) return;
    m_trackSolo[track].store(solo, std::memory_order_relaxed);
}

bool Engine::trackSolo(int track) const {
    if (track < 0 || track >= kTracks) return false;
    return m_trackSolo[track].load(std::memory_order_relaxed);
}

bool Engine::trackAudible(int track) const {
    if (track < 0 || track >= kTracks) return false;
    bool anySolo = false;
    for (int i = 0; i < kTracks; ++i) {
        anySolo = anySolo ||
                  m_trackSolo[i].load(std::memory_order_relaxed);
    }
    const bool solo = m_trackSolo[track].load(std::memory_order_relaxed);
    const bool mute = m_trackMute[track].load(std::memory_order_relaxed);
    return solo || (!anySolo && !mute);
}

void Engine::setTrackEq(int track, float normalized) {
    if (track < 0 || track >= kTracks) return;
    m_trackEq[track].store(clamp01(normalized),
                           std::memory_order_relaxed);
}

float Engine::trackEq(int track) const {
    if (track < 0 || track >= kTracks) return 0.5f;
    return m_trackEq[track].load(std::memory_order_relaxed);
}

void Engine::setMasterDrive(float normalized) {
    m_masterDrive.store(clamp01(normalized), std::memory_order_relaxed);
}

float Engine::masterDrive() const {
    return m_masterDrive.load(std::memory_order_relaxed);
}

void Engine::setCompressorThreshold(float normalized) {
    m_compThreshold.store(clamp01(normalized), std::memory_order_relaxed);
}

float Engine::compressorThreshold() const {
    return m_compThreshold.load(std::memory_order_relaxed);
}

void Engine::setCompressorRatio(float normalized) {
    m_compRatio.store(clamp01(normalized), std::memory_order_relaxed);
}

float Engine::compressorRatio() const {
    return m_compRatio.load(std::memory_order_relaxed);
}

float Engine::gainReduction() const {
    return m_gainReduction.load(std::memory_order_relaxed);
}

float Engine::trackMeter(int track) const {
    if (track < 0 || track >= kTracks) return 0.0f;
    return m_trackMeter[track].load(std::memory_order_relaxed);
}

float Engine::masterMeter() const {
    return m_masterMeter.load(std::memory_order_relaxed);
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

void Engine::setTapeBits(float normalized) {
    m_tapeBits.store(clamp01(normalized), std::memory_order_relaxed);
}

float Engine::tapeBits() const {
    return m_tapeBits.load(std::memory_order_relaxed);
}

void Engine::setTapeBreak(bool enabled) {
    m_tapeBreak.store(enabled, std::memory_order_relaxed);
    if (!enabled) m_breakPhase = 0;
}

bool Engine::tapeBreak() const {
    return m_tapeBreak.load(std::memory_order_relaxed);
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

    const Instrument engine = instrument();
    if (engine == Instrument::Pulse) {
        const float freq = noteFrequency(note, block.pulseDetune);
        target->inc[0] = freq / m_sr;
        target->inc[1] = noteFrequency(note, block.pulseDetune + 0.07f) /
                         m_sr;
        target->inc[2] = noteFrequency(note, block.pulseDetune - 0.07f) /
                         m_sr;
        target->inc[3] = freq * 0.5f / m_sr;
    } else if (engine == Instrument::String) {
        const float freq = noteFrequency(note, block.stringDetune);
        target->stringDelay = std::clamp(m_sr / std::max(20.0f, freq),
                                         8.0f, 4000.0f);
        seedString(*target, block);
    } else if (engine == Instrument::Wave) {
        const float freq = noteFrequency(note, block.waveDetune);
        target->inc[0] = freq / m_sr;
        target->inc[1] =
            noteFrequency(note, block.waveDetune + 0.07f) / m_sr;
        target->inc[2] =
            noteFrequency(note, block.waveDetune - 0.07f) / m_sr;
        target->inc[3] = freq * 0.5f / m_sr;
    } else if (engine == Instrument::Cluster) {
        const float spread = 0.02f + 0.30f * block.clusterSpread;
        target->inc[0] = noteFrequency(note, -spread) / m_sr;
        target->inc[1] = noteFrequency(note, spread) / m_sr;
        target->inc[2] =
            noteFrequency(note, 7.0f * block.clusterFifth) / m_sr;
        target->inc[3] = noteFrequency(note, 12.0f) / m_sr;
    } else if (engine == Instrument::Noise) {
        target->noise = 0x9e3779b9u * uint32_t(note + 3) +
                        uint32_t(++m_age);
        target->crackleEnv = 0.0f;
    } else if (engine == Instrument::Va) {
        const float freq = noteFrequency(note, block.vaDetune);
        target->inc[0] = freq / m_sr;
        target->inc[1] =
            noteFrequency(note, block.vaDetune + 0.08f) / m_sr;
        target->inc[2] =
            noteFrequency(note, block.vaDetune - 0.08f) / m_sr;
        target->inc[3] = freq * 0.5f / m_sr;
    } else {
        const float freq = noteFrequency(note, block.detune);
        target->inc[0] = freq / m_sr;
        target->inc[1] = freq * block.fmRatio / m_sr;
        target->inc[2] = freq * block.fmRatio * 2.0f / m_sr;
        target->inc[3] = freq * block.fmRatio * 3.0f / m_sr;
    }
    m_lastNote.store(note, std::memory_order_relaxed);
}

void Engine::seedString(Voice& voice, const Block& block) {
    const int length = std::clamp(int(std::ceil(voice.stringDelay)), 8,
                                  int(voice.stringLine.size()) - 1);
    uint32_t seed = 0x9e3779b9u * uint32_t(voice.note + 2) +
                    uint32_t(++m_age);
    const float brightness = 0.05f + 0.95f * block.stringBright;
    float lowpass = 0.0f;
    for (int i = 0; i < length; ++i) {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        const float noise = float(int32_t(seed)) / 2147483648.0f;
        lowpass += brightness * (noise - lowpass);
        voice.stringLine[size_t(i)] = lowpass;
    }
    voice.stringWrite = length % int(voice.stringLine.size());
    voice.stringFilter = 0.0f;
}

float Engine::pulseSample(double phase, double increment, float width) {
    const float dt = float(std::clamp(increment, 1.0e-7, 0.5));
    const float w = std::clamp(width, 0.02f, 0.98f);
    float value = phase < double(w) ? 1.0f : -1.0f;
    auto blep = [dt](float t) {
        if (t < dt) {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt) {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    };
    value += blep(float(phase));
    double edge = phase - double(w);
    if (edge < 0.0) edge += 1.0;
    value -= blep(float(edge));
    return value;
}

float Engine::renderPulseVoice(Voice& voice, const Block& block) {
    const float width = block.pulseWidth;
    float out = pulseSample(voice.phase[0], voice.inc[0], width);
    out += 0.55f * pulseSample(voice.phase[1], voice.inc[1], width);
    out += 0.55f * pulseSample(voice.phase[2], voice.inc[2], width);
    out += 0.70f * block.pulseSub *
           pulseSample(voice.phase[3], voice.inc[3], 0.5f);
    for (int i = 0; i < 4; ++i) {
        voice.phase[i] += voice.inc[i];
        voice.phase[i] -= std::floor(voice.phase[i]);
    }
    const float coeff =
        1.0f - std::exp(-float(kTwoPi) * block.pulseTone / m_sr);
    voice.lp += coeff * (out - voice.lp);
    advanceEnvelope(voice, block);
    return voice.lp * voice.env * voice.velocity * 0.35f;
}

float Engine::renderStringVoice(Voice& voice, const Block& block) {
    const int size = int(voice.stringLine.size());
    double read = double(voice.stringWrite) - double(voice.stringDelay);
    while (read < 0.0) read += double(size);
    const int i0 = int(read) % size;
    const int i1 = (i0 + 1) % size;
    const float frac = float(read - std::floor(read));
    const float sample =
        voice.stringLine[size_t(i0)] * (1.0f - frac) +
        voice.stringLine[size_t(i1)] * frac;

    const float damping = 0.05f + 0.90f * (1.0f - block.stringDamp);
    voice.stringFilter += damping * (sample - voice.stringFilter);
    const double decaySamples =
        std::max(0.05f, block.stringDecay) * double(m_sr);
    const float feedback = std::clamp(
        float(std::exp(-6.907755 * double(voice.stringDelay) /
                       decaySamples)),
        0.5f, 0.999f);
    voice.stringLine[size_t(voice.stringWrite)] =
        voice.stringFilter * feedback;
    voice.stringWrite = (voice.stringWrite + 1) % size;

    advanceEnvelope(voice, block);
    return sample * voice.env * voice.velocity * 1.8f;
}

void Engine::startDrum(int note, float velocity, const Block& block) {
    int pad = (note - 48) % 8;
    if (pad < 0) pad += 8;
    pad = std::clamp(pad, 0, 7);

    DrumVoice* target = nullptr;
    for (auto& voice : m_drumVoices) {
        if (!voice.active) {
            target = &voice;
            break;
        }
    }
    if (!target) {
        target = &m_drumVoices[0];
        for (auto& voice : m_drumVoices) {
            if (voice.age < target->age) target = &voice;
        }
    }

    const float baseFreq[8] = {48.0f, 180.0f, 7000.0f, 110.0f,
                               900.0f, 320.0f, 800.0f, 540.0f};
    const float decayScale[8] = {1.0f, 0.65f, 0.22f, 0.80f,
                                 0.45f, 0.50f, 0.20f, 0.50f};
    *target = DrumVoice{};
    target->active = true;
    target->pad = pad;
    target->velocity = velocity;
    target->freq = baseFreq[pad] * block.drumTune;
    target->phase = 0.0;
    target->phase2 = 0.0;
    target->pitchEnv = pad == 0 ? 1.0f : pad == 3 ? 0.6f : 0.0f;
    target->pitchDecay = pad == 0 ? 1.0f / (0.045f * m_sr)
                                  : 1.0f / (0.025f * m_sr);
    target->env = 0.0f;
    target->stage = 1;
    target->attackStep = 1.0f / (block.attack * m_sr);
    const float decayTime =
        std::max(0.02f, block.drumDecay * decayScale[pad]);
    target->decayStep =
        (1.0f - block.sustain) / (decayTime * m_sr);
    target->noise = 0x9e3779b9u * uint32_t(pad + 1) + uint32_t(++m_age);
    target->age = m_age;
    m_lastNote.store(note, std::memory_order_relaxed);
}

float Engine::renderDrumVoice(DrumVoice& voice, const Block& block,
                              const Sample* sample) {
    if (sample && !sample->data.empty()) {
        const int64_t frames = sample->frames();
        if (voice.samplePos >= double(frames)) {
            voice.active = false;
            return 0.0f;
        }
        const double increment =
            (double(sample->sampleRate) / double(m_sr)) *
            double(std::max(0.25f, block.drumTune));
        const int64_t index = int64_t(voice.samplePos);
        const float frac = float(voice.samplePos - double(index));
        const float a = sample->data[size_t(index)];
        const float b = index + 1 < frames
                            ? sample->data[size_t(index + 1)]
                            : 0.0f;
        const float signal = a + (b - a) * frac;
        if (voice.env < 1.0f) {
            voice.env = std::min(1.0f, voice.env + voice.attackStep);
        }
        voice.samplePos += increment;
        const float remaining = float(double(frames) - voice.samplePos);
        const float fade = std::clamp(remaining / 64.0f, 0.0f, 1.0f);
        if (voice.samplePos >= double(frames)) voice.active = false;
        return signal * voice.env * voice.velocity * fade;
    }

    auto nextNoise = [&voice]() {
        uint32_t x = voice.noise;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        voice.noise = x;
        return float(int32_t(x)) / 2147483648.0f;
    };

    const float noise = nextNoise();
    const float pitch = voice.freq * (1.0f + 1.8f * voice.pitchEnv);
    const float osc = std::sin(float(kTwoPi) * float(voice.phase));
    const float osc2 = std::sin(float(kTwoPi) * float(voice.phase2));
    voice.phase += double(pitch) / double(m_sr);
    voice.phase -= std::floor(voice.phase);
    voice.phase2 += double(pitch * 1.5f) / double(m_sr);
    voice.phase2 -= std::floor(voice.phase2);
    voice.pitchEnv = std::max(0.0f, voice.pitchEnv - voice.pitchDecay);

    float signal = 0.0f;
    switch (voice.pad) {
        case 0:
            signal = osc + noise * 0.15f * voice.env;
            break;
        case 1:
            signal = 0.55f * osc + noise * (0.45f + 0.5f * block.drumNoise);
            break;
        case 2: {
            const float coeff = std::min(0.95f, block.drumTone / m_sr);
            voice.lp += coeff * (noise - voice.lp);
            signal = (noise - voice.lp) * 1.4f;
            break;
        }
        case 3:
            signal = 0.85f * osc + noise * 0.1f;
            break;
        case 4: {
            const float bursts = 0.55f + 0.45f *
                std::sin(float(kTwoPi) * float(voice.phase) * 0.05f);
            signal = noise * bursts;
            break;
        }
        case 5:
            signal = 0.25f * (osc + osc2 * 0.7f +
                              std::sin(float(kTwoPi) * float(voice.phase2) *
                                       1.7f) * 0.5f);
            break;
        case 6:
            signal = (osc >= 0.0f ? 0.5f : -0.5f) * 0.7f + noise * 0.2f;
            break;
        default:
            signal = 0.25f * (osc + osc2);
            break;
    }
    const float coeff = std::min(0.95f, block.drumTone / m_sr);
    voice.lp += coeff * (signal - voice.lp);
    signal = voice.lp;

    if (voice.stage == 1) {
        voice.env += voice.attackStep;
        if (voice.env >= 1.0f) {
            voice.env = 1.0f;
            voice.stage = 2;
        }
    } else if (voice.stage == 2) {
        voice.env -= voice.decayStep;
        if (voice.env <= block.sustain) {
            voice.env = block.sustain;
            voice.stage = 3;
        }
    } else if (voice.stage == 3) {
        voice.env = block.sustain;
        if (voice.env <= 0.0f) voice.active = false;
    }
    if (voice.env <= 0.0f && voice.stage >= 2) voice.active = false;

    return signal * voice.env * voice.velocity;
}

void Engine::triggerSeqNote(int note, float velocity, const Block& block) {
    if (instrument() == Instrument::Drum) {
        startDrum(note, velocity, block);
    } else {
        startVoice(note, velocity, block);
    }
}

void Engine::releaseSeqNote(int note, const Block& block) {
    if (note < 0 || instrument() == Instrument::Drum) return;
    releaseVoice(note, block.release);
}

float Engine::sawSample(double phase, double increment) {
    const float dt = float(std::clamp(increment, 1.0e-7, 0.5));
    float t = float(phase);
    float value = 2.0f * t - 1.0f;
    if (t < dt) {
        t /= dt;
        value -= t + t - t * t - 1.0f;
    } else if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        value -= t * t + t + t + 1.0f;
    }
    return value;
}

float Engine::renderWaveVoice(Voice& voice, const Block& block) {
    const float shape = block.waveShape;
    auto oscillator = [&](int index) {
        const double phase = voice.phase[index];
        const double increment = voice.inc[index];
        const float sine = std::sin(float(kTwoPi) * float(phase));
        const float triangle =
            1.0f - 4.0f * std::abs(float(phase) - 0.5f);
        const float saw = sawSample(phase, increment);
        const float square = pulseSample(phase, increment, 0.5f);
        const float position = shape * 3.0f;
        if (position < 1.0f) {
            return sine + (triangle - sine) * position;
        }
        if (position < 2.0f) {
            return triangle + (saw - triangle) * (position - 1.0f);
        }
        return saw + (square - saw) * (position - 2.0f);
    };
    float out = oscillator(0) + 0.60f * oscillator(1) +
                0.60f * oscillator(2) + 0.70f * block.waveSub *
                    pulseSample(voice.phase[3], voice.inc[3], 0.5f);
    for (int i = 0; i < 4; ++i) {
        voice.phase[i] += voice.inc[i];
        voice.phase[i] -= std::floor(voice.phase[i]);
    }
    const float coeff =
        1.0f - std::exp(-float(kTwoPi) * block.waveTone / m_sr);
    voice.lp += coeff * (out - voice.lp);
    advanceEnvelope(voice, block);
    return voice.lp * voice.env * voice.velocity * 0.35f;
}

float Engine::renderClusterVoice(Voice& voice, const Block& block) {
    const float fifthGain = 0.30f * block.clusterFifth;
    const float octGain = 0.25f * block.clusterOct;
    float out = 0.35f * sawSample(voice.phase[0], voice.inc[0]);
    out += 0.35f * sawSample(voice.phase[1], voice.inc[1]);
    out += fifthGain * sawSample(voice.phase[2], voice.inc[2]);
    out += octGain * sawSample(voice.phase[3], voice.inc[3]);
    for (int i = 0; i < 4; ++i) {
        voice.phase[i] += voice.inc[i];
        voice.phase[i] -= std::floor(voice.phase[i]);
    }
    const float coeff =
        1.0f - std::exp(-float(kTwoPi) * block.clusterTone / m_sr);
    voice.lp += coeff * (out - voice.lp);
    advanceEnvelope(voice, block);
    return voice.lp * voice.env * voice.velocity * 0.5f;
}

float Engine::renderNoiseVoice(Voice& voice, const Block& block) {
    voice.noise ^= voice.noise << 13;
    voice.noise ^= voice.noise >> 17;
    voice.noise ^= voice.noise << 5;
    const float white =
        float(int32_t(voice.noise)) / 2147483648.0f;
    const float coeff =
        1.0f - std::exp(-float(kTwoPi) * block.noiseTone / m_sr);
    voice.lp += coeff * (white - voice.lp);
    const float high = white - voice.lp;
    float signal = voice.lp * (1.0f - block.noiseColor) +
                   high * block.noiseColor;
    voice.noise ^= voice.noise << 13;
    voice.noise ^= voice.noise >> 17;
    voice.noise ^= voice.noise << 5;
    const float roll =
        float(voice.noise & 0xffffu) / 65535.0f;
    if (roll < 0.0015f * block.noiseCrackle) {
        voice.crackleEnv = 1.0f;
    }
    voice.crackleEnv *= 0.9994f;
    signal += (roll * 2.0f - 1.0f) * voice.crackleEnv *
              block.noiseCrackle * 1.8f;
    advanceEnvelope(voice, block);
    return signal * voice.env * voice.velocity * block.noiseLevel * 0.7f;
}

float Engine::renderVaVoice(Voice& voice, const Block& block) {
    const float shape = std::clamp(block.vaShape, 0.0f, 1.0f);
    const float width = 0.48f - 0.40f * shape;
    const float sawA = sawSample(voice.phase[0], voice.inc[0]);
    const float pulseB = pulseSample(voice.phase[1], voice.inc[1], width);
    const float sawC = sawSample(voice.phase[2], voice.inc[2]);
    const float sub = pulseSample(voice.phase[3], voice.inc[3], 0.5f);
    const float ring = sawA * pulseB;
    float out = 0.42f * sawA + 0.42f * pulseB + 0.32f * sawC +
                0.22f * sub + 0.10f * ring * (0.5f + shape);
    for (int i = 0; i < 4; ++i) {
        voice.phase[i] += voice.inc[i];
        voice.phase[i] -= std::floor(voice.phase[i]);
    }

    const float cutoff = std::clamp(block.vaCutoff, 30.0f, m_sr * 0.45f);
    const float res = std::clamp(block.vaReso, 0.0f, 1.0f);
    const float g = std::tan(float(kPi) * cutoff / m_sr);
    const float k2 = 2.0f - 1.70f * res;
    auto svfLow = [g](float& ic1, float& ic2, float x, float k) {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v2;
    };
    float filtered = svfLow(voice.vaSvf1[0], voice.vaSvf1[1],
                            std::tanh(out * 1.10f), 2.0f);
    filtered = svfLow(voice.vaSvf2[0], voice.vaSvf2[1], filtered, k2);
    filtered = std::tanh(filtered * (1.0f + 0.7f * res));

    advanceEnvelope(voice, block);
    return filtered * voice.env * voice.velocity * 0.50f;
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
    const int engine = synthEngine();
    for (auto& voice : m_voices) {
        if (!voice.active) continue;
        if (engine == int(SynthEngine::Pulse)) {
            const float freq =
                noteFrequency(voice.note, block.pulseDetune + pitchLfo);
            voice.inc[0] = freq / m_sr;
            voice.inc[1] =
                noteFrequency(voice.note,
                              block.pulseDetune + 0.07f + pitchLfo) /
                m_sr;
            voice.inc[2] =
                noteFrequency(voice.note,
                              block.pulseDetune - 0.07f + pitchLfo) /
                m_sr;
            voice.inc[3] = freq * 0.5f / m_sr;
        } else if (engine == int(SynthEngine::String)) {
            const float freq =
                noteFrequency(voice.note, block.stringDetune + pitchLfo);
            voice.stringDelay = std::clamp(
                m_sr / std::max(20.0f, freq), 8.0f, 4000.0f);
        } else if (engine == int(SynthEngine::Wave)) {
            const float freq =
                noteFrequency(voice.note, block.waveDetune + pitchLfo);
            voice.inc[0] = freq / m_sr;
            voice.inc[1] =
                noteFrequency(voice.note,
                              block.waveDetune + 0.07f + pitchLfo) /
                m_sr;
            voice.inc[2] =
                noteFrequency(voice.note,
                              block.waveDetune - 0.07f + pitchLfo) /
                m_sr;
            voice.inc[3] = freq * 0.5f / m_sr;
        } else if (engine == int(SynthEngine::Cluster)) {
            const float spread = 0.02f + 0.30f * block.clusterSpread;
            voice.inc[0] =
                noteFrequency(voice.note,
                              -spread + pitchLfo) /
                m_sr;
            voice.inc[1] =
                noteFrequency(voice.note, spread + pitchLfo) / m_sr;
            voice.inc[2] =
                noteFrequency(voice.note,
                              7.0f * block.clusterFifth + pitchLfo) /
                m_sr;
            voice.inc[3] =
                noteFrequency(voice.note, 12.0f + pitchLfo) / m_sr;
        } else if (engine == int(SynthEngine::Noise)) {
            // Noise has no pitch, but the slow pitch LFO still animates the
            // filter via the shared block values.
        } else if (engine == int(SynthEngine::Va)) {
            const float freq =
                noteFrequency(voice.note, block.vaDetune + pitchLfo);
            voice.inc[0] = freq / m_sr;
            voice.inc[1] =
                noteFrequency(voice.note,
                              block.vaDetune + 0.08f + pitchLfo) /
                m_sr;
            voice.inc[2] =
                noteFrequency(voice.note,
                              block.vaDetune - 0.08f + pitchLfo) /
                m_sr;
            voice.inc[3] = freq * 0.5f / m_sr;
        } else {
            const float freq =
                noteFrequency(voice.note, block.detune + pitchLfo);
            voice.inc[0] = freq / m_sr;
            voice.inc[1] = freq * block.fmRatio / m_sr;
            voice.inc[2] = freq * block.fmRatio * 2.0f / m_sr;
            voice.inc[3] = freq * block.fmRatio * 3.0f / m_sr;
        }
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

    advanceEnvelope(voice, block);
    return out * voice.env * voice.velocity;
}

void Engine::advanceEnvelope(Voice& voice, const Block& block) {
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
    const float cutoff = std::clamp(
        block.fxType == int(InsertFx::Drive) ? block.fxB : block.fxC,
        100.0f, m_sr * 0.45f);
    const float coeff =
        1.0f - std::exp(-float(kTwoPi) * cutoff / m_sr);

    if (block.fxType == int(InsertFx::Chorus)) {
        const float rate = std::max(0.02f, block.fxA);
        const float depth = std::clamp(block.fxB, 0.0f, 1.0f);
        m_fxPhase += rate / m_sr;
        m_fxPhase -= std::floor(m_fxPhase);
        const float modulation =
            0.5f + 0.5f * std::sin(float(kTwoPi) * m_fxPhase);
        const float delaySeconds = 0.012f + 0.012f * depth * modulation;
        const int delaySamples = std::clamp(
            int(delaySeconds * m_sr), 1, size - 1);
        int read = m_delayWrite - delaySamples;
        if (read < 0) read += size;
        const float delayed = m_delay[size_t(read)];
        m_delayLp += coeff * (delayed - m_delayLp);
        m_delay[size_t(m_delayWrite)] = dry;
        ++m_delayWrite;
        if (m_delayWrite >= size) m_delayWrite = 0;
        const float mix = std::clamp(block.fxD, 0.0f, 1.0f);
        return dry * (1.0f - mix) + m_delayLp * mix;
    }

    if (block.fxType == int(InsertFx::Bitcrush)) {
        const float bits = std::clamp(block.fxA, 4.0f, 16.0f);
        const float levels = std::pow(2.0f, bits);
        const int hold = std::clamp(int(std::lround(block.fxB)), 1, 64);
        if (++m_crushCounter >= hold) {
            m_crushCounter = 0;
            m_crushHold = std::round(dry * levels) / levels;
        }
        m_delayLp += coeff * (m_crushHold - m_delayLp);
        const float mix = std::clamp(block.fxD, 0.0f, 1.0f);
        return dry * (1.0f - mix) + m_delayLp * mix;
    }

    if (block.fxType == int(InsertFx::Drive)) {
        const float drive = std::clamp(block.fxA, 0.0f, 1.0f);
        const float bias = std::clamp(block.fxC, 0.0f, 1.0f) * 0.35f;
        const float gain = 1.0f + 9.0f * drive;
        const float norm = std::tanh(gain);
        const float shaped =
            std::tanh((dry + bias) * gain) / norm -
            std::tanh(bias * gain) / norm;
        m_delayLp += coeff * (shaped - m_delayLp);
        const float mix = std::clamp(block.fxD, 0.0f, 1.0f);
        return dry * (1.0f - mix) + m_delayLp * mix;
    }

    const float delaySamples = std::clamp(
        int(block.fxA * m_sr), 1, size - 1);
    int read = m_delayWrite - delaySamples;
    if (read < 0) read += size;
    const float delayed = m_delay[size_t(read)];
    m_delayLp += coeff * (delayed - m_delayLp);
    m_delay[size_t(m_delayWrite)] =
        std::clamp(dry + m_delayLp * block.fxB, -2.0f, 2.0f);
    ++m_delayWrite;
    if (m_delayWrite >= size) m_delayWrite = 0;
    return dry * (1.0f - block.fxD) + m_delayLp * block.fxD;
}

void Engine::render(float* interleaved, int frames, int channels) {
    if (!interleaved || frames <= 0 || (channels != 1 && channels != 2)) return;

    const int instrInt = m_instrument.load(std::memory_order_relaxed);
    if (instrInt != m_lastInstrument) {
        for (auto& voice : m_voices) voice = Voice{};
        for (auto& voice : m_drumVoices) voice = DrumVoice{};
        m_lastInstrument = instrInt;
    }
    drainEvents();
    const bool drum = instrInt == int(Instrument::Drum);
    const bool pulse = instrInt == int(Instrument::Pulse);
    const bool string = instrInt == int(Instrument::String);
    const Block block = drum ? readDrumBlock() : readBlock();
    const Sample* blockSamples[8] = {};
    if (drum) {
        for (int i = 0; i < 8; ++i) {
            blockSamples[i] =
                m_drumSamples[i].load(std::memory_order_acquire);
        }
    }
    if (!drum) {
        const float pitchLfo =
            block.lfoDest == 0
                ? lfoValue(block.lfoShape) * block.lfoDepth * 2.0f
                : 0.0f;
        updateVoiceIncrements(block, pitchLfo);
        updateEnvelopeSteps(block);
    }

    const float liveLevel = m_liveLevel.load(std::memory_order_relaxed);
    const float master = m_masterLevel.load(std::memory_order_relaxed);
    const int armed = m_armedTrack.load(std::memory_order_relaxed);
    const bool playing = m_playing.load(std::memory_order_relaxed);
    const bool recording = m_recording.load(std::memory_order_relaxed);
    const int64_t capacity = m_tape.capacity();

    const SeqType seqType = m_seq.type();
    const bool arpLike =
        seqType == SeqType::Arp || seqType == SeqType::Tombola;
    const int seqTypeIndex = int(seqType);
    if (seqTypeIndex != m_lastSeqType ||
        m_seq.enabled() != m_lastSeqEnabled) {
        releaseSeqNote(m_seq.takeActiveNote(), block);
        m_seq.stop();
        m_seqClockRunning = false;
        if (!arpLike || !m_seq.enabled()) m_seq.clearHeld();
        m_lastSeqType = seqTypeIndex;
        m_lastSeqEnabled = m_seq.enabled();
    }

    // Arp and tombola run free from the BPM clock; pattern and endless need
    // the tape transport. Released/stop transitions also release the note.
    const bool seqActive =
        m_seq.enabled() && (arpLike || playing);
    if (seqActive && !m_seqClockRunning) {
        m_seq.start();
        m_seqClockRunning = true;
    } else if (!seqActive && m_seqClockRunning) {
        releaseSeqNote(m_seq.takeActiveNote(), block);
        m_seq.stop();
        m_seqClockRunning = false;
    }

    bool anySolo = false;
    bool audible[kTracks] = {};
    float eqAmount[kTracks] = {};
    for (int t = 0; t < kTracks; ++t) {
        const bool solo = m_trackSolo[t].load(std::memory_order_relaxed);
        anySolo = anySolo || solo;
        eqAmount[t] = m_trackEq[t].load(std::memory_order_relaxed);
    }
    for (int t = 0; t < kTracks; ++t) {
        const bool solo = m_trackSolo[t].load(std::memory_order_relaxed);
        const bool mute = m_trackMute[t].load(std::memory_order_relaxed);
        audible[t] = solo || (!anySolo && !mute);
    }

    const float drive = m_masterDrive.load(std::memory_order_relaxed);
    const float driveGain = 1.0f + drive * 9.0f;
    const float driveNorm =
        drive > 0.001f ? 1.0f / std::tanh(driveGain) : 1.0f;
    const float compThreshold = std::pow(
        10.0f,
        (-24.0f + 24.0f * m_compThreshold.load(
                                 std::memory_order_relaxed)) /
            20.0f);
    const float compRatio = 1.0f + 7.0f * m_compRatio.load(
                                           std::memory_order_relaxed);
    const float compAttack =
        1.0f - std::exp(-1.0f / (0.005f * m_sr));
    const float compRelease =
        1.0f - std::exp(-1.0f / (0.120f * m_sr));
    const float tapeBits = m_tapeBits.load(std::memory_order_relaxed);
    const float bitLevels =
        tapeBits > 0.001f
            ? std::pow(2.0f, 16.0f - 12.0f * tapeBits)
            : 0.0f;
    const bool tapeBreak = m_tapeBreak.load(std::memory_order_relaxed);
    const uint32_t breakPeriod =
        std::max<uint32_t>(2, uint32_t(m_sr / 4.5f));
    const uint32_t breakOpen = breakPeriod * 3 / 5;
    float blockPeak[kTracks] = {};
    float blockMaster = 0.0f;
    float blockReduction = 0.0f;

    for (int frame = 0; frame < frames; ++frame) {
        if (seqActive) {
            const Sequencer::Event event = m_seq.tick(armed);
            if (event.release >= 0) releaseSeqNote(event.release, block);
            if (event.trigger >= 0) {
                triggerSeqNote(event.trigger, event.velocity, block);
            }
        }
        const float lfo = lfoValue(block.lfoShape) * block.lfoDepth;
        m_lfoPhase += block.lfoRate / m_sr;
        m_lfoPhase -= std::floor(m_lfoPhase);

        float live = 0.0f;
        if (drum) {
            for (auto& voice : m_drumVoices) {
                if (voice.active) {
                    live += renderDrumVoice(
                        voice, block, blockSamples[voice.pad]);
                }
            }
        } else if (pulse) {
            for (auto& voice : m_voices) {
                if (voice.active) live += renderPulseVoice(voice, block);
            }
        } else if (string) {
            for (auto& voice : m_voices) {
                if (voice.active) live += renderStringVoice(voice, block);
            }
        } else if (instrInt == int(Instrument::Wave)) {
            for (auto& voice : m_voices) {
                if (voice.active) live += renderWaveVoice(voice, block);
            }
        } else if (instrInt == int(Instrument::Cluster)) {
            for (auto& voice : m_voices) {
                if (voice.active) live += renderClusterVoice(voice, block);
            }
        } else if (instrInt == int(Instrument::Noise)) {
            for (auto& voice : m_voices) {
                if (voice.active) live += renderNoiseVoice(voice, block);
            }
        } else if (instrInt == int(Instrument::Va)) {
            for (auto& voice : m_voices) {
                if (voice.active) live += renderVaVoice(voice, block);
            }
        } else {
            float fmAmount = block.fmAmount;
            if (block.lfoDest == 1) fmAmount += lfo * 0.5f;
            fmAmount = std::clamp(fmAmount, 0.0f, 1.0f);
            for (auto& voice : m_voices) {
                if (voice.active) live += renderVoice(voice, block, fmAmount);
            }
        }
        live = processFx(live, block);
        if (block.lfoDest == 2) live *= 1.0f + lfo * 0.5f;

        float tapeL = 0.0f;
        float tapeR = 0.0f;
        if (playing && capacity > 0) {
            for (int track = 0; track < kTracks; ++track) {
                if (recording && track == armed) continue;
                if (!audible[track]) continue;
                float sample =
                    float(m_tape.read(track)) / 32768.0f *
                    m_trackLevel[track].load(std::memory_order_relaxed);
                const float tilt = (eqAmount[track] - 0.5f) * 2.0f;
                m_eqState[track] +=
                    m_eqCoeff * (sample - m_eqState[track]);
                const float low = m_eqState[track];
                const float high = sample - low;
                sample = low * (1.0f - 0.8f * tilt) +
                         high * (1.0f + 0.8f * tilt);
                if (bitLevels > 0.0f) {
                    sample = std::round(sample * bitLevels) / bitLevels;
                }
                if (tapeBreak &&
                    (m_breakPhase % breakPeriod) >= breakOpen) {
                    sample = 0.0f;
                }
                blockPeak[track] =
                    std::max(blockPeak[track], std::abs(sample));
                float l = 0.0f;
                float r = 0.0f;
                panGains(m_trackPan[track].load(std::memory_order_relaxed),
                         l, r);
                tapeL += sample * l;
                tapeR += sample * r;
            }
            if (recording) {
                const auto written = m_tape.write(armed, live);
                if (written.frame >= 0) {
                    m_journal.push(armed, written.frame, written.value);
                }
            }
            m_tape.advance();
            if (m_tape.finished() || m_tape.position() >= capacity) {
                m_playing.store(false, std::memory_order_relaxed);
                m_recording.store(false, std::memory_order_relaxed);
            }
        }
        if (tapeBreak) ++m_breakPhase;

        const float livePan =
            block.lfoDest == 3 ? std::clamp(lfo * 0.8f, -1.0f, 1.0f) : 0.0f;
        float liveL = 0.0f;
        float liveR = 0.0f;
        panGains(livePan, liveL, liveR);
        const float liveOut = live * liveLevel;
        float outL = tapeL + liveOut * liveL;
        float outR = tapeR + liveOut * liveR;

        if (drive > 0.001f) {
            outL = std::tanh(outL * driveGain) * driveNorm;
            outR = std::tanh(outR * driveGain) * driveNorm;
        }

        const float compPeak = std::max(std::abs(outL), std::abs(outR));
        if (compPeak > m_compEnv) {
            m_compEnv += compAttack * (compPeak - m_compEnv);
        } else {
            m_compEnv += compRelease * (compPeak - m_compEnv);
        }
        if (m_compEnv > compThreshold && m_compEnv > 1.0e-6f) {
            const float gain =
                (compThreshold + (m_compEnv - compThreshold) / compRatio) /
                m_compEnv;
            outL *= gain;
            outR *= gain;
            blockReduction =
                std::max(blockReduction, std::clamp(1.0f - gain, 0.0f, 1.0f));
        }

        outL = std::clamp(outL * master, -1.0f, 1.0f);
        outR = std::clamp(outR * master, -1.0f, 1.0f);
        blockMaster = std::max(blockMaster,
                               std::max(std::abs(outL), std::abs(outR)));
        if (channels == 2) {
            interleaved[frame * 2] = outL;
            interleaved[frame * 2 + 1] = outR;
        } else {
            interleaved[frame] = 0.5f * (outL + outR);
        }
    }

    int active = 0;
    for (const auto& voice : m_voices) active += voice.active ? 1 : 0;
    int drumMask = 0;
    for (const auto& voice : m_drumVoices) {
        if (voice.active) {
            ++active;
            drumMask |= 1 << voice.pad;
        }
    }
    for (int t = 0; t < kTracks; ++t) {
        const float previous =
            m_trackMeter[t].load(std::memory_order_relaxed);
        m_trackMeter[t].store(std::max(blockPeak[t], previous * 0.82f),
                              std::memory_order_relaxed);
    }
    const float previousMaster =
        m_masterMeter.load(std::memory_order_relaxed);
    m_masterMeter.store(
        std::max(blockMaster, previousMaster * 0.86f),
        std::memory_order_relaxed);
    m_gainReduction.store(blockReduction, std::memory_order_relaxed);
    m_activeVoices.store(active, std::memory_order_relaxed);
    m_drumActiveMask.store(drumMask, std::memory_order_relaxed);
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

bool Engine::saveProject(const std::string& directory, bool stopTransport) {
    if (stopTransport) {
        m_playing.store(false);
        m_recording.store(false);
    }
    std::error_code ec;
    std::filesystem::create_directories(directory, ec);
    if (ec) return false;

    nlohmann::json j;
    j["version"] = 1;
    j["params"] = nlohmann::json::array();
    for (int i = 0; i < kParamCount; ++i) j["params"].push_back(param(i));
    j["synthEngine"] = synthEngine();
    j["fxType"] = fxType();
    j["fxParams"] = nlohmann::json::array();
    for (int e = 0; e < 4; ++e) {
        auto values = nlohmann::json::array();
        for (int i = 0; i < kSlots; ++i) {
            values.push_back(m_fxParams[e][i].load(
                std::memory_order_relaxed));
        }
        j["fxParams"].push_back(values);
    }
    j["engineParams"] = nlohmann::json::array();
    for (int e = 0; e < kSynthEngineCount; ++e) {
        auto values = nlohmann::json::array();
        for (int i = 0; i < kSlots; ++i) {
            values.push_back(engineParam(e, i));
        }
        j["engineParams"].push_back(values);
    }
    j["drumParams"] = nlohmann::json::array();
    for (int i = 0; i < kParamCount; ++i) {
        j["drumParams"].push_back(drumParam(i));
    }
    j["drumSamples"] = nlohmann::json::array();
    for (int i = 0; i < 8; ++i) {
        const Sample* sample =
            m_drumSamples[i].load(std::memory_order_acquire);
        j["drumSamples"].push_back(sample ? m_drumSampleNames[i] : "");
        if (sample) {
            const auto wavPath = std::filesystem::path(directory) /
                                 ("pad" + std::to_string(i + 1) + ".wav");
            if (!saveWav(wavPath.string(), *sample)) return false;
        }
    }
    j["mixer"]["levels"] = nlohmann::json::array();
    j["mixer"]["pans"] = nlohmann::json::array();
    for (int i = 0; i < kTracks; ++i) {
        j["mixer"]["levels"].push_back(trackLevel(i));
        j["mixer"]["pans"].push_back(trackPan(i));
    }
    j["mixer"]["live"] = liveLevel();
    j["mixer"]["master"] = masterLevel();
    j["mixer"]["mutes"] = nlohmann::json::array();
    j["mixer"]["solo"] = nlohmann::json::array();
    j["mixer"]["eq"] = nlohmann::json::array();
    for (int i = 0; i < kTracks; ++i) {
        j["mixer"]["mutes"].push_back(trackMute(i));
        j["mixer"]["solo"].push_back(trackSolo(i));
        j["mixer"]["eq"].push_back(trackEq(i));
    }
    j["master"]["drive"] = masterDrive();
    j["master"]["threshold"] = compressorThreshold();
    j["master"]["ratio"] = compressorRatio();
    j["tape"]["position"] = m_tape.position();
    j["tape"]["armed"] = armedTrack();
    j["tape"]["speed"] = m_tape.speed();
    j["tape"]["reverse"] = m_tape.reverse();
    j["tape"]["loop"] = m_tape.loop();
    j["tape"]["loopIn"] = m_tape.loopIn();
    j["tape"]["loopOut"] = m_tape.loopOut();
    j["tape"]["bits"] = tapeBits();
    j["tape"]["break"] = tapeBreak();
    j["tape"]["used"] = nlohmann::json::array();
    for (int i = 0; i < kTracks; ++i) {
        j["tape"]["used"].push_back(m_tape.usedLength(i));
    }

    j["sequencer"]["type"] = int(m_seq.type());
    j["sequencer"]["enabled"] = m_seq.enabled();
    j["sequencer"]["bpm"] = m_seq.bpm();
    j["sequencer"]["selected"] = m_seq.selectedStep();
    j["sequencer"]["params"] = nlohmann::json::array();
    for (int i = 0; i < Sequencer::kParamCount; ++i) {
        j["sequencer"]["params"].push_back(m_seq.param(i));
    }
    j["sequencer"]["pattern"] = nlohmann::json::array();
    j["sequencer"]["patternVel"] = nlohmann::json::array();
    for (int t = 0; t < Sequencer::kTracks; ++t) {
        auto notes = nlohmann::json::array();
        auto velocities = nlohmann::json::array();
        for (int s = 0; s < Sequencer::kSteps; ++s) {
            notes.push_back(m_seq.stepNote(t, s));
            velocities.push_back(m_seq.stepVelocity(t, s));
        }
        j["sequencer"]["pattern"].push_back(notes);
        j["sequencer"]["patternVel"].push_back(velocities);
    }
    j["sequencer"]["endless"] = nlohmann::json::array();
    j["sequencer"]["endlessVel"] = nlohmann::json::array();
    for (int s = 0; s < Sequencer::kEndlessSteps; ++s) {
        j["sequencer"]["endless"].push_back(m_seq.endlessNote(s));
        j["sequencer"]["endlessVel"].push_back(m_seq.endlessVelocity(s));
    }

    const auto path = std::filesystem::path(directory) / "project.json";
    std::ofstream out(path);
    if (!out) return false;
    out << j.dump(2);
    if (!out) return false;
    if (m_tape.capacity() > 0 && !m_tape.savePcm(directory)) return false;
    if (m_tape.capacity() > 0) {
        const auto journalPath =
            (std::filesystem::path(directory) / "record.journal").string();
        if (m_journalPath != journalPath) {
            m_journal.close();
            m_journalPath = journalPath;
            m_journal.open(journalPath);
        }
        m_journal.reset();
        m_journalRecovered.store(false, std::memory_order_relaxed);
    }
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
    if (j.contains("synthEngine") && j["synthEngine"].is_number()) {
        setSynthEngine(j["synthEngine"].get<int>());
    }
    if (j.contains("fxType") && j["fxType"].is_number()) {
        setFxType(j["fxType"].get<int>());
    }
    if (j.contains("fxParams") && j["fxParams"].is_array()) {
        const auto& effects = j["fxParams"];
        for (int e = 0; e < 4 && e < int(effects.size()); ++e) {
            if (!effects[e].is_array()) continue;
            for (int i = 0; i < kSlots &&
                            i < int(effects[e].size()); ++i) {
                if (effects[e][i].is_number()) {
                    m_fxParams[e][i].store(
                        clamp01(effects[e][i].get<float>()),
                        std::memory_order_relaxed);
                }
            }
        }
    }
    if (j.contains("engineParams") && j["engineParams"].is_array()) {
        const auto& engines = j["engineParams"];
        for (int e = 0; e < kSynthEngineCount &&
                        e < int(engines.size()); ++e) {
            if (!engines[e].is_array()) continue;
            for (int i = 0; i < kSlots &&
                            i < int(engines[e].size()); ++i) {
                if (engines[e][i].is_number()) {
                    setEngineParam(e, i, engines[e][i].get<float>());
                }
            }
        }
    }
    if (j.contains("drumParams") && j["drumParams"].is_array()) {
        const auto& drum = j["drumParams"];
        for (int i = 0; i < kParamCount && i < int(drum.size()); ++i) {
            if (drum[i].is_number()) {
                setDrumParam(i, drum[i].get<float>());
            }
        }
    }
    if (j.contains("drumSamples") && j["drumSamples"].is_array()) {
        const auto& samples = j["drumSamples"];
        for (int i = 0; i < 8; ++i) {
            const bool listed = i < int(samples.size()) &&
                                samples[i].is_string() &&
                                !samples[i].get<std::string>().empty();
            const auto wavPath = std::filesystem::path(directory) /
                                 ("pad" + std::to_string(i + 1) + ".wav");
            if (listed && std::filesystem::exists(wavPath)) {
                loadDrumSample(i, wavPath.string());
                m_drumSampleNames[i] = samples[i].get<std::string>();
            } else {
                clearDrumSample(i);
            }
        }
    } else {
        for (int i = 0; i < 8; ++i) clearDrumSample(i);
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
        if (mixer.contains("solo") && mixer["solo"].is_array()) {
            for (int i = 0; i < kTracks &&
                            i < int(mixer["solo"].size()); ++i) {
                setTrackSolo(i, mixer["solo"][i].get<bool>());
            }
        }
        if (mixer.contains("eq") && mixer["eq"].is_array()) {
            for (int i = 0; i < kTracks &&
                            i < int(mixer["eq"].size()); ++i) {
                setTrackEq(i, mixer["eq"][i].get<float>());
            }
        }
    }
    if (j.contains("master")) {
        const auto& master = j["master"];
        if (master.contains("drive")) {
            setMasterDrive(master["drive"].get<float>());
        }
        if (master.contains("threshold")) {
            setCompressorThreshold(master["threshold"].get<float>());
        }
        if (master.contains("ratio")) {
            setCompressorRatio(master["ratio"].get<float>());
        }
    }
    if (m_tape.capacity() > 0) {
        m_tape.loadPcm(directory);
        const auto journalPath =
            (std::filesystem::path(directory) / "record.journal").string();
        if (m_journalPath != journalPath) {
            m_journal.close();
            m_journalPath = journalPath;
        }
        m_journalRecovered.store(Journal::replay(journalPath, m_tape),
                                 std::memory_order_relaxed);
        m_journal.open(journalPath);
    }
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
        if (tape.contains("bits")) {
            setTapeBits(tape["bits"].get<float>());
        }
        if (tape.contains("break")) {
            setTapeBreak(tape["break"].get<bool>());
        }
    }
    if (j.contains("sequencer") && j["sequencer"].is_object()) {
        const auto& seq = j["sequencer"];
        if (seq.contains("enabled")) {
            m_seq.setEnabled(seq["enabled"].get<bool>());
        }
        if (seq.contains("type")) {
            const int type = seq["type"].get<int>();
            if (type >= 0 && type <= 3) m_seq.setType(SeqType(type));
        }
        if (seq.contains("bpm")) m_seq.setBpm(seq["bpm"].get<float>());
        if (seq.contains("params") && seq["params"].is_array()) {
            for (int i = 0; i < Sequencer::kParamCount &&
                            i < int(seq["params"].size()); ++i) {
                if (seq["params"][i].is_number()) {
                    m_seq.setParam(i, seq["params"][i].get<float>());
                }
            }
        }
        if (seq.contains("pattern") && seq["pattern"].is_array()) {
            for (int t = 0; t < Sequencer::kTracks &&
                            t < int(seq["pattern"].size()); ++t) {
                const auto& notes = seq["pattern"][t];
                if (!notes.is_array()) continue;
                for (int s = 0; s < Sequencer::kSteps &&
                                s < int(notes.size()); ++s) {
                    if (notes[s].is_number()) {
                        m_seq.setStepNote(t, s, notes[s].get<int>());
                    }
                }
            }
        }
        if (seq.contains("patternVel") && seq["patternVel"].is_array()) {
            for (int t = 0; t < Sequencer::kTracks &&
                            t < int(seq["patternVel"].size()); ++t) {
                const auto& velocities = seq["patternVel"][t];
                if (!velocities.is_array()) continue;
                for (int s = 0; s < Sequencer::kSteps &&
                                s < int(velocities.size()); ++s) {
                    if (velocities[s].is_number()) {
                        m_seq.setStepVelocity(t, s,
                                              velocities[s].get<float>());
                    }
                }
            }
        }
        if (seq.contains("endless") && seq["endless"].is_array()) {
            const auto& notes = seq["endless"];
            for (int s = 0; s < Sequencer::kEndlessSteps &&
                            s < int(notes.size()); ++s) {
                if (notes[s].is_number()) {
                    m_seq.setEndlessNote(s, notes[s].get<int>());
                }
            }
        }
        if (seq.contains("endlessVel") && seq["endlessVel"].is_array()) {
            const auto& velocities = seq["endlessVel"];
            for (int s = 0; s < Sequencer::kEndlessSteps &&
                            s < int(velocities.size()); ++s) {
                if (velocities[s].is_number()) {
                    m_seq.setEndlessVelocity(
                        s, velocities[s].get<float>());
                }
            }
        }
        if (seq.contains("selected")) {
            m_seq.selectStep(seq["selected"].get<int>());
        }
    }
    return true;
}

}  // namespace nop
