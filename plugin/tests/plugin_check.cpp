// Headless VST3 processor check: audio, MIDI, screen and state.

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <cmath>
#include <cstdio>

namespace {

bool check(bool condition, const char* message) {
    if (!condition) std::fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}

void setParam(Nop72AudioProcessor& processor, const char* id, float value) {
    if (auto* parameter = processor.apvts().getParameter(id)) {
        parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
    }
}

class FakePlayHead : public juce::AudioPlayHead {
public:
    juce::Optional<PositionInfo> getPosition() const override { return m_position; }
    PositionInfo m_position;
};

float rms(const juce::AudioBuffer<float>& buffer) {
    double sum = 0.0;
    int n = 0;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const double s = buffer.getReadPointer(ch)[i];
            sum += s * s;
            ++n;
        }
    }
    return n ? float(std::sqrt(sum / n)) : 0.0f;
}

}  // namespace

int main() {
    juce::ScopedJuceInitialiser_GUI juceInit;

    Nop72AudioProcessor processor;
    const auto tapeRoot =
        juce::File::getSpecialLocation(juce::File::tempDirectory)
            .getChildFile("nop72-vst3-sidecar-check");
    tapeRoot.deleteRecursively();
    processor.setTapeRootForTest(tapeRoot);
    processor.setPlayConfigDetails(0, 2, 48000, 512);
    processor.prepareToPlay(48000.0, 512);

    juce::AudioBuffer<float> buffer(2, 512);
    juce::MidiBuffer midi;
    buffer.clear();
    processor.processBlock(buffer, midi);
    bool ok = check(rms(buffer) < 1e-6f, "silence before note-on");

    midi.addEvent(juce::MidiMessage::noteOn(1, 69, 1.0f), 0);
    processor.processBlock(buffer, midi);
    ok &= check(rms(buffer) > 0.01f, "note-on produces audio");

    midi.clear();
    midi.addEvent(juce::MidiMessage::noteOff(1, 69), 0);
    processor.processBlock(buffer, midi);
    for (int i = 0; i < 40; ++i) {
        midi.clear();
        processor.processBlock(buffer, midi);
    }
    ok &= check(rms(buffer) < 1e-4f, "note-off releases");

    setParam(processor, "uiKeyboard", 70.0f);
    midi.clear();
    processor.processBlock(buffer, midi);
    ok &= check(rms(buffer) > 0.005f,
                "editor keyboard bridge produces audio");
    setParam(processor, "uiKeyboard", 0.0f);
    for (int i = 0; i < 40; ++i) {
        midi.clear();
        processor.processBlock(buffer, midi);
    }
    ok &= check(rms(buffer) < 1e-4f, "editor keyboard bridge releases");

    setParam(processor, "uiKeyboard", 74.0f);
    midi.clear();
    processor.processBlock(buffer, midi);
    ok &= check(rms(buffer) > 0.005f, "panic test note starts");
    setParam(processor, "uiPanic", 1.0f);
    midi.clear();
    processor.processBlock(buffer, midi);
    for (int i = 0; i < 60; ++i) {
        midi.clear();
        processor.processBlock(buffer, midi);
    }
    ok &= check(rms(buffer) < 1e-4f, "all-notes-off panic releases");

    // A UI note must expire when the editor heartbeat disappears.
    setParam(processor, "uiKeyboard", 66.0f);
    midi.clear();
    processor.processBlock(buffer, midi);
    ok &= check(rms(buffer) > 0.005f, "heartbeat test note starts");
    for (int i = 0; i < 500; ++i) {
        midi.clear();
        processor.processBlock(buffer, midi);
    }
    ok &= check(rms(buffer) < 1e-4f, "heartbeat loss releases UI note");
    setParam(processor, "uiKeyboard", 0.0f);
    setParam(processor, "uiPanic", 0.0f);
    midi.clear();
    processor.processBlock(buffer, midi);

    // Exercise the actual editor listener, including note-off.
    {
        auto editor = std::unique_ptr<juce::AudioProcessorEditor>(
            processor.createEditor());
        processor.keyboardState().allNotesOff(1);
        processor.keyboardState().noteOn(1, 72, 0.8f);
        midi.clear();
        processor.processBlock(buffer, midi);
        ok &= check(rms(buffer) > 0.005f,
                    "editor keyboard note-on produces audio");
        processor.keyboardState().noteOff(1, 72, 0.0f);
        for (int i = 0; i < 60; ++i) {
            midi.clear();
            processor.processBlock(buffer, midi);
        }
        ok &= check(rms(buffer) < 1e-4f,
                    "editor keyboard note-off releases audio");
    }

    juce::MemoryBlock state;
    processor.getStateInformation(state);
    ok &= check(state.getSize() > 16, "state is written");

    Nop72AudioProcessor restored;
    restored.setPlayConfigDetails(0, 2, 48000, 512);
    restored.prepareToPlay(48000.0, 512);
    restored.setStateInformation(state.getData(), int(state.getSize()));
    ok &= check(std::abs(restored.apvts()
                             .getRawParameterValue("fmAmount")
                             ->load() -
                         0.35f) < 0.01f,
                "state restores FM amount");

    nop::ui::Canvas canvas(640, 320);
    processor.renderScreen(canvas, 2000);
    ok &= check(canvas.hash() != 0, "screen renders");

    if (ok) std::printf("NOP-72 plugin check OK\n");
    return ok ? 0 : 1;
}
