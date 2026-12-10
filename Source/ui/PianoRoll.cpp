#include "PianoRoll.h"
#include "Theme.h"

using namespace juce;

PianoRoll::PianoRoll (BasslineProcessor& p) : proc (p)
{
    startTimerHz (30);
}

void PianoRoll::timerCallback()
{
    const auto rp = proc.currentRenderParams();
    const String sig = String (rp.key) + "/" + String (rp.scale) + "/" + String (rp.octave) + "/" + String (rp.gate, 2)
                       + "/" + String (proc.getTranspose());
    const double ph = proc.getPlayheadTick();
    if (proc.getPatternVersion() != lastVersion || std::abs (ph - lastPlayhead) > 0.5 || sig != lastRenderSig)
    {
        lastVersion = proc.getPatternVersion();
        lastPlayhead = ph;
        lastRenderSig = sig;
        repaint();
    }
}

static int absDegree (const bw::Note& n) { return n.degree + 7 * n.octave; }

PianoRoll::Range PianoRoll::laneRange() const
{
    if (dragging)
        return frozenRange;
    const auto& pat = proc.getPattern();
    int lo = 0, hi = 7;
    for (const auto& n : pat.notes)
    {
        lo = std::min (lo, absDegree (n));
        hi = std::max (hi, absDegree (n));
    }
    lo -= 2;
    hi += 2;
    while (hi - lo < 13)
        (hi - lo) % 2 == 0 ? ++hi : --lo;
    return { lo, hi };
}

Rectangle<float> PianoRoll::gridArea() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (46.f).withTrimmedTop (20.f).reduced (0.f, 2.f);
}

float PianoRoll::tickToX (int tick) const
{
    const auto g = gridArea();
    return g.getX() + g.getWidth() * (float) tick / (float) shown().lengthTicks();
}

int PianoRoll::xToStep (float x) const
{
    const auto g = gridArea();
    const int steps = shown().bars * bw::kStepsPerBar;
    return jlimit (0, steps - 1, (int) ((x - g.getX()) / g.getWidth() * (float) steps));
}

float PianoRoll::laneToY (int lane) const
{
    const auto r = laneRange();
    const auto g = gridArea();
    const float h = g.getHeight() / (float) (r.hi - r.lo + 1);
    return g.getBottom() - (float) (lane - r.lo + 1) * h;
}

int PianoRoll::yToLane (float y) const
{
    const auto r = laneRange();
    const auto g = gridArea();
    const float h = g.getHeight() / (float) (r.hi - r.lo + 1);
    return jlimit (r.lo, r.hi, r.lo + (int) ((g.getBottom() - y) / h));
}

int PianoRoll::hitNote (Point<float> p) const
{
    const auto& pat = shown();
    const auto r = laneRange();
    const float h = gridArea().getHeight() / (float) (r.hi - r.lo + 1);
    for (int i = (int) pat.notes.size() - 1; i >= 0; --i)
    {
        const auto& n = pat.notes[(size_t) i];
        const float x0 = tickToX (n.startTick);
        const float x1 = std::max (x0 + 8.f, tickToX (n.startTick + n.lengthTicks));
        const float y = laneToY (absDegree (n));
        if (Rectangle<float> (x0, y, x1 - x0, h).contains (p))
            return i;
    }
    return -1;
}

void PianoRoll::paint (Graphics& g)
{
    const auto& pat = shown();
    const auto rp = proc.currentRenderParams();
    const auto& scale = bw::getScales()[(size_t) rp.scale];
    const auto r = laneRange();
    const auto area = gridArea();
    const int lanes = r.hi - r.lo + 1;
    const float laneH = area.getHeight() / (float) lanes;
    const int loopTicks = pat.lengthTicks();

    g.fillAll (Theme::panel);

    // lanes
    for (int lane = r.lo; lane <= r.hi; ++lane)
    {
        const float y = laneToY (lane);
        const bool isRoot = ((lane % 7) + 7) % 7 == 0;
        g.setColour (isRoot ? Theme::laneRoot : (lane % 2 == 0 ? Theme::laneA : Theme::laneB));
        g.fillRect (area.getX(), y, area.getWidth(), laneH);

        const int pitch = 36 + rp.key + 12 * rp.octave + proc.getTranspose() + bw::degreeToSemitones (scale, lane);
        g.setColour (isRoot ? Theme::accent : Theme::textDim);
        g.setFont (FontOptions (11.f, isRoot ? Font::bold : Font::plain));
        g.drawText (bw::midiNoteName (pitch), 2, (int) y, 40, (int) laneH, Justification::centredRight);
    }

    // vertical grid
    const int steps = pat.bars * bw::kStepsPerBar;
    for (int s = 0; s <= steps; ++s)
    {
        const float x = tickToX (s * bw::kTicksPer16th);
        const bool bar = s % 16 == 0, beat = s % 4 == 0;
        g.setColour (bar ? Theme::gridBar : beat ? Theme::gridBeat : Theme::gridStep);
        g.drawVerticalLine ((int) x, area.getY(), area.getBottom());
        if (bar && s < steps)
        {
            g.setColour (Theme::textDim);
            g.setFont (FontOptions (11.f));
            g.drawText (String (s / 16 + 1), (int) x + 13, 2, 30, 16, Justification::centredLeft);
        }
        if (beat && s < steps)
        {
            // kick reference: where a 4/4 kick lands
            g.setColour (Theme::kick);
            g.fillEllipse (x + 2.f, 6.f, 7.f, 7.f);
        }
    }

    // notes
    const float gate = rp.gate;
    const int n = (int) pat.notes.size();
    for (int i = 0; i < n; ++i)
    {
        const auto& note = pat.notes[(size_t) i];
        const float x0 = tickToX (note.startTick);
        const int lenTicks = note.slide ? note.lengthTicks : std::max (6, (int) (note.lengthTicks * gate));
        const float x1 = tickToX (std::min (loopTicks, note.startTick + lenTicks));
        const float y = laneToY (absDegree (note));
        auto rect = Rectangle<float> (x0 + 1.f, y + 1.f, std::max (4.f, x1 - x0 - 2.f), laneH - 2.f);

        const float velAlpha = 0.55f + 0.45f * (float) note.velocity / 127.f;
        auto col = (note.accent ? Theme::noteAccent : Theme::note).withMultipliedAlpha (velAlpha);
        if (dragging && i == dragIndex)
            col = Theme::noteSelected;
        g.setColour (col);
        g.fillRoundedRectangle (rect, 3.f);
        if (note.octave != 0)
        {
            g.setColour (Colours::white.withAlpha (0.6f));
            g.drawRoundedRectangle (rect, 3.f, 1.2f);
        }

        if (note.slide && n > 1)
        {
            const auto& next = pat.notes[(size_t) ((i + 1) % n)];
            const float nx = i + 1 < n ? tickToX (next.startTick) : area.getRight();
            const float ny = laneToY (absDegree (next)) + laneH * 0.5f;
            g.setColour (Theme::slide);
            g.drawLine (x1 - 2.f, y + laneH * 0.5f, nx, ny, 2.f);
        }
    }

    // playhead
    const double ph = proc.getPlayheadTick();
    if (ph >= 0.0)
    {
        const float x = area.getX() + area.getWidth() * (float) (ph / loopTicks);
        g.setColour (Theme::playhead);
        g.drawVerticalLine ((int) x, area.getY(), area.getBottom());
    }

    g.setColour (Theme::outline);
    g.drawRect (getLocalBounds(), 1);
}

void PianoRoll::commit (bw::Pattern p)
{
    bw::fitLengths (p, proc.currentGenParams().style);
    proc.setPattern (p);
}

void PianoRoll::mouseDown (const MouseEvent& e)
{
    if (! gridArea().contains (e.position))
        return;
    const int idx = hitNote (e.position);
    auto pat = proc.getPattern();

    if (idx >= 0)
    {
        auto& note = pat.notes[(size_t) idx];
        if (e.mods.isPopupMenu())
        {
            note.slide = ! note.slide;
            commit (pat);
            return;
        }
        if (e.mods.isShiftDown())
        {
            note.octave = note.octave != 0 ? 0 : 1;
            commit (pat);
            return;
        }
        if (e.mods.isAltDown())
        {
            note.accent = ! note.accent;
            note.velocity = note.accent ? 120 : 100;
            commit (pat);
            return;
        }
        frozenRange = laneRange();
        dragging = true;
        dragIndex = idx;
        editPattern = pat;
        dragStartLane = yToLane (e.position.y);
        dragStartStep = xToStep (e.position.x);
        origDegree = note.degree;
        origOctave = note.octave;
        origTick = note.startTick;
        repaint();
        return;
    }

    // add a note on the clicked step / lane
    const int step = xToStep (e.position.x);
    bw::Note nn;
    nn.startTick = step * bw::kTicksPer16th;
    nn.degree = yToLane (e.position.y);
    nn.lengthTicks = bw::kTicksPer16th * 2;
    nn.velocity = 100;
    pat.notes.push_back (nn);
    commit (pat);
}

void PianoRoll::mouseDrag (const MouseEvent& e)
{
    if (! dragging || dragIndex < 0)
        return;
    auto& note = editPattern.notes[(size_t) dragIndex];
    const int dLane = yToLane (e.position.y) - dragStartLane;
    const int dStep = xToStep (e.position.x) - dragStartStep;
    note.degree = origDegree + 7 * origOctave + dLane;
    note.octave = 0;
    note.startTick = jlimit (0, editPattern.lengthTicks() - bw::kTicksPer16th, origTick + dStep * bw::kTicksPer16th);
    repaint();
}

void PianoRoll::mouseUp (const MouseEvent&)
{
    if (! dragging)
        return;
    dragging = false;
    const bool changed = ! (editPattern == proc.getPattern());
    if (changed)
        commit (editPattern);
    dragIndex = -1;
    repaint();
}

void PianoRoll::mouseDoubleClick (const MouseEvent& e)
{
    dragging = false;
    const int idx = hitNote (e.position);
    if (idx < 0)
        return;
    auto pat = proc.getPattern();
    if (pat.notes.size() <= 1)
        return;
    pat.notes.erase (pat.notes.begin() + idx);
    commit (pat);
}
