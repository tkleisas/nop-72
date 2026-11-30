#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr const char* kPitch = "pitch";
constexpr const char* kLevel = "level";
constexpr const char* kAttack = "attack";
constexpr const char* kRelease = "release";
}  // namespace

Nop72AudioProcessor::Nop72AudioProcessor()
    : AudioProcessor(BusesProperties().withOutput(
          "Output", juce::AudioChannelSet::stereo(), true)),
      m_apvts(*this, nullptr, "PARAMETERS", createLayout()) {
    m_engine.prepare(48000.0);
}

juce::AudioProcessorValueTreeState::ParameterLayout
Nop72AudioProcessor::createLayout() {
    using FloatParam = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kPitch, 1}, "Pitch",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kLevel, 1}, "Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.7f));
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kAttack, 1}, "Attack",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f), 0.004f));
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kRelease, 1}, "Release",
        juce::NormalisableRange<float>(0.005f, 4.0f, 0.001f), 0.15f));
    return layout;
}

void Nop72AudioProcessor::prepareToPlay(double sampleRate, int) {
    m_engine.prepare(sampleRate);
}

void Nop72AudioProcessor::releaseResources() { m_engine.allNotesOff(); }

bool Nop72AudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const {
    return layouts.getMainOutputChannelSet() ==
           juce::AudioChannelSet::stereo();
}

void Nop72AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    m_engine.setParam(0, m_apvts.getRawParameterValue(kPitch)->load());
    m_engine.setParam(1, m_apvts.getRawParameterValue(kLevel)->load());
    m_engine.setParam(2, m_apvts.getRawParameterValue(kAttack)->load());
    m_engine.setParam(3, m_apvts.getRawParameterValue(kRelease)->load());

    m_keyboardState.processNextMidiBuffer(midi, 0, buffer.getNumSamples(),
                                          true);
    for (const auto metadata : midi) {
        const auto message = metadata.getMessage();
        if (message.isNoteOn()) {
            m_engine.noteOn(message.getNoteNumber(), message.getFloatVelocity());
        } else if (message.isNoteOff()) {
            m_engine.noteOff(message.getNoteNumber());
        } else if (message.isAllNotesOff()) {
            m_engine.allNotesOff();
        }
    }

    if (buffer.getNumChannels() < 2) return;
    m_engine.render(buffer.getWritePointer(0), buffer.getWritePointer(1),
                    buffer.getNumSamples());
}

juce::AudioProcessorEditor* Nop72AudioProcessor::createEditor() {
    return new Nop72AudioProcessorEditor(*this);
}

void Nop72AudioProcessor::getStateInformation(juce::MemoryBlock& data) {
    auto state = m_apvts.copyState();
    state.setProperty("nop72Version", 1, nullptr);
    juce::MemoryOutputStream out(data, false);
    state.writeToStream(out);
}

void Nop72AudioProcessor::setStateInformation(const void* data, int size) {
    auto state = juce::ValueTree::readFromData(data, size);
    if (state.isValid()) m_apvts.replaceState(state);
}

void Nop72AudioProcessor::renderScreen(nop::ui::Canvas& canvas,
                                       uint64_t nowMs) {
    m_screen.draw(canvas, m_engine, nowMs);
}

// JUCE plugin entry point. The core owns the music; this only constructs the
// processor for the VST3 and standalone wrappers.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new Nop72AudioProcessor();
}
