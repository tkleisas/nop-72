#include "PluginEditor.h"

#include <algorithm>
#include <cstring>

namespace {
const juce::Colour kBackground{0xff06090c};
const juce::Colour kBody{0xff171b21};
const juce::Colour kLine{0xff2c323b};
const juce::Colour kInk{0xffe9f2f3};
const juce::Colour kDim{0xff7e8b96};
const juce::Colour kBlue{0xff6fd3ff};
const juce::Colour kMint{0xff7cffb2};
const juce::Colour kBone{0xffede9dc};
const juce::Colour kAmber{0xffffb15c};
const juce::Colour kRed{0xffff5a5a};

void styleKnob(juce::Slider& slider, juce::Colour colour) {
    slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 110, 22);
    slider.setColour(juce::Slider::rotarySliderFillColourId, colour);
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, kLine);
    slider.setColour(juce::Slider::thumbColourId, colour);
    slider.setColour(juce::Slider::textBoxTextColourId, kInk);
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f, true);
}

void styleLabel(juce::Label& label, const juce::String& text,
                juce::Colour colour) {
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, colour);
    label.setFont(juce::Font(11.0f, juce::Font::plain));
}

void styleToggle(juce::ToggleButton& button, juce::Colour colour) {
    button.setColour(juce::ToggleButton::textColourId, kDim);
    button.setColour(juce::ToggleButton::tickColourId, colour);
    button.setColour(juce::ToggleButton::tickDisabledColourId, kLine);
}

void styleCombo(juce::ComboBox& combo) {
    combo.setColour(juce::ComboBox::backgroundColourId,
                    juce::Colour(0xff0f1318));
    combo.setColour(juce::ComboBox::outlineColourId, kLine);
    combo.setColour(juce::ComboBox::textColourId, kInk);
    combo.setColour(juce::ComboBox::arrowColourId, kMint);
}
}  // namespace

Nop72AudioProcessorEditor::Nop72AudioProcessorEditor(
    Nop72AudioProcessor& owner)
    : AudioProcessorEditor(&owner),
      m_processor(owner),
      m_keyboard(owner.keyboardState(),
                 juce::MidiKeyboardComponent::horizontalKeyboard) {
    setOpaque(true);
    setSize(1200, 680);

    styleKnob(m_pitch, kBlue);
    styleKnob(m_level, kMint);
    styleKnob(m_attack, kBone);
    styleKnob(m_release, kAmber);
    styleLabel(m_pitchLabel, "FM AMT", kBlue);
    styleLabel(m_levelLabel, "RATIO", kMint);
    styleLabel(m_attackLabel, "TOPO", kBone);
    styleLabel(m_releaseLabel, "DETUNE", kAmber);

    addAndMakeVisible(m_pitch);
    addAndMakeVisible(m_level);
    addAndMakeVisible(m_attack);
    addAndMakeVisible(m_release);
    addAndMakeVisible(m_pitchLabel);
    addAndMakeVisible(m_levelLabel);
    addAndMakeVisible(m_attackLabel);
    addAndMakeVisible(m_releaseLabel);

    m_pitch.setRange(0.0, 1.0, 0.001);
    m_level.setRange(0.0, 1.0, 0.001);
    m_attack.setRange(0.0, 1.0, 0.001);
    m_release.setRange(0.0, 1.0, 0.001);

    auto& state = owner.apvts();
    m_pitchAttachment =
        std::make_unique<Attachment>(state, "fmAmount", m_pitch);
    m_levelAttachment =
        std::make_unique<Attachment>(state, "fmRatio", m_level);
    m_attackAttachment =
        std::make_unique<Attachment>(state, "fmTopology", m_attack);
    m_releaseAttachment =
        std::make_unique<Attachment>(state, "fmDetune", m_release);

    m_keyboard.setAvailableRange(36, 84);
    m_keyboard.setLowestVisibleKey(48);
    m_keyboard.setKeyWidth(22.0f);
    m_keyboard.setColour(juce::MidiKeyboardComponent::whiteNoteColourId,
                         juce::Colour(0xffd9dcd8));
    m_keyboard.setColour(juce::MidiKeyboardComponent::blackNoteColourId,
                         juce::Colour(0xff0b0d10));
    m_keyboard.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId,
                         kLine);
    m_keyboard.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId,
                         kMint.withAlpha(0.25f));
    m_keyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId,
                         kMint.withAlpha(0.55f));
    addAndMakeVisible(m_keyboard);

    styleToggle(m_tapePlay, kMint);
    styleToggle(m_tapeRecord, kRed);
    styleToggle(m_tapeLoop, kAmber);
    styleToggle(m_tapeReverse, kBlue);
    addAndMakeVisible(m_tapePlay);
    addAndMakeVisible(m_tapeRecord);
    addAndMakeVisible(m_tapeLoop);
    addAndMakeVisible(m_tapeReverse);

    styleKnob(m_tapeSpeed, kAmber);
    m_tapeSpeed.setRange(0.25, 2.0, 0.01);
    m_tapeSpeed.setTextValueSuffix(" X");
    addAndMakeVisible(m_tapeSpeed);

    styleLabel(m_tapeSpeedLabel, "SPEED", kDim);
    styleLabel(m_tapeTrackLabel, "TRACK", kDim);
    styleLabel(m_tapePositionLabel, "0:00", kInk);
    m_tapePositionLabel.setJustificationType(
        juce::Justification::centredRight);
    addAndMakeVisible(m_tapeSpeedLabel);
    addAndMakeVisible(m_tapeTrackLabel);
    addAndMakeVisible(m_tapePositionLabel);

    styleCombo(m_tapeTrack);
    m_tapeTrack.addItemList({"TRK 1", "TRK 2", "TRK 3", "TRK 4"}, 1);
    addAndMakeVisible(m_tapeTrack);

    m_exportButton.setColour(juce::TextButton::buttonColourId,
                             juce::Colour(0xff1b232b));
    m_exportButton.setColour(juce::TextButton::textColourOffId, kInk);
    m_exportButton.onClick = [this] {
        m_exportChooser = std::make_unique<juce::FileChooser>(
            "Export NOP-72 project",
            juce::File::getSpecialLocation(
                juce::File::userDocumentsDirectory)
                .getChildFile("NOP72-project.zip"),
            "*.zip");
        m_exportChooser->launchAsync(
            juce::FileBrowserComponent::saveMode |
                juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& chooser) {
                auto file = chooser.getResult();
                if (file == juce::File()) return;
                if (!file.hasFileExtension("zip")) {
                    file = file.withFileExtension("zip");
                }
                const bool ok =
                    m_processor.exportProjectArchive(file);
                m_exportButton.setButtonText(ok ? "EXPORTED" : "FAILED");
                m_exportFlashFrames = 60;
            });
    };
    addAndMakeVisible(m_exportButton);

    m_allNotesOffButton.setColour(
        juce::TextButton::buttonColourId, juce::Colour(0xff1b232b));
    m_allNotesOffButton.setColour(
        juce::TextButton::textColourOffId, kRed);
    m_allNotesOffButton.onClick = [this] { allNotesOff(); };
    addAndMakeVisible(m_allNotesOffButton);

    owner.keyboardState().addListener(this);
    juce::Desktop::getInstance().addGlobalMouseListener(&m_globalMouse);

    auto& tapeState = owner.apvts();
    m_tapePlayAttachment = std::make_unique<ButtonAttachment>(
        tapeState, "tapePlay", m_tapePlay);
    m_tapeRecordAttachment = std::make_unique<ButtonAttachment>(
        tapeState, "tapeRecord", m_tapeRecord);
    m_tapeLoopAttachment = std::make_unique<ButtonAttachment>(
        tapeState, "tapeLoop", m_tapeLoop);
    m_tapeReverseAttachment = std::make_unique<ButtonAttachment>(
        tapeState, "tapeReverse", m_tapeReverse);
    m_tapeSpeedAttachment = std::make_unique<Attachment>(
        tapeState, "tapeSpeed", m_tapeSpeed);
    m_tapeTrackAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::
                             ComboBoxAttachment>(
            tapeState, "tapeTrack", m_tapeTrack);

    startTimerHz(30);
}

Nop72AudioProcessorEditor::~Nop72AudioProcessorEditor() {
    stopTimer();
    juce::Desktop::getInstance().removeGlobalMouseListener(&m_globalMouse);
    m_processor.keyboardState().removeListener(this);
    setUiKey(0);
}

void Nop72AudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(kBackground);
    g.setColour(kBody);
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(18.0f), 24.0f);
    g.setColour(kLine);
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(18.0f), 24.0f,
                           1.5f);

    g.setColour(kInk);
    g.setFont(juce::Font(24.0f, juce::Font::bold));
    g.drawText("NOP-72", 44, 22, 260, 34, juce::Justification::centredLeft);
    g.setColour(kAmber);
    g.setFont(juce::Font(10.0f, juce::Font::plain));
    g.drawText("DIGITAL TAPE INSTRUMENT", 46, 56, 320, 20,
               juce::Justification::centredLeft);

    g.setColour(kDim);
    g.setFont(juce::Font(10.0f, juce::Font::plain));
    g.drawText("6 VOICE / 4 TRACK / 48K", 850, 26, 310, 20,
               juce::Justification::centredRight);

    auto screen = m_screenArea.toFloat();
    g.setColour(juce::Colour(0xff0a0d11));
    g.fillRoundedRectangle(screen.expanded(10.0f), 10.0f);
    g.setColour(kLine);
    g.drawRoundedRectangle(screen.expanded(10.0f), 10.0f, 1.2f);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(m_screenImage, screen);

    const juce::Rectangle<float> tapePanel(918.0f, 92.0f, 250.0f, 262.0f);
    g.setColour(kBody.brighter(0.015f));
    g.fillRoundedRectangle(tapePanel, 10.0f);
    g.setColour(kLine);
    g.drawRoundedRectangle(tapePanel, 10.0f, 1.2f);
    g.setColour(kInk);
    g.setFont(juce::Font(15.0f, juce::Font::bold));
    g.drawText("TAPE", 932, 100, 120, 20, juce::Justification::centredLeft);
    g.setColour(kDim);
    g.setFont(juce::Font(9.0f, juce::Font::plain));
    g.drawText("HOST SYNC / PCM SIDECAR", 932, 118, 220, 16,
               juce::Justification::centredLeft);

    g.setColour(kDim);
    g.setFont(juce::Font(9.0f, juce::Font::plain));
    g.drawText("T1 ENGINE / FM", 302, 346, 300, 18,
               juce::Justification::centredLeft);
    g.drawText("PLAY THE KEYBOARD", 680, 346, 200, 18,
               juce::Justification::centredRight);
}

void Nop72AudioProcessorEditor::resized() {
    const int knobW = 150;
    const int knobH = 150;
    const int top = 396;
    const int gap = 90;
    const int startX = (getWidth() - (4 * knobW + 3 * gap)) / 2;
    auto place = [&](juce::Slider& slider, juce::Label& label, int index,
                     juce::Colour colour) {
        const int x = startX + index * (knobW + gap);
        label.setBounds(x, top - 24, knobW, 20);
        slider.setBounds(x, top, knobW, knobH);
        label.setColour(juce::Label::textColourId, colour);
    };
    place(m_pitch, m_pitchLabel, 0, kBlue);
    place(m_level, m_levelLabel, 1, kMint);
    place(m_attack, m_attackLabel, 2, kBone);
    place(m_release, m_releaseLabel, 3, kAmber);

    m_keyboard.setBounds(m_keyboardArea);
    m_screenArea = {300, 34, 600, 300};

    m_tapePlay.setBounds(932, 140, 104, 30);
    m_tapeRecord.setBounds(1044, 140, 104, 30);
    m_tapeLoop.setBounds(932, 176, 104, 30);
    m_tapeReverse.setBounds(1044, 176, 104, 30);
    m_tapeSpeedLabel.setBounds(932, 212, 100, 16);
    m_tapeSpeed.setBounds(932, 228, 140, 92);
    m_tapeTrackLabel.setBounds(932, 332, 70, 18);
    m_tapeTrack.setBounds(1014, 330, 134, 24);
    m_tapePositionLabel.setBounds(1070, 100, 78, 20);
    m_exportButton.setBounds(1040, 356, 132, 24);
    m_allNotesOffButton.setBounds(1040, 390, 132, 26);
}

void Nop72AudioProcessorEditor::setUiKey(int key) {
    m_uiKeyCode = key & 0xFF;
    m_uiHeldTicks = 0;
    sendUiKey();
}

void Nop72AudioProcessorEditor::sendUiKey() {
    if (auto* parameter =
            m_processor.apvts().getParameter("uiKeyboard")) {
        // Low 8 bits: 0 = idle, 1..128 = MIDI note + 1. Bit 8 is a
        // heartbeat so the audio side gets a fresh absolute state even when
        // a note-off event is dropped.
        m_uiHeartbeat ^= 1;
        const int encoded = m_uiKeyCode | (m_uiHeartbeat << 8);
        parameter->setValueNotifyingHost(
            parameter->convertTo0to1(float(encoded)));
    }
}

void Nop72AudioProcessorEditor::allNotesOff() {
    m_uiHeld.clear();
    m_processor.keyboardState().allNotesOff(1);
    setUiKey(0);
    if (auto* panic = m_processor.apvts().getParameter("uiPanic")) {
        const float next = panic->getValue() > 0.5f ? 0.0f : 1.0f;
        panic->setValueNotifyingHost(next);
    }
}

void Nop72AudioProcessorEditor::releaseUiNotes() {
    // Safety net for hosts whose embedded editor window drops the keyboard's
    // own mouse-up. Never leave a UI note hanging.
    if (!m_uiHeld.empty()) {
        m_uiHeld.clear();
        setUiKey(0);
    }
}

void Nop72AudioProcessorEditor::focusLost(FocusChangeType) {
    releaseUiNotes();
}

void Nop72AudioProcessorEditor::handleNoteOn(
    juce::MidiKeyboardState*, int, int midiNoteNumber, float) {
    m_uiHeld.erase(
        std::remove(m_uiHeld.begin(), m_uiHeld.end(), midiNoteNumber),
        m_uiHeld.end());
    m_uiHeld.push_back(midiNoteNumber);
    setUiKey(midiNoteNumber + 1);
}

void Nop72AudioProcessorEditor::handleNoteOff(
    juce::MidiKeyboardState*, int, int midiNoteNumber, float) {
    m_uiHeld.erase(
        std::remove(m_uiHeld.begin(), m_uiHeld.end(), midiNoteNumber),
        m_uiHeld.end());
    setUiKey(m_uiHeld.empty() ? 0 : m_uiHeld.back() + 1);
}

void Nop72AudioProcessorEditor::timerCallback() {
    if (++m_uiHeartbeatTicks >= 3) {  // 30 Hz timer -> 10 Hz heartbeat
        m_uiHeartbeatTicks = 0;
        sendUiKey();
    }
    if (!m_uiHeld.empty()) {
        ++m_uiHeldTicks;
        const bool mouseDown =
            juce::Desktop::getInstance().getMainMouseSource()
                .isDragging();
        // A click should never leave a note hanging for more than 10 s,
        // even if the host swallows both mouse-up and focus loss.
        if (!mouseDown || m_uiHeldTicks > 300) {
            m_uiHeld.clear();
            setUiKey(0);
        }
    }

    const int64_t frames = m_processor.engine().tapePosition();
    const double rate = std::max(1.0, m_processor.engine().sampleRate());
    const int total = int(double(frames) / rate);
    m_tapePositionLabel.setText(
        juce::String(total / 60) + ":" +
            juce::String(total % 60).paddedLeft('0', 2),
        juce::dontSendNotification);
    if (m_exportFlashFrames > 0) {
        --m_exportFlashFrames;
        if (m_exportFlashFrames == 0) {
            m_exportButton.setButtonText("EXPORT ZIP");
        }
    }
    refreshScreen();
}

void Nop72AudioProcessorEditor::refreshScreen() {
    const auto now = uint64_t(juce::Time::getMillisecondCounter());
    m_processor.renderScreen(m_canvas, now);

    juce::Image::BitmapData data(m_screenImage,
                                 juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < 320; ++y) {
        std::memcpy(data.getLinePointer(y), m_canvas.pixels() + y * 640,
                    640 * sizeof(uint32_t));
    }
    repaint(m_screenArea.expanded(12));
}
