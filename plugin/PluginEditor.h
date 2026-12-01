#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

#include "nop/ui/canvas.hpp"
#include "PluginProcessor.h"

class Nop72AudioProcessorEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer,
                                  private juce::MidiKeyboardState::Listener {
public:
    explicit Nop72AudioProcessorEditor(Nop72AudioProcessor& owner);
    ~Nop72AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshScreen();
    void handleNoteOn(juce::MidiKeyboardState*, int midiChannel,
                      int midiNoteNumber, float velocity) override;
    void handleNoteOff(juce::MidiKeyboardState*, int midiChannel,
                       int midiNoteNumber, float velocity) override;
    void setUiKey(int key);
    void sendUiKey();
    void releaseUiNotes();
    void allNotesOff();
    void focusLost(FocusChangeType) override;

    Nop72AudioProcessor& m_processor;
    juce::Image m_screenImage{juce::Image::ARGB, 640, 320, true};
    nop::ui::Canvas m_canvas{640, 320};

    juce::Slider m_pitch;
    juce::Slider m_level;
    juce::Slider m_attack;
    juce::Slider m_release;
    juce::Label m_pitchLabel;
    juce::Label m_levelLabel;
    juce::Label m_attackLabel;
    juce::Label m_releaseLabel;

    using Attachment =
        juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> m_pitchAttachment;
    std::unique_ptr<Attachment> m_levelAttachment;
    std::unique_ptr<Attachment> m_attackAttachment;
    std::unique_ptr<Attachment> m_releaseAttachment;

    juce::MidiKeyboardComponent m_keyboard;
    juce::Rectangle<int> m_screenArea{300, 34, 600, 300};
    juce::Rectangle<int> m_keyboardArea{100, 552, 1000, 104};

    juce::ToggleButton m_tapePlay{"PLAY"};
    juce::ToggleButton m_tapeRecord{"REC"};
    juce::ToggleButton m_tapeLoop{"LOOP"};
    juce::ToggleButton m_tapeReverse{"REV"};
    juce::ComboBox m_tapeTrack;
    juce::Slider m_tapeSpeed;
    juce::Label m_tapeSpeedLabel;
    juce::Label m_tapeTrackLabel;
    juce::Label m_tapePositionLabel;
    juce::TextButton m_exportButton{"EXPORT ZIP"};
    juce::TextButton m_allNotesOffButton{"ALL NOTES OFF"};
    std::unique_ptr<juce::FileChooser> m_exportChooser;
    int m_exportFlashFrames = 0;
    std::vector<int> m_uiHeld;
    int m_uiKeyCode = 0;
    int m_uiHeartbeat = 0;
    int m_uiHeartbeatTicks = 0;
    int m_uiHeldTicks = 0;

    class GlobalMouse final : public juce::MouseListener {
    public:
        explicit GlobalMouse(Nop72AudioProcessorEditor& editor)
            : m_editor(editor) {}
        void mouseUp(const juce::MouseEvent&) override {
            m_editor.releaseUiNotes();
        }
    private:
        Nop72AudioProcessorEditor& m_editor;
    };
    GlobalMouse m_globalMouse{*this};

    using ButtonAttachment =
        juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<ButtonAttachment> m_tapePlayAttachment;
    std::unique_ptr<ButtonAttachment> m_tapeRecordAttachment;
    std::unique_ptr<ButtonAttachment> m_tapeLoopAttachment;
    std::unique_ptr<ButtonAttachment> m_tapeReverseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
        m_tapeTrackAttachment;
    std::unique_ptr<Attachment> m_tapeSpeedAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Nop72AudioProcessorEditor)
};
