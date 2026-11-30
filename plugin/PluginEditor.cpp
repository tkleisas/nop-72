#include "PluginEditor.h"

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
    styleLabel(m_pitchLabel, "PITCH", kBlue);
    styleLabel(m_levelLabel, "LEVEL", kMint);
    styleLabel(m_attackLabel, "ATTACK", kBone);
    styleLabel(m_releaseLabel, "RELEASE", kAmber);

    addAndMakeVisible(m_pitch);
    addAndMakeVisible(m_level);
    addAndMakeVisible(m_attack);
    addAndMakeVisible(m_release);
    addAndMakeVisible(m_pitchLabel);
    addAndMakeVisible(m_levelLabel);
    addAndMakeVisible(m_attackLabel);
    addAndMakeVisible(m_releaseLabel);

    m_pitch.setRange(-24.0, 24.0, 0.01);
    m_level.setRange(0.0, 1.0, 0.001);
    m_attack.setRange(0.001, 2.0, 0.001);
    m_release.setRange(0.005, 4.0, 0.001);
    m_pitch.setTextValueSuffix(" st");
    m_attack.setTextValueSuffix(" s");
    m_release.setTextValueSuffix(" s");

    auto& state = owner.apvts();
    m_pitchAttachment = std::make_unique<Attachment>(state, "pitch", m_pitch);
    m_levelAttachment = std::make_unique<Attachment>(state, "level", m_level);
    m_attackAttachment =
        std::make_unique<Attachment>(state, "attack", m_attack);
    m_releaseAttachment =
        std::make_unique<Attachment>(state, "release", m_release);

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

    startTimerHz(30);
}

Nop72AudioProcessorEditor::~Nop72AudioProcessorEditor() { stopTimer(); }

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

    g.setColour(kDim);
    g.setFont(juce::Font(9.0f, juce::Font::plain));
    g.drawText("T1 ENGINE / SINE", 302, 346, 300, 18,
               juce::Justification::centredLeft);
    g.drawText("CLICK A KNOB OR PLAY THE KEYBOARD", 700, 346, 300, 18,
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
}

void Nop72AudioProcessorEditor::timerCallback() {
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
