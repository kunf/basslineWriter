#include "Theme.h"

#include <BinaryData.h>

using namespace juce;

namespace Theme
{
static Typeface::Ptr typeface (Weight w)
{
    static Typeface::Ptr faces[4] = {
        Typeface::createSystemTypefaceFor (BinaryData::InterRegular_otf, BinaryData::InterRegular_otfSize),
        Typeface::createSystemTypefaceFor (BinaryData::InterMedium_otf, BinaryData::InterMedium_otfSize),
        Typeface::createSystemTypefaceFor (BinaryData::InterSemiBold_otf, BinaryData::InterSemiBold_otfSize),
        Typeface::createSystemTypefaceFor (BinaryData::InterBold_otf, BinaryData::InterBold_otfSize),
    };
    return faces[(int) w];
}

Font font (float size, Weight w)
{
    return Font (FontOptions (typeface (w)).withHeight (size));
}

void drawCaution (Graphics& g, Rectangle<float> a, Colour c)
{
    const auto r = a.withSizeKeepingCentre (12.f, 11.f);
    Path tri;
    tri.addTriangle (r.getCentreX(), r.getY(), r.getRight(), r.getBottom(), r.getX(), r.getBottom());
    g.setColour (c);
    g.strokePath (tri, PathStrokeType (1.3f, PathStrokeType::curved, PathStrokeType::rounded));
    g.drawLine (r.getCentreX(), r.getY() + 4.f, r.getCentreX(), r.getBottom() - 3.5f, 1.4f);
    g.fillEllipse (r.getCentreX() - 0.8f, r.getBottom() - 2.4f, 1.6f, 1.6f);
}
} // namespace Theme

//==============================================================================
static void drawIcon (Graphics& g, const String& icon, Rectangle<float> r, Colour c)
{
    Path p;
    const auto b = r.withSizeKeepingCentre (15.f, 15.f);
    const float x = b.getX(), y = b.getY(), s = b.getWidth() / 24.f;
    auto P = [&] (float px, float py) { return Point<float> (x + px * s, y + py * s); };
    if (icon == "undo" || icon == "redo")
    {
        const bool redo = icon == "redo";
        auto X = [&] (float px) { return redo ? 24.f - px : px; };
        p.startNewSubPath (P (X (9), 14));
        p.lineTo (P (X (4), 9));
        p.lineTo (P (X (9), 4));
        p.startNewSubPath (P (X (4), 9));
        p.lineTo (P (X (14), 9));
        p.cubicTo (P (X (21), 9), P (X (21), 21), P (X (14), 21));
        p.lineTo (P (X (11), 21));
    }
    else if (icon == "file")
    {
        p.startNewSubPath (P (14, 3));
        p.lineTo (P (6, 3));
        p.lineTo (P (6, 21));
        p.lineTo (P (19, 21));
        p.lineTo (P (19, 8));
        p.closeSubPath();
        p.startNewSubPath (P (14, 3));
        p.lineTo (P (14, 8));
        p.lineTo (P (19, 8));
        p.startNewSubPath (P (9, 15));
        p.lineTo (P (12.5f, 18.5f));
        p.lineTo (P (16, 15));
        p.startNewSubPath (P (12.5f, 11));
        p.lineTo (P (12.5f, 18.5f));
    }
    else if (icon == "minus" || icon == "plus")
    {
        p.startNewSubPath (P (6, 12));
        p.lineTo (P (18, 12));
        if (icon == "plus")
        {
            p.startNewSubPath (P (12, 6));
            p.lineTo (P (12, 18));
        }
    }
    else if (icon == "prev" || icon == "next")
    {
        const bool next = icon == "next";
        p.startNewSubPath (P (next ? 9.f : 15.f, 5));
        p.lineTo (P (next ? 16.f : 8.f, 12));
        p.lineTo (P (next ? 9.f : 15.f, 19));
    }
    g.setColour (c);
    g.strokePath (p, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
}

//==============================================================================
BasslineLookAndFeel::BasslineLookAndFeel()
{
    setColour (ResizableWindow::backgroundColourId, Theme::ground);
    setColour (Label::textColourId, Theme::text);
    setColour (ComboBox::backgroundColourId, Theme::control);
    setColour (ComboBox::textColourId, Theme::text);
    setColour (ComboBox::outlineColourId, Theme::line);
    setColour (ComboBox::arrowColourId, Theme::dim);
    setColour (PopupMenu::backgroundColourId, Theme::control);
    setColour (PopupMenu::textColourId, Theme::text);
    setColour (PopupMenu::headerTextColourId, Theme::dim);
    setColour (PopupMenu::highlightedBackgroundColourId, Theme::accent.withAlpha (0.22f));
    setColour (PopupMenu::highlightedTextColourId, Theme::text);
    setColour (TextButton::buttonColourId, Theme::control);
    setColour (TextButton::buttonOnColourId, Theme::control);
    setColour (TextButton::textColourOffId, Theme::text);
    setColour (TextButton::textColourOnId, Theme::text);
    setColour (Slider::textBoxTextColourId, Theme::text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, Theme::accent.withAlpha (0.3f));
    setColour (TextEditor::backgroundColourId, Theme::control);
    setColour (TextEditor::textColourId, Theme::text);
    setColour (TextEditor::highlightColourId, Theme::accent.withAlpha (0.35f));
    setColour (TextEditor::outlineColourId, Theme::line);
    setColour (TextEditor::focusedOutlineColourId, Theme::accent);
    setColour (CaretComponent::caretColourId, Theme::accent);
    setColour (TooltipWindow::backgroundColourId, Theme::control);
    setColour (TooltipWindow::textColourId, Theme::text);
    setColour (TooltipWindow::outlineColourId, Theme::line);
}

Typeface::Ptr BasslineLookAndFeel::getTypefaceForFont (const Font& f)
{
    return Theme::font (f.getHeight(), f.isBold() ? Theme::Weight::SemiBold : Theme::Weight::Medium).getTypefacePtr();
}

void BasslineLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start,
                                            float end, Slider& s)
{
    const bool big = s.getProperties()["big"];
    const float size = big ? 52.f : 40.f;
    const auto c = Rectangle<int> (x, y, w, h).toFloat().getCentre();
    const float r = size * 0.5f - 4.f;
    const float stroke = big ? 4.f : 3.f;
    const float angle = start + pos * (end - start);

    Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.f, start, end, true);
    g.setColour (Theme::line);
    g.strokePath (track, PathStrokeType (stroke, PathStrokeType::curved, PathStrokeType::rounded));

    Path value;
    value.addCentredArc (c.x, c.y, r, r, 0.f, start, angle, true);
    g.setColour (s.isEnabled() ? Theme::accent : Theme::faint);
    g.strokePath (value, PathStrokeType (stroke, PathStrokeType::curved, PathStrokeType::rounded));

    g.setColour (s.isMouseOverOrDragging() ? Theme::controlHi : Theme::control);
    g.fillEllipse (Rectangle<float> ((r - 6.f) * 2.f, (r - 6.f) * 2.f).withCentre (c));

    const Point<float> dir (std::sin (angle), -std::cos (angle));
    g.setColour (Theme::text);
    g.drawLine ({ c + dir * (r * 0.45f), c + dir * (r * 0.78f) }, 2.f);

    if (s.hasKeyboardFocus (true))
    {
        g.setColour (Theme::accentLine);
        g.drawEllipse (Rectangle<float> (size, size).withCentre (c), 1.5f);
    }
}

void BasslineLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                            Slider::SliderStyle, Slider&)
{
    const auto r = Rectangle<float> ((float) x, (float) y + h * 0.5f - 2.f, (float) w, 4.f);
    g.setColour (Theme::line);
    g.fillRoundedRectangle (r, 2.f);
    g.setColour (Theme::accent);
    g.fillRoundedRectangle (r.withRight (pos), 2.f);
    g.setColour (Theme::text);
    g.fillEllipse (Rectangle<float> (10.f, 10.f).withCentre ({ pos, r.getCentreY() }));
}

void BasslineLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const auto& props = b.getProperties();
    const bool primary = props["primary"], isSwitch = props["switch"], on = b.getToggleState();

    if (primary)
    {
        auto c = Theme::accent;
        if (over) c = c.brighter (0.12f);
        if (down) c = c.darker (0.12f);
        g.setColour (c);
        g.fillRoundedRectangle (r, Theme::radius);
        return;
    }

    if (isSwitch)
    {
        g.setColour (over ? Theme::control.withAlpha (0.6f) : Colours::transparentBlack);
        g.fillRoundedRectangle (r, Theme::radius);
        g.setColour (on && b.isEnabled() ? Theme::accentLine : Theme::line);
        g.drawRoundedRectangle (r, Theme::radius, 1.f);
        return;
    }

    auto c = Theme::control;
    if (over && b.isEnabled()) c = Theme::controlHi;
    if (down) c = c.darker (0.15f);
    g.setColour (c);
    g.fillRoundedRectangle (r, Theme::radius);
    g.setColour (Theme::line);
    g.drawRoundedRectangle (r, Theme::radius, 1.f);
}

Font BasslineLookAndFeel::getTextButtonFont (TextButton& b, int)
{
    if (b.getProperties()["primary"])
        return Theme::font (13.f, Theme::Weight::SemiBold);
    if (b.getProperties()["small"])
        return Theme::font (11.f, Theme::Weight::SemiBold);
    return Theme::font (12.f, Theme::Weight::SemiBold);
}

void BasslineLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    const auto& props = b.getProperties();
    auto r = b.getLocalBounds().toFloat();
    const bool enabled = b.isEnabled();

    if (props.contains ("icon"))
    {
        drawIcon (g, props["icon"].toString(), r, enabled ? Theme::text : Theme::faint);
        return;
    }

    const auto f = getTextButtonFont (b, b.getHeight());
    g.setFont (f);
    const String text = b.getButtonText().toUpperCase();
    const float tracking = 0.04f * f.getHeight();

    if (props["switch"])
    {
        const bool on = b.getToggleState() && enabled;
        const float tw = GlyphArrangement::getStringWidth (f, text) + tracking * (float) text.length();
        const float total = 7.f + 7.f + tw;
        float x0 = r.getCentreX() - total * 0.5f;
        g.setColour (on ? Theme::accent : Theme::ledOff);
        g.fillEllipse (x0, r.getCentreY() - 3.5f, 7.f, 7.f);
        g.setColour (on ? Theme::text : (enabled ? Theme::dim : Theme::faint));
        g.drawText (text, Rectangle<float> (x0 + 14.f, r.getY(), tw + 4.f, r.getHeight()), Justification::centredLeft);
        return;
    }

    g.setColour (props["primary"] ? Theme::onAccent : (enabled ? Theme::text : Theme::faint));
    g.drawText (text, r, Justification::centred);
}

void BasslineLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<int> (w, h).toFloat().reduced (0.5f);
    g.setColour (box.isMouseOver (true) ? Theme::controlHi : Theme::control);
    g.fillRoundedRectangle (r, Theme::radius);
    g.setColour (box.hasKeyboardFocus (true) ? Theme::accentLine : Theme::line);
    g.drawRoundedRectangle (r, Theme::radius, 1.f);

    Path arrow;
    const float ax = (float) w - 15.f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
    g.setColour (Theme::dim);
    g.fillPath (arrow);
}

Font BasslineLookAndFeel::getComboBoxFont (ComboBox&) { return Theme::font (12.5f, Theme::Weight::Medium); }

void BasslineLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (2, 1, box.getWidth() - 24, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

Font BasslineLookAndFeel::getPopupMenuFont() { return Theme::font (13.f, Theme::Weight::Medium); }

Label* BasslineLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (Theme::font (12.f, Theme::Weight::Medium));
    l->setColour (Label::textColourId, Theme::text);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setColour (Label::backgroundWhenEditingColourId, Theme::control);
    l->setColour (Label::outlineWhenEditingColourId, Theme::accent);
    return l;
}

void BasslineLookAndFeel::drawTooltip (Graphics& g, const String& text, int width, int height)
{
    auto r = Rectangle<int> (width, height).toFloat();
    g.setColour (Theme::control);
    g.fillRoundedRectangle (r, 5.f);
    g.setColour (Theme::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.f, 1.f);
    g.setColour (Theme::text);
    g.setFont (Theme::font (12.f, Theme::Weight::Medium));
    g.drawFittedText (text, Rectangle<int> (width, height).reduced (10, 6), Justification::centredLeft, 4);
}

void BasslineLookAndFeel::drawCornerResizer (Graphics& g, int w, int h, bool over, bool dragging)
{
    // three short grip lines kept inside the outer corner, clear of the panels
    g.setColour (over || dragging ? Theme::dim : Theme::faint);
    for (int i = 1; i <= 3; ++i)
    {
        const float d = 3.f * (float) i + 1.f;
        g.drawLine ((float) w - d, (float) h - 1.5f, (float) w - 1.5f, (float) h - d, 1.f);
    }
}

Rectangle<int> BasslineLookAndFeel::getTooltipBounds (const String& tip, Point<int> pos, Rectangle<int> parent)
{
    const auto f = Theme::font (12.f, Theme::Weight::Medium);
    const int w = jmin (320, (int) GlyphArrangement::getStringWidth (f, tip) + 22);
    const int lines = jmax (1, (int) std::ceil (GlyphArrangement::getStringWidth (f, tip) / 298.f));
    const int h = 12 + lines * 16;
    return Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 18,
                           pos.y > parent.getCentreY() ? pos.y - (h + 8) : pos.y + 8, w, h)
        .constrainedWithin (parent);
}
