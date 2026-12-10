#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace Theme
{
using juce::Colour;
inline const Colour bg          { 0xff121317 };
inline const Colour panel       { 0xff1a1c22 };
inline const Colour panelLight  { 0xff23262e };
inline const Colour outline     { 0xff2e323c };
inline const Colour text        { 0xffe8e9ed };
inline const Colour textDim     { 0xff8a8f9c };
inline const Colour accent      { 0xffc6ff3d }; // acid lime
inline const Colour accent2     { 0xffff5f8a }; // pink for slides / accents
inline const Colour laneA       { 0xff1d2027 };
inline const Colour laneB       { 0xff1a1d23 };
inline const Colour laneRoot    { 0xff262b22 };
inline const Colour gridStep    { 0xff23262e };
inline const Colour gridBeat    { 0xff30343e };
inline const Colour gridBar     { 0xff4a505e };
inline const Colour kick        { 0xff3a3f4b };
inline const Colour note        { 0xffc6ff3d };
inline const Colour noteAccent  { 0xfff2ffcf };
inline const Colour noteSelected{ 0xff5fd7ff };
inline const Colour slide       { 0xffff5f8a };
inline const Colour playhead    { 0xffffffff };
} // namespace Theme

class BasslineLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BasslineLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                           juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
};
