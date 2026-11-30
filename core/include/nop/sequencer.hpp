#pragma once

// Four sequencer personalities sharing one clock: a 16-step pattern per track,
// a live-recorded 4-bar endless loop, a held-note arpeggiator and the random
// tombola. UI data is atomic; the clock and active note belong to the audio
// thread.

#include <array>
#include <atomic>
#include <cstdint>

namespace nop {

enum class SeqType : int {
    Pattern = 0,
    Endless = 1,
    Arp = 2,
    Tombola = 3,
};

class Sequencer {
public:
    static constexpr int kTracks = 4;
    static constexpr int kSteps = 16;
    static constexpr int kEndlessSteps = 64;
    static constexpr int kParamCount = 16;
    static constexpr int kMaxHeld = 16;

    struct Event {
        int trigger = -1;
        int release = -1;
        float velocity = 0.7f;
    };

    Sequencer();

    void prepare(double sampleRate);
    void start();
    void stop();
    Event tick(int track);
    int takeActiveNote();

    void setType(SeqType type) {
        m_type.store(int(type), std::memory_order_relaxed);
    }
    SeqType type() const {
        return SeqType(m_type.load(std::memory_order_relaxed));
    }
    void setEnabled(bool enabled) {
        m_enabled.store(enabled, std::memory_order_relaxed);
    }
    bool enabled() const {
        return m_enabled.load(std::memory_order_relaxed);
    }

    // Flat page*4 + slot, normalized. Slots 3 and 7 are the shared tempo.
    void setParam(int index, float normalized);
    float param(int index) const;
    void setBpm(float bpm);
    float bpm() const {
        return m_bpm.load(std::memory_order_relaxed);
    }
    int bars() const;
    int rateIndex() const;
    int mode() const;
    int octaves() const;

    void setStepNote(int track, int step, int note);
    int stepNote(int track, int step) const;
    void setStepVelocity(int track, int step, float velocity);
    float stepVelocity(int track, int step) const;
    void clearPattern(int track);

    void setEndlessNote(int step, int note);
    int endlessNote(int step) const;
    void selectEndlessStep(int step);
    int endlessSelectedStep() const {
        return m_endlessSelected.load(std::memory_order_relaxed);
    }
    void setEndlessVelocity(int step, float velocity);
    float endlessVelocity(int step) const;
    void clearEndless();
    void recordEndless(int note, float velocity);

    void setRecording(bool recording);
    bool recording() const {
        return m_recording.load(std::memory_order_relaxed);
    }

    void selectStep(int step);
    int selectedStep() const {
        return m_selectedStep.load(std::memory_order_relaxed);
    }
    int currentStep() const {
        return m_currentStep.load(std::memory_order_relaxed);
    }

    void addHeld(int note);
    void removeHeld(int note);
    void clearHeld();
    int heldCount() const {
        return m_heldCount.load(std::memory_order_relaxed);
    }
    int heldNote(int index) const;

private:
    static float clamp01(float value);
    static int trackStepCount(int bars);
    void scheduleNext(int step, double stepSamples);
    int pickArpNote(int total);

    std::atomic<int> m_type{int(SeqType::Pattern)};
    std::atomic<bool> m_enabled{false};
    std::atomic<float> m_bpm{120.0f};
    std::atomic<float> m_params[kParamCount];
    std::atomic<int> m_patternNotes[kTracks][kSteps];
    std::atomic<float> m_patternVelocity[kTracks][kSteps];
    std::atomic<int> m_endlessNotes[kEndlessSteps];
    std::atomic<float> m_endlessVelocity[kEndlessSteps];
    std::atomic<int> m_selectedStep{0};
    std::atomic<int> m_endlessSelected{0};
    std::atomic<int> m_currentStep{0};
    std::atomic<bool> m_recording{false};
    std::atomic<int> m_held[kMaxHeld];
    std::atomic<int> m_heldCount{0};

    double m_sampleRate = 48000.0;
    double m_countdown = 0.0;
    double m_gateCountdown = 0.0;
    int m_step = -1;
    int m_activeNote = -1;
    int m_arpIndex = -1;
    int m_arpDirection = 1;
    uint32_t m_random = 0x2545f491u;
    bool m_running = false;
};

}  // namespace nop
