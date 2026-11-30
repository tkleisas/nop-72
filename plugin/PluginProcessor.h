#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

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

    void renderScreen(nop::ui::Canvas& canvas, uint64_t nowMs);

private:
    nop::Engine m_engine;
    nop::ui::Screen m_screen;
    juce::MidiKeyboardState m_keyboardState;
    juce::AudioProcessorValueTreeState m_apvts;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Nop72AudioProcessor)
};
