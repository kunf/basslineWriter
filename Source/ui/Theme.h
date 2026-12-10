#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** "The usual": the category-standard plugin look, played straight.
    Graphite surfaces, one blue accent for the primary action / live state / notes,
    amber only for slides, Inter throughout. */
namespace Theme
{
using juce::Colour;
inline const Colour ground      { 0xff15161a };
inline const Colour panel       { 0xff1d1f24 };
inline const Colour panel2      { 0xff191a1f };
inline const Colour line        { 0xff2c2f36 };
inline const Colour control     { 0xff262930 };
inline const Colour controlHi   { 0xff2e323a };
inline const Colour text        { 0xffeceef2 };
inline const Colour dim         { 0xff9198a5 };
inline const Colour faint       { 0xff5d6370 };
inline const Colour accent      { 0xff4d9fff };
inline const Colour accentLine  { 0x994d9fff };
inline const Colour onAccent    { 0xffffffff };
inline const Colour ledOff      { 0xff3a3e47 };
inline const Colour slotFull    { 0xff323743 };
inline const Colour live        { 0xff46d38a };
inline const Colour slide       { 0xfff0b23e };
inline const Colour error       { 0xffff6b6b };
inline const Colour note        { 0xff4d9fff };
inline const Colour noteAccent  { 0xffb8d8ff };
inline const Colour laneA       { 0xff1d1f24 };
inline const Colour laneB       { 0xff1f2127 };
inline const Colour laneRoot    { 0x124d9fff };
inline const Colour gridStep    { 0xff262930 };
inline const Colour gridBeat    { 0xff31353d };
inline const Colour gridBar     { 0xff4a505c };
inline const Colour kick        { 0xff4a505c };
inline const Colour playhead    { 0xffffffff };

constexpr int designW = 1060, designH = 700;
constexpr float radius = 6.f;

enum class Weight { Regular, Medium, SemiBold, Bold };
juce::Font font (float size, Weight w = Weight::Medium);

/** Caution mark (outlined triangle with !): warnings never rely on colour alone. */
void drawCaution (juce::Graphics&, juce::Rectangle<float> area, juce::Colour);
} // namespace Theme

class BasslineLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BasslineLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                           juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
    void drawCornerResizer (juce::Graphics&, int w, int h, bool isMouseOver, bool isMouseDragging) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                           juce::Rectangle<int> parentArea) override;

    /** Button properties understood by the look and feel:
        "primary" = solid accent (only GENERATE), "switch" = LED switch, "icon" = icon only. */
};
