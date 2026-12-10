#pragma once

#include "PluginProcessor.h"
#include "ui/PianoRoll.h"
#include "ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

class MainView;

/** The plugin window. All controls live in MainView, laid out at the 1060x640
    design size; the editor scales it (100-150 %, fixed aspect) so the UI stays
    readable on laptops and 4K screens alike. */
class BasslineEditor : public juce::AudioProcessorEditor
{
public:
    explicit BasslineEditor (BasslineProcessor&);
    ~BasslineEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    BasslineProcessor& proc;
    BasslineLookAndFeel lnf;
    std::unique_ptr<MainView> view;
    std::unique_ptr<juce::TooltipWindow> tooltips;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BasslineEditor)
};
