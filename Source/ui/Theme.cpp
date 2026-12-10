#include "Theme.h"

using namespace juce;

BasslineLookAndFeel::BasslineLookAndFeel()
{
    setColour (ResizableWindow::backgroundColourId, Theme::bg);
    setColour (Label::textColourId, Theme::text);
    setColour (ComboBox::backgroundColourId, Theme::panelLight);
    setColour (ComboBox::textColourId, Theme::text);
    setColour (ComboBox::outlineColourId, Theme::outline);
    setColour (ComboBox::arrowColourId, Theme::accent);
    setColour (PopupMenu::backgroundColourId, Theme::panelLight);
    setColour (PopupMenu::textColourId, Theme::text);
    setColour (PopupMenu::highlightedBackgroundColourId, Theme::accent.withAlpha (0.25f));
    setColour (PopupMenu::highlightedTextColourId, Theme::text);
    setColour (TextButton::buttonColourId, Theme::panelLight);
    setColour (TextButton::buttonOnColourId, Theme::accent);
    setColour (TextButton::textColourOffId, Theme::text);
    setColour (TextButton::textColourOnId, Theme::bg);
    setColour (Slider::textBoxTextColourId, Theme::textDim);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::rotarySliderFillColourId, Theme::accent);
    setColour (TooltipWindow::backgroundColourId, Theme::panelLight);
    setColour (TooltipWindow::textColourId, Theme::text);
}

void BasslineLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start,
                                            float end, Slider&)
{
    const auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (4.f);
    const float radius = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = start + pos * (end - start);
    const float stroke = 3.5f;

    Path track;
    track.addCentredArc (c.x, c.y, radius - stroke, radius - stroke, 0.f, start, end, true);
    g.setColour (Theme::outline);
    g.strokePath (track, PathStrokeType (stroke, PathStrokeType::curved, PathStrokeType::rounded));

    Path value;
    value.addCentredArc (c.x, c.y, radius - stroke, radius - stroke, 0.f, start, angle, true);
    g.setColour (Theme::accent);
    g.strokePath (value, PathStrokeType (stroke, PathStrokeType::curved, PathStrokeType::rounded));

    g.setColour (Theme::panelLight);
    g.fillEllipse (Rectangle<float> (radius * 1.2f, radius * 1.2f).withCentre (c));
    const Point<float> tip (c.x + std::sin (angle) * radius * 0.55f, c.y - std::cos (angle) * radius * 0.55f);
    g.setColour (Theme::text);
    g.drawLine ({ c, tip }, 2.f);
}

void BasslineLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    const bool on = b.getToggleState();
    auto base = on ? Theme::accent : Theme::panelLight;
    if (b.getProperties()["primary"])
        base = on ? Theme::accent : Theme::accent.withAlpha (0.85f);
    if (over) base = base.brighter (0.08f);
    if (down) base = base.darker (0.1f);
    g.setColour (base);
    g.fillRoundedRectangle (r, 5.f);
    g.setColour (Theme::outline);
    g.drawRoundedRectangle (r, 5.f, 1.f);
}

void BasslineLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<int> (w, h).toFloat().reduced (1.f);
    g.setColour (Theme::panelLight);
    g.fillRoundedRectangle (r, 5.f);
    g.setColour (Theme::outline);
    g.drawRoundedRectangle (r, 5.f, 1.f);

    Path arrow;
    const float ax = (float) w - 14.f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
    g.setColour (Theme::accent);
    g.fillPath (arrow);
}
