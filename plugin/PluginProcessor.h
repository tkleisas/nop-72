#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include <atomic>

#include "nop/engine.hpp"
#include "nop/ui/canvas.hpp"
#include "nop/ui/screen.hpp"

class Nop72AudioProcessor : public juce::AudioProcessor {
public:
    Nop72AudioProcessor();
    ~Nop72AudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer,
                      juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "NOP-72"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.25; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Init"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& data) override;
    void setStateInformation(const void* data, int size) override;

    juce::AudioProcessorValueTreeState& apvts() { return m_apvts; }
    nop::Engine& engine() { return m_engine; }
    nop::ui::Screen& screen() { return m_screen; }
    juce::MidiKeyboardState& keyboardState() { return m_keyboardState; }

    // Test hook: redirect the PCM sidecar away from the user data directory.
    void setTapeRootForTest(const juce::File& root) { m_tapeRoot = root; }
    bool exportProjectArchive(const juce::File& destination);
    juce::File tapeDirectory() const {
        return m_tapeId.isEmpty() ? juce::File()
                                  : m_tapeRoot.getChildFile(m_tapeId);
    }

    void renderScreen(nop::ui::Canvas& canvas, uint64_t nowMs);

private:
    void pushParameters();
    void syncTransport(int numSamples);
    void ensureTapeId();
    void loadTapeSidecar();
    bool saveTapeSidecar();

    nop::Engine m_engine;
    nop::ui::Screen m_screen;
    juce::MidiKeyboardState m_keyboardState;
    juce::AudioProcessorValueTreeState m_apvts;
    juce::String m_tapeId;
    juce::File m_tapeRoot;
    bool m_pendingTapeLoad = false;
    double m_lastHostFrame = -1.0;
    bool m_hostWasPlaying = false;
    int m_uiKey = 0;
    int m_uiPanic = 0;
    int m_uiHeartbeat = 0;
    int64_t m_uiHoldSamples = 0;
    int64_t m_uiHeartbeatSamples = 0;
    bool m_uiHoldTimedOut = false;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Nop72AudioProcessor)
};
