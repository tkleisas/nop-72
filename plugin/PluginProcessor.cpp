#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr const char* kFmAmount = "fmAmount";
constexpr const char* kFmRatio = "fmRatio";
constexpr const char* kFmTopology = "fmTopology";
constexpr const char* kFmDetune = "fmDetune";
constexpr const char* kTapePlay = "tapePlay";
constexpr const char* kTapeRecord = "tapeRecord";
constexpr const char* kTapeLoop = "tapeLoop";
constexpr const char* kTapeReverse = "tapeReverse";
constexpr const char* kTapeTrack = "tapeTrack";
constexpr const char* kTapeSpeed = "tapeSpeed";
constexpr const char* kUiKeyboard = "uiKeyboard";
constexpr const char* kUiPanic = "uiPanic";
}  // namespace

Nop72AudioProcessor::Nop72AudioProcessor()
    : AudioProcessor(BusesProperties().withOutput(
          "Output", juce::AudioChannelSet::stereo(), true)),
      m_apvts(*this, nullptr, "PARAMETERS", createLayout()) {
    m_tapeRoot =
        juce::File::getSpecialLocation(
            juce::File::userApplicationDataDirectory)
            .getChildFile("NOP-72")
            .getChildFile("Tape");
    ensureTapeId();
    m_engine.prepare(48000.0, 360.0);
    m_engine.sequencer().setEnabled(false);
}

juce::AudioProcessorValueTreeState::ParameterLayout
Nop72AudioProcessor::createLayout() {
    using FloatParam = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kFmAmount, 1}, "FM Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f));
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kFmRatio, 1}, "FM Ratio",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kFmTopology, 1}, "FM Topology",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kFmDetune, 1}, "FM Detune",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{kTapePlay, 1}, "Tape Play", false));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{kTapeRecord, 1}, "Tape Record", false));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{kTapeLoop, 1}, "Tape Loop", false));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{kTapeReverse, 1}, "Tape Reverse", false));
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{kTapeTrack, 1}, "Tape Track",
        juce::StringArray{"TRK 1", "TRK 2", "TRK 3", "TRK 4"}, 0));
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kTapeSpeed, 1}, "Tape Speed",
        juce::NormalisableRange<float>(0.25f, 2.0f, 0.01f), 1.0f));
    // Internal bridge for the plugin editor's on-screen keyboard. Some hosts
    // (including YAWN) run VST3 editors in a separate process and only forward
    // parameter edits, not MidiKeyboardState. 0 = no note, 1..128 = note+1.
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kUiKeyboard, 1}, "UI Keyboard",
        juce::NormalisableRange<float>(0.0f, 511.0f, 1.0f), 0.0f,
        juce::AudioParameterFloatAttributes()
            .withAutomatable(false)
            .withMeta(true)));
    layout.add(std::make_unique<FloatParam>(
        juce::ParameterID{kUiPanic, 1}, "All Notes Off",
        juce::NormalisableRange<float>(0.0f, 1.0f, 1.0f), 0.0f,
        juce::AudioParameterFloatAttributes()
            .withAutomatable(false)
            .withMeta(true)));
    return layout;
}

void Nop72AudioProcessor::ensureTapeId() {
    if (m_tapeId.isEmpty()) m_tapeId = juce::Uuid().toString();
}

void Nop72AudioProcessor::pushParameters() {
    auto raw = [this](const char* id) {
        return m_apvts.getRawParameterValue(id)->load();
    };
    m_engine.setParam(0, raw(kFmAmount));
    m_engine.setParam(1, raw(kFmRatio));
    m_engine.setParam(2, raw(kFmTopology));
    m_engine.setParam(3, raw(kFmDetune));

    const int uiRaw = int(std::lround(raw(kUiKeyboard)));
    const int uiKey = uiRaw & 0xFF;
    const int uiHeartbeat = (uiRaw >> 8) & 1;
    if (uiHeartbeat != m_uiHeartbeat) {
        m_uiHeartbeat = uiHeartbeat;
        m_uiHeartbeatSamples = 0;
    }
    if (uiKey != m_uiKey) {
        if (m_uiKey > 0) m_engine.noteOff(m_uiKey - 1);
        m_uiKey = uiKey;
        m_uiHoldSamples = 0;
        m_uiHeartbeatSamples = 0;
        m_uiHoldTimedOut = false;
        if (m_uiKey > 0) m_engine.noteOn(m_uiKey - 1, 0.85f);
    }

    const int uiPanic = raw(kUiPanic) > 0.5f ? 1 : 0;
    if (uiPanic != m_uiPanic) {
        m_uiPanic = uiPanic;
        m_engine.allNotesOff();
        // Latch the current UI value so a lost note-off cannot retrigger it.
        m_uiKey = int(std::lround(raw(kUiKeyboard))) & 0xFF;
        m_uiHoldSamples = 0;
        m_uiHeartbeatSamples = 0;
        m_uiHoldTimedOut = true;
    }

    m_engine.setTapeSpeed(raw(kTapeSpeed));
    m_engine.setTapeReverse(raw(kTapeReverse) > 0.5f);
    m_engine.setTapeLoop(raw(kTapeLoop) > 0.5f);
    const int track =
        std::clamp(int(std::lround(raw(kTapeTrack))), 0, 3);
    m_engine.setArmedTrack(track);
    m_engine.setRecording(raw(kTapeRecord) > 0.5f);

    if (m_engine.tapeLoop() &&
        m_engine.tapeLoopOut() <= m_engine.tapeLoopIn()) {
        int64_t used = 0;
        for (int i = 0; i < nop::Engine::kTracks; ++i) {
            used = std::max(used, m_engine.tapeUsedLength(i));
        }
        if (used > 0) {
            m_engine.setTapeLoopIn(0);
            m_engine.setTapeLoopOut(used);
        }
    }
}

void Nop72AudioProcessor::syncTransport(int numSamples) {
    auto raw = [this](const char* id) {
        return m_apvts.getRawParameterValue(id)->load();
    };
    bool hostPlaying = false;
    double hostFrame = -1.0;
    if (auto* head = getPlayHead()) {
        if (auto position = head->getPosition()) {
            hostPlaying = position->getIsPlaying();
            if (auto seconds = position->getTimeInSeconds()) {
                hostFrame = *seconds * m_engine.sampleRate();
            }
        }
    }

    const bool manualPlay = raw(kTapePlay) > 0.5f;
    const bool playing = hostPlaying || manualPlay;
    const float speed = m_engine.tapeSpeed();
    const int64_t capacity = m_engine.tapeCapacity();

    if (hostPlaying && hostFrame >= 0.0 && capacity > 0) {
        const bool started = !m_hostWasPlaying;
        bool seek = started;
        if (!started && m_lastHostFrame >= 0.0 && speed == 1.0f) {
            const double delta = hostFrame - m_lastHostFrame;
            if (std::abs(delta - double(numSamples)) >
                m_engine.sampleRate() * 0.35) {
                seek = true;
            }
        }
        // Follow the host at 1x. Varispeed and loop playback are allowed to
        // drift from the host clock once started.
        if (seek && speed == 1.0f) {
            const auto frame = int64_t(std::llround(hostFrame));
            m_engine.setTapePosition(
                std::clamp<int64_t>(frame, 0, capacity - 1));
        }
        m_lastHostFrame = hostFrame;
    } else {
        m_lastHostFrame = -1.0;
    }
    m_hostWasPlaying = hostPlaying;
    m_engine.setPlaying(playing);
}

void Nop72AudioProcessor::prepareToPlay(double sampleRate, int) {
    m_engine.prepare(sampleRate, 360.0);
    m_uiKey = 0;
    m_uiHoldSamples = 0;
    m_uiHeartbeatSamples = 0;
    m_uiHeartbeat = 0;
    m_uiHoldTimedOut = false;
    m_uiPanic = int(std::lround(
        m_apvts.getRawParameterValue(kUiPanic)->load()));
    if (auto* key = m_apvts.getParameter(kUiKeyboard)) key->setValue(0.0f);
    m_engine.sequencer().setEnabled(false);
    m_engine.setInstrument(nop::Instrument::Fm);
    m_engine.setPlaying(false);
    m_engine.setRecording(false);
    if (m_pendingTapeLoad) {
        m_pendingTapeLoad = false;
        loadTapeSidecar();
        pushParameters();
    }
}

void Nop72AudioProcessor::releaseResources() {
    m_engine.setPlaying(false);
    m_engine.setRecording(false);
    m_engine.allNotesOff();
    m_uiKey = 0;
    m_uiHoldSamples = 0;
}

bool Nop72AudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const {
    return layouts.getMainOutputChannelSet() ==
           juce::AudioChannelSet::stereo();
}

void Nop72AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    pushParameters();
    syncTransport(buffer.getNumSamples());

    // Host MIDI arrives in `midi`. The editor's on-screen keyboard reaches
    // the audio instance through the uiKeyboard parameter bridge above, so it
    // also works when the host runs the editor out of process.
    for (const auto metadata : midi) {
        const auto message = metadata.getMessage();
        if (message.isNoteOn()) {
            m_engine.noteOn(message.getNoteNumber(),
                            message.getFloatVelocity());
        } else if (message.isNoteOff()) {
            m_engine.noteOff(message.getNoteNumber());
        } else if (message.isAllNotesOff()) {
            m_engine.allNotesOff();
        }
    }

    if (buffer.getNumChannels() < 2) return;

    // Safety valve: a UI keyboard note should never remain held because a
    // host dropped its mouse-up. Thirty seconds is far longer than a normal
    // click; the editor also has an explicit ALL NOTES OFF button.
    if (m_uiKey > 0) {
        m_uiHoldSamples += buffer.getNumSamples();
        m_uiHeartbeatSamples += buffer.getNumSamples();
        const double rate = std::max(1.0, m_engine.sampleRate());
        // The editor sends a 10 Hz heartbeat. If it disappears (editor
        // closed, host dropped the pipe, process died), release promptly.
        if (m_uiHeartbeatSamples > int64_t(rate * 1.2)) {
            m_engine.noteOff(m_uiKey - 1);
            m_uiHoldTimedOut = true;
        }
        // Absolute cap for a UI note, independent of heartbeat delivery.
        if (!m_uiHoldTimedOut &&
            m_uiHoldSamples > int64_t(rate * 30.0)) {
            m_engine.noteOff(m_uiKey - 1);
            m_uiHoldTimedOut = true;
        }
    }

    m_engine.render(buffer.getWritePointer(0), buffer.getWritePointer(1),
                    buffer.getNumSamples());
}

juce::AudioProcessorEditor* Nop72AudioProcessor::createEditor() {
    return new Nop72AudioProcessorEditor(*this);
}

bool Nop72AudioProcessor::saveTapeSidecar() {
    if (m_tapeId.isEmpty() || m_engine.tapeCapacity() <= 0) return false;
    const auto directory = tapeDirectory();
    if (!directory.createDirectory()) return false;
    return m_engine.saveProject(
        directory.getFullPathName().toStdString(), false);
}

bool Nop72AudioProcessor::exportProjectArchive(const juce::File& destination) {
    ensureTapeId();
    pushParameters();
    {
        const juce::ScopedLock lock(getCallbackLock());
        if (!saveTapeSidecar()) return false;
    }
    const auto directory = tapeDirectory();
    if (!directory.isDirectory()) return false;

    juce::ZipFile::Builder builder;
    const auto files = directory.findChildFiles(
        juce::File::findFiles, false, "*");
    for (const auto& file : files) {
        if (file.getFileName().endsWithIgnoreCase(".zip")) continue;
        builder.addFile(file, 6, file.getFileName());
    }
    if (destination.existsAsFile()) destination.deleteFile();
    auto output = destination.createOutputStream();
    if (!output) return false;
    return builder.writeToStream(*output, nullptr);
}

void Nop72AudioProcessor::loadTapeSidecar() {
    const auto directory = tapeDirectory();
    if (!directory.isDirectory()) return;
    if (!m_engine.loadProject(directory.getFullPathName().toStdString())) {
        return;
    }
    // The plugin is the FM + tape instrument; sequencer and drum data may
    // travel in the project file but stay dormant here.
    m_engine.sequencer().setEnabled(false);
    m_engine.setInstrument(nop::Instrument::Fm);
    m_engine.setPlaying(false);
    m_engine.setRecording(false);
}

void Nop72AudioProcessor::getStateInformation(juce::MemoryBlock& data) {
    ensureTapeId();
    pushParameters();
    {
        const juce::ScopedLock lock(getCallbackLock());
        saveTapeSidecar();
    }

    auto state = m_apvts.copyState();
    state.setProperty("nop72Version", 2, nullptr);
    state.setProperty("tapeId", m_tapeId, nullptr);
    juce::MemoryOutputStream out(data, false);
    state.writeToStream(out);
}

void Nop72AudioProcessor::setStateInformation(const void* data, int size) {
    auto state = juce::ValueTree::readFromData(data, size);
    if (!state.isValid()) return;
    m_apvts.replaceState(state);
    const auto id = state.getProperty("tapeId").toString();
    if (id.isNotEmpty()) {
        m_tapeId = id;
    } else {
        ensureTapeId();
    }
    m_uiKey = 0;
    m_uiHoldSamples = 0;
    m_uiHeartbeatSamples = 0;
    m_uiHeartbeat = 0;
    m_uiHoldTimedOut = false;
    m_uiPanic = int(std::lround(
        m_apvts.getRawParameterValue(kUiPanic)->load()));
    if (auto* key = m_apvts.getParameter(kUiKeyboard)) key->setValue(0.0f);

    const juce::ScopedLock lock(getCallbackLock());
    if (m_engine.tapeCapacity() > 0) {
        loadTapeSidecar();
        pushParameters();
    } else {
        m_pendingTapeLoad = true;
    }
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
