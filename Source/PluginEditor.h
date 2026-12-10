#pragma once

#include "PluginProcessor.h"
#include "ui/PianoRoll.h"
#include "ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** Drag this onto an Ableton clip slot / the arrangement to drop the bassline as a MIDI clip. */
class DragMidiButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit DragMidiButton (BasslineProcessor& p) : proc (p)
    {
        setTooltip ("Drag onto a clip slot or the arrangement to drop the bassline as a MIDI clip");
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    }
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragStarted = false; }

private:
    BasslineProcessor& proc;
    bool dragStarted = false;
};

class BasslineEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BasslineEditor (BasslineProcessor&);
    ~BasslineEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
    };
    struct Combo
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
    };
    struct Toggle
    {
        juce::TextButton button;
        std::unique_ptr<APVTS::ButtonAttachment> attachment;
    };

    void timerCallback() override;
    void setupKnob (Knob&, const char* paramId, const juce::String& name, const juce::String& tip);
    void setupCombo (Combo&, const char* paramId, const juce::String& name, const juce::StringArray& items);
    void setupToggle (Toggle&, const char* paramId, const juce::String& name, const juce::String& tip);
    void updateSlotButtons();
    void saveMidiFile();

    BasslineProcessor& proc;
    BasslineLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    Combo style, key, scale, bars, progression, sound;
    Knob density, complexity, octaveJumps, slides, humanize, mutation;
    Knob swing, gate, octave;
    Knob tone, resonance, drive, glide, decay, level;
    Toggle lockRhythm, lockPitch, avoidKick, keyFollow, preview, synthOn;

    juce::TextButton generateBtn { "GENERATE" }, mutateBtn { "MUTATE" }, undoBtn { "UNDO" }, redoBtn { "REDO" },
        saveBtn { "SAVE .MID" };
    std::array<juce::TextButton, 8> slotBtns;
    DragMidiButton dragBtn;
    juce::Label infoLabel, slotsLabel;
    PianoRoll roll;

    std::unique_ptr<juce::FileChooser> chooser;
    int lastVersion = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BasslineEditor)
};
