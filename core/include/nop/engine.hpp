#pragma once

// NOP-72 core engine.
//
// Slice 0 is a six-voice sine instrument with a hard linear envelope. It
// exists to prove the realtime seam and the Android/JUCE frontends; the FM
// engine, tape machine and mixer arrive in later slices with the same
// interface: atomics in, atomics out, no allocation in render().

#include <atomic>
#include <cstdint>

namespace nop {

class Engine {
public:
    static constexpr int kMaxVoices = 6;
    static constexpr int kParamCount = 4;

    enum Param : int {
        ParamPitch = 0,    // semitones, -24..+24
        ParamLevel = 1,    // 0..1
        ParamAttack = 2,   // seconds, 0.001..2
        ParamRelease = 3,  // seconds, 0.005..4
    };

    Engine();
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    void prepare(double sampleRate);
    void reset();

    void noteOn(int midiNote, float velocity = 1.0f);
    void noteOff(int midiNote);
    void allNotesOff();

    void setParam(int index, float value);
    float param(int index) const;

    void setMasterGain(float gain);
    float masterGain() const;

    // Interleaved output. channels must be 1 or 2.
    void render(float* interleaved, int frames, int channels);
    // Stereo convenience; both channels receive the same mono signal.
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
        int note = -1;  // -1 = all notes off
        float velocity = 0.0f;
        bool on = false;
    };

    static constexpr int kQueueSize = 128;

    struct Voice {
        bool active = false;
        bool releasing = false;
        int note = -1;
        float velocity = 0.0f;
        double phase = 0.0;  // cycles, [0,1)
        double inc = 0.0;    // cycles per sample
        float env = 0.0f;
        float envStepUp = 0.0f;
        float envStepDown = 0.0f;
        uint64_t age = 0;
    };

    void pushEvent(const NoteEvent& event);
    void drainEvents();
    void startVoice(int note, float velocity);
    void releaseVoice(int note);
    double noteFrequency(int note, float pitchSemitones) const;
    static float clampParam(int index, float value);

    std::atomic<double> m_sampleRate{48000.0};
    std::atomic<float> m_params[kParamCount];
    std::atomic<float> m_masterGain{0.25f};
    std::atomic<int> m_activeVoices{0};
    std::atomic<int> m_lastNote{69};

    Voice m_voices[kMaxVoices];
    uint64_t m_age = 0;
    float m_sr = 48000.0f;

    NoteEvent m_queue[kQueueSize];
    std::atomic<uint32_t> m_queueWrite{0};
    std::atomic<uint32_t> m_queueRead{0};
};

}  // namespace nop
