#pragma once

// NOP-72 core engine.
//
// Six-voice four-operator FM through a hard ADSR, a four-track tape, a mixer
// and a master limiter. Parameter pages are flat: page*4 + slot, normalized
// 0..1. The audio thread allocates nothing and never touches file I/O.

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "nop/journal.hpp"
#include "nop/sample.hpp"
#include "nop/sequencer.hpp"
#include "nop/tape.hpp"

namespace nop {

enum class Page : int {
    Fm = 0,
    Env = 1,
    Fx = 2,
    Lfo = 3,
};

enum class Instrument : int {
    Fm = 0,
    Pulse = 1,
    String = 2,
    Wave = 3,
    Cluster = 4,
    Noise = 5,
    Va = 6,
    Drum = 7,
};

enum class SynthEngine : int {
    Fm = 0,
    Pulse = 1,
    String = 2,
    Wave = 3,
    Cluster = 4,
    Noise = 5,
    Va = 6,
};

enum class InsertFx : int {
    Delay = 0,
    Chorus = 1,
    Drive = 2,
    Bitcrush = 3,
};

class Engine {
public:
    static constexpr int kMaxVoices = 6;
    static constexpr int kTracks = Tape::kTracks;
    static constexpr int kPageCount = 4;
    static constexpr int kSlots = 4;
    static constexpr int kParamCount = kPageCount * kSlots;
    static constexpr int kSynthEngineCount = 7;

    Engine();
    ~Engine();

    void prepare(double sampleRate, double tapeSeconds = 360.0);
    void prepareStream(double sampleRate);
    void reset();

    void noteOn(int midiNote, float velocity = 1.0f);
    void noteOff(int midiNote);
    void allNotesOff();

    // Flat page*4 + slot, normalized. actual() returns the mapped value.
    void setParam(int index, float normalized);
    float param(int index) const;
    float actual(int index) const;

    void setInstrument(Instrument instrument);
    Instrument instrument() const {
        return Instrument(m_instrument.load(std::memory_order_relaxed));
    }
    void setSynthEngine(int engine);
    int synthEngine() const {
        return m_synthEngine.load(std::memory_order_relaxed);
    }
    void setFxType(int type);
    int fxType() const {
        return m_fxType.load(std::memory_order_relaxed);
    }
    float engineParam(int engine, int index) const;
    void setEngineParam(int engine, int index, float normalized);
    void setDrumParam(int index, float normalized);
    float drumParam(int index) const;
    float drumActual(int index) const;
    int drumActiveMask() const {
        return m_drumActiveMask.load(std::memory_order_relaxed);
    }

    // Replaces a pad with a user WAV. Safe to call while audio runs: the new
    // sample is published atomically and old hits finish on their buffer.
    bool loadDrumSample(int pad, const std::string& path,
                        std::string* error = nullptr);
    void clearDrumSample(int pad);
    bool drumSampleLoaded(int pad) const;
    std::string drumSampleName(int pad) const;
    int drumSampleCount() const;

    Sequencer& sequencer() { return m_seq; }
    const Sequencer& sequencer() const { return m_seq; }

    void setTrackLevel(int track, float normalized);
    float trackLevel(int track) const;
    void setTrackPan(int track, float pan);
    float trackPan(int track) const;
    void setLiveLevel(float normalized);
    float liveLevel() const;
    void setMasterLevel(float normalized);
    float masterLevel() const;

    void setPlaying(bool playing);
    bool playing() const {
        return m_playing.load(std::memory_order_relaxed);
    }
    void setRecording(bool recording);
    bool recording() const {
        return m_recording.load(std::memory_order_relaxed);
    }
    void setArmedTrack(int track);
    int armedTrack() const {
        return m_armedTrack.load(std::memory_order_relaxed);
    }
    void setTapePosition(int64_t frame);
    int64_t tapePosition() const { return m_tape.position(); }
    int64_t tapeUsedLength(int track) const { return m_tape.usedLength(track); }
    int64_t tapeCapacity() const { return m_tape.capacity(); }
    void rewind();
    void undoTape();
    bool canUndoTape() const { return m_tape.canUndo(); }

    void setTapeSpeed(float speed) { m_tape.setSpeed(speed); }
    float tapeSpeed() const { return m_tape.speed(); }
    void setTapeReverse(bool reverse) { m_tape.setReverse(reverse); }
    bool tapeReverse() const { return m_tape.reverse(); }
    void setTapeLoop(bool loop) { m_tape.setLoop(loop); }
    bool tapeLoop() const { return m_tape.loop(); }
    void setTapeBits(float normalized);
    float tapeBits() const;
    void setTapeBreak(bool enabled);
    bool tapeBreak() const;
    void setTapeLoopIn(int64_t frame) { m_tape.setLoopIn(frame); }
    int64_t tapeLoopIn() const { return m_tape.loopIn(); }
    void setTapeLoopOut(int64_t frame) { m_tape.setLoopOut(frame); }
    int64_t tapeLoopOut() const { return m_tape.loopOut(); }
    void tapeStop() { m_tape.startStop(); }
    void liftTape();
    void dropTape();
    void splitTape();
    bool tapeHasClipboard() const { return m_tape.hasClipboard(); }
    int64_t tapeClipboardLength() const { return m_tape.clipboardLength(); }
    int tapeSplitCount() const { return int(m_tape.splits().size()); }
    int64_t tapeSplit(int index) const;
    int16_t tapeSample(int track, int64_t frame) const {
        return m_tape.sampleAt(track, frame);
    }
    void setTrackMute(int track, bool mute);
    bool trackMute(int track) const;
    void setTrackSolo(int track, bool solo);
    bool trackSolo(int track) const;
    bool trackAudible(int track) const;

    // Per-track tilt EQ, 0.5 is flat.
    void setTrackEq(int track, float normalized);
    float trackEq(int track) const;

    void setMasterDrive(float normalized);
    float masterDrive() const;
    void setCompressorThreshold(float normalized);
    float compressorThreshold() const;
    void setCompressorRatio(float normalized);
    float compressorRatio() const;
    float gainReduction() const;

    float trackMeter(int track) const;
    float masterMeter() const;

    bool journalRecovered() const {
        return m_journalRecovered.load(std::memory_order_relaxed);
    }
    bool saveProject(const std::string& directory,
                     bool stopTransport = true);
    bool loadProject(const std::string& directory);

    void render(float* interleaved, int frames, int channels);
    void render(float* left, float* right, int frames);

    double sampleRate() const {
        return m_sampleRate.load(std::memory_order_relaxed);
    }
    int activeVoices() const {
        return m_activeVoices.load(std::memory_order_relaxed);
    }
    int lastNote() const {
        return m_lastNote.load(std::memory_order_relaxed);
    }

private:
    struct NoteEvent {
        int note = -1;
        float velocity = 0.0f;
        bool on = false;
    };

    static constexpr int kQueueSize = 128;

    struct Voice {
        bool active = false;
        bool gate = false;
        int note = -1;
        float velocity = 0.0f;
        double phase[4] = {};
        double inc[4] = {};
        float env = 0.0f;
        int stage = 0;  // 0 off, 1 attack, 2 decay, 3 sustain, 4 release
        float attackStep = 0.0f;
        float decayStep = 0.0f;
        float releaseStep = 0.0f;
        float lp = 0.0f;
        std::array<float, 4096> stringLine{};
        int stringWrite = 0;
        float stringDelay = 100.0f;
        float stringFilter = 0.0f;
        float vaSvf1[2] = {};
        float vaSvf2[2] = {};
        uint32_t noise = 0x12345678u;
        float crackleEnv = 0.0f;
        uint64_t age = 0;
    };

    struct Block {
        float fmAmount = 0.3f;
        float fmRatio = 1.0f;
        float topology = 0.0f;
        float detune = 0.0f;
        float attack = 0.004f;
        float decay = 0.2f;
        float sustain = 0.7f;
        float release = 0.15f;
        float fxA = 0.25f;
        float fxB = 0.3f;
        float fxC = 4000.0f;
        float fxD = 0.2f;
        int fxType = 0;
        float lfoRate = 1.0f;
        float lfoDepth = 0.0f;
        int lfoShape = 0;
        int lfoDest = 0;
        float drumTune = 1.0f;
        float drumDecay = 0.25f;
        float drumTone = 4000.0f;
        float drumNoise = 0.3f;
        float pulseWidth = 0.5f;
        float pulseDetune = 0.0f;
        float pulseSub = 0.0f;
        float pulseTone = 1500.0f;
        float stringDamp = 0.35f;
        float stringBright = 0.5f;
        float stringDetune = 0.0f;
        float stringDecay = 0.5f;
        float waveShape = 0.35f;
        float waveDetune = 0.0f;
        float waveSub = 0.0f;
        float waveTone = 1500.0f;
        float clusterSpread = 0.5f;
        float clusterFifth = 0.0f;
        float clusterTone = 3000.0f;
        float clusterOct = 0.0f;
        float noiseColor = 0.5f;
        float noiseCrackle = 0.2f;
        float noiseTone = 1500.0f;
        float noiseLevel = 0.7f;
        float vaShape = 0.5f;
        float vaDetune = 0.0f;
        float vaCutoff = 2400.0f;
        float vaReso = 0.2f;
    };

    struct DrumVoice {
        bool active = false;
        int pad = 0;
        float velocity = 0.0f;
        double phase = 0.0;
        double phase2 = 0.0;
        float freq = 100.0f;
        float pitchEnv = 0.0f;
        float pitchDecay = 0.0f;
        float env = 0.0f;
        int stage = 0;
        float attackStep = 0.0f;
        float decayStep = 0.0f;
        float releaseStep = 0.0f;
        float lp = 0.0f;
        float hp = 0.0f;
        uint32_t noise = 0x12345678u;
        double samplePos = 0.0;
        uint64_t age = 0;
    };

    void pushEvent(const NoteEvent& event);
    void drainEvents();
    void startVoice(int note, float velocity, const Block& block);
    void startDrum(int note, float velocity, const Block& block);
    float renderDrumVoice(DrumVoice& voice, const Block& block,
                          const Sample* sample);
    void triggerSeqNote(int note, float velocity, const Block& block);
    void releaseSeqNote(int note, const Block& block);
    void releaseVoice(int note, float release);
    void updateVoiceIncrements(const Block& block, float pitchLfo);
    void updateEnvelopeSteps(const Block& block);
    float renderVoice(Voice& voice, const Block& block, float fmAmount);
    float renderPulseVoice(Voice& voice, const Block& block);
    float renderStringVoice(Voice& voice, const Block& block);
    float renderWaveVoice(Voice& voice, const Block& block);
    float renderClusterVoice(Voice& voice, const Block& block);
    float renderNoiseVoice(Voice& voice, const Block& block);
    float renderVaVoice(Voice& voice, const Block& block);
    void advanceEnvelope(Voice& voice, const Block& block);
    static float pulseSample(double phase, double increment, float width);
    static float sawSample(double phase, double increment);
    void seedString(Voice& voice, const Block& block);
    float processFx(float dry, const Block& block);
    float lfoValue(int shape);
    Block readBlock() const;
    Block readDrumBlock() const;
    static float clamp01(float value);
    static float mapActual(int index, float normalized);
    static float mapDrumActual(int index, float normalized);
    static float mapPulseActual(int index, float normalized);
    static float mapStringActual(int index, float normalized);
    static float mapWaveActual(int index, float normalized);
    static float mapClusterActual(int index, float normalized);
    static float mapNoiseActual(int index, float normalized);
    static float mapVaActual(int index, float normalized);
    static float mapFxActual(int index, float normalized, int type);
    float noteFrequency(int note, float detuneSemitones) const;

    std::atomic<double> m_sampleRate{48000.0};
    std::atomic<float> m_params[kParamCount];
    std::atomic<float> m_engineParams[kSynthEngineCount][kSlots];
    std::atomic<float> m_drumParams[kParamCount];
    std::array<std::atomic<const Sample*>, 8> m_drumSamples;
    std::array<std::string, 8> m_drumSampleNames;
    // Published samples are never freed while the engine lives, so the audio
    // thread can hold a raw pointer without refcounts or locks.
    std::vector<std::unique_ptr<Sample>> m_sampleStorage;
    std::atomic<int> m_instrument{int(Instrument::Fm)};
    std::atomic<int> m_synthEngine{int(SynthEngine::Fm)};
    std::atomic<int> m_fxType{int(InsertFx::Delay)};
    std::atomic<float> m_fxParams[4][kSlots];
    std::atomic<int> m_drumActiveMask{0};
    std::atomic<float> m_trackLevel[kTracks];
    std::atomic<float> m_trackPan[kTracks];
    std::atomic<bool> m_trackMute[kTracks];
    std::atomic<bool> m_trackSolo[kTracks];
    std::atomic<float> m_trackEq[kTracks];
    std::atomic<float> m_trackMeter[kTracks];
    std::atomic<float> m_masterMeter{0.0f};
    std::atomic<float> m_tapeBits{0.0f};
    std::atomic<bool> m_tapeBreak{false};
    std::atomic<float> m_masterDrive{0.0f};
    std::atomic<float> m_compThreshold{1.0f};
    std::atomic<float> m_compRatio{0.14f};
    std::atomic<float> m_gainReduction{0.0f};
    std::atomic<float> m_liveLevel{0.8f};
    std::atomic<float> m_masterLevel{0.8f};
    std::atomic<bool> m_playing{false};
    std::atomic<bool> m_recording{false};
    std::atomic<int> m_armedTrack{0};
    std::atomic<int> m_activeVoices{0};
    std::atomic<int> m_lastNote{69};

    Voice m_voices[kMaxVoices];
    DrumVoice m_drumVoices[8];
    int m_lastInstrument = -1;
    uint64_t m_age = 0;
    float m_sr = 48000.0f;
    double m_tapeSeconds = 0.0;

    NoteEvent m_queue[kQueueSize];
    std::atomic<uint32_t> m_queueWrite{0};
    std::atomic<uint32_t> m_queueRead{0};

    Tape m_tape;
    Sequencer m_seq;
    Journal m_journal;
    std::string m_journalPath;
    std::atomic<bool> m_journalRecovered{false};
    bool m_seqClockRunning = false;
    int m_lastSeqType = -1;
    bool m_lastSeqEnabled = false;
    std::vector<float> m_delay;
    int m_delayWrite = 0;
    float m_delayLp = 0.0f;
    float m_lfoPhase = 0.0f;
    float m_eqCoeff = 0.1f;
    float m_eqState[kTracks] = {};
    float m_compEnv = 0.0f;
    uint32_t m_breakPhase = 0;
    float m_fxPhase = 0.0f;
    float m_crushHold = 0.0f;
    int m_crushCounter = 0;
};

}  // namespace nop
