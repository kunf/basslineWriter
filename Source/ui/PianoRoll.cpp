#include "PianoRoll.h"
#include "Theme.h"

using namespace juce;

namespace
{
constexpr float kGutter = 60.f;
constexpr float kRuler = 16.f;
constexpr float kDrum = 20.f;
constexpr float kLane = 60.f;    // step lane height
constexpr float kLaneGap = 6.f;

const char* const kLaneNames[] { "VELOCITY", "CHANCE", "REPEATS" };
const char* const kLaneTips[] { "Velocity: how hard each note plays",
                                "Chance: how likely each note is to play on every pass of the loop",
                                "Repeats: play the note as 2, 3 or 4 quick hits (808 rolls, stutters)" };

int absDegree (const bw::Note& n) { return n.degree + 7 * n.octave; }

bool isFourOnFloor (bw::Genre g) { return g == bw::Genre::TechHouse || g == bw::Genre::House || g == bw::Genre::Acid; }
} // namespace

PianoRoll::PianoRoll (BasslineProcessor& p) : proc (p)
{
    setTitle ("Piano roll");
    setDescription ("Bassline notes. Click to add, drag to move, right-click a note for slide, octave, accent and delete.");
    setTooltip ("Click to add a note, drag to move it, right-click a note for slide / octave / accent / delete");
    startTimerHz (30);
}

//==============================================================================
int PianoRoll::barsPerPage() const { return jmin (4, shown().bars); }
int PianoRoll::getNumPages() const { return jmax (1, (shown().bars + barsPerPage() - 1) / barsPerPage()); }

void PianoRoll::setPage (int p)
{
    p = jlimit (0, getNumPages() - 1, p);
    if (p == page)
        return;
    page = p;
    repaint();
    if (onPageChange)
        onPageChange();
}

int PianoRoll::viewStartTick() const { return getPage() * barsPerPage() * bw::kTicksPerBar; }
int PianoRoll::viewLengthTicks() const { return barsPerPage() * bw::kTicksPerBar; }

void PianoRoll::timerCallback()
{
    const auto rp = proc.currentRenderParams();
    const String sig = String (rp.key) + "/" + String (rp.scale) + "/" + String (rp.octave) + "/" + String (rp.gate, 2)
                       + "/" + String (rp.swing, 3) + "/" + String (proc.getTranspose()) + "/" + String (proc.currentGenParams().style);
    const double ph = proc.getPlayheadTick();

    // follow the playhead across pages
    if (ph >= 0.0 && ! dragging && getNumPages() > 1)
    {
        const int phPage = (int) (ph / viewLengthTicks());
        if (phPage != getPage())
            setPage (phPage);
    }
    if (page >= getNumPages())
        setPage (0);

    if (proc.getPatternVersion() != lastVersion || std::abs (ph - lastPlayhead) > 0.5 || sig != lastRenderSig)
    {
        lastVersion = proc.getPatternVersion();
        lastPlayhead = ph;
        lastRenderSig = sig;
        repaint();
    }
}

//==============================================================================
PianoRoll::Range PianoRoll::laneRange() const
{
    if (dragging)
        return frozenRange;
    const auto& pat = proc.getPattern();
    int lo = 0, hi = 7;
    if (! pat.notes.empty())
    {
        lo = hi = absDegree (pat.notes.front());
        for (const auto& n : pat.notes)
        {
            lo = std::min (lo, absDegree (n));
            hi = std::max (hi, absDegree (n));
        }
    }
    lo -= 1;
    hi += 1;
    while (hi - lo < 9) // at least 10 rows
        (hi - lo) % 2 == 0 ? ++hi : --lo;
    return { lo, hi };
}

Rectangle<float> PianoRoll::gridArea() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (kGutter).withTrimmedTop (kRuler + kDrum)
        .withTrimmedBottom (kLane + kLaneGap);
}

Rectangle<float> PianoRoll::stepLane() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (kGutter).removeFromBottom (kLane).withTrimmedBottom (4.f);
}

Rectangle<float> PianoRoll::laneModeRow (int i) const
{
    const auto lane = stepLane();
    const float h = lane.getHeight() / 3.f;
    return { 4.f, lane.getY() + h * (float) i, kGutter - 8.f, h };
}

Rectangle<float> PianoRoll::laneBar (int i) const
{
    const auto lane = stepLane().reduced (0.f, 3.f);
    const auto& note = shown().notes[(size_t) i];
    const float x = displayX (note.startTick);
    const float w = jlimit (4.f, 12.f, noteRect (i).getWidth() - 2.f);
    float frac = 1.f;
    switch (getLaneMode())
    {
        case LaneMode::Velocity: frac = (float) note.velocity / 127.f; break;
        case LaneMode::Chance: frac = (float) note.probability / 100.f; break;
        case LaneMode::Repeats: frac = (float) note.ratchet / 4.f; break;
    }
    const float h = std::max (2.f, lane.getHeight() * frac);
    return { x + 1.f, lane.getBottom() - h, w, h };
}

int PianoRoll::laneNoteAt (float x) const
{
    const auto& pat = shown();
    const int v0 = viewStartTick(), vLen = viewLengthTicks();
    int best = -1;
    float bestD = 14.f; // px: forgiving, the bars are thin
    for (int i = 0; i < (int) pat.notes.size(); ++i)
    {
        const auto& n = pat.notes[(size_t) i];
        if (n.startTick < v0 || n.startTick >= v0 + vLen)
            continue;
        const auto r = noteRect (i);
        const float d = x < r.getX() ? r.getX() - x : (x > r.getX() + 14.f ? x - r.getX() - 14.f : 0.f);
        if (d < bestD || (d == 0.f && bestD == 0.f))
        {
            bestD = d;
            best = i;
        }
    }
    return best;
}

void PianoRoll::setLaneValue (int i, float y)
{
    if (i < 0 || i >= (int) editPattern.notes.size())
        return;
    const auto lane = stepLane().reduced (0.f, 3.f);
    const float frac = jlimit (0.f, 1.f, (lane.getBottom() - y) / lane.getHeight());
    auto& n = editPattern.notes[(size_t) i];
    switch (getLaneMode())
    {
        case LaneMode::Velocity: n.velocity = jlimit (1, 127, roundToInt (frac * 127.f)); break;
        case LaneMode::Chance: n.probability = jlimit (0, 100, roundToInt (frac * 20.f) * 5); break; // 5% steps
        case LaneMode::Repeats: n.ratchet = jlimit (1, 4, 1 + (int) (frac * 4.f)); break;
    }
}

void PianoRoll::paintStepLane (Graphics& g)
{
    const auto lane = stepLane();
    const auto& pat = shown();
    const int v0 = viewStartTick(), vLen = viewLengthTicks();

    g.setColour (Theme::laneA);
    g.fillRect (lane);
    const int steps = vLen / bw::kTicksPer16th;
    for (int s = 0; s <= steps; s += 4)
    {
        g.setColour (s % 16 == 0 ? Theme::gridBar : Theme::gridStep);
        g.drawVerticalLine ((int) tickToX (v0 + s * bw::kTicksPer16th), lane.getY(), lane.getBottom());
    }
    if (getLaneMode() == LaneMode::Repeats) // guide lines at 2, 3, 4 hits
        for (int k = 1; k < 4; ++k)
        {
            g.setColour (Theme::gridStep);
            const float y = lane.reduced (0.f, 3.f).getBottom() - lane.reduced (0.f, 3.f).getHeight() * (float) k / 4.f;
            g.drawHorizontalLine ((int) y, lane.getX(), lane.getRight());
        }

    // mode picker in the gutter: the active one is bright with a bar marker
    for (int i = 0; i < 3; ++i)
    {
        const auto row = laneModeRow (i);
        const bool on = (int) getLaneMode() == i;
        g.setColour (on ? Theme::text : Theme::faint);
        g.setFont (Theme::font (11.f, on ? Theme::Weight::Bold : Theme::Weight::SemiBold));
        g.drawText (kLaneNames[i], row.withTrimmedRight (4.f), Justification::centredRight);
        if (on)
        {
            g.setColour (Theme::accent);
            g.fillRect (row.getRight() - 1.f, row.getY() + 3.f, 2.f, row.getHeight() - 6.f);
        }
    }

    const auto f = Theme::font (11.f, Theme::Weight::SemiBold);
    for (int i = 0; i < (int) pat.notes.size(); ++i)
    {
        const auto& note = pat.notes[(size_t) i];
        if (note.startTick < v0 || note.startTick >= v0 + vLen)
            continue;
        const auto bar = laneBar (i);
        const bool hot = i == hoverIndex;
        switch (getLaneMode())
        {
            case LaneMode::Velocity:
                g.setColour ((note.accent ? Theme::noteAccent : Theme::note).brighter (hot ? 0.25f : 0.f));
                g.fillRoundedRectangle (bar, 1.5f);
                break;
            case LaneMode::Chance:
            {
                g.setColour (Theme::note.withAlpha (note.probability >= 100 ? 0.45f : 1.f).brighter (hot ? 0.25f : 0.f));
                g.fillRoundedRectangle (bar, 1.5f);
                if (note.probability < 100)
                {
                    g.setColour (Theme::text);
                    g.setFont (f);
                    g.drawText (String (note.probability) + "%", (int) bar.getX() - 2, (int) bar.getY() - 15, 40, 14,
                                Justification::centredLeft);
                }
                break;
            }
            case LaneMode::Repeats:
            {
                // one block per hit: the count reads by shape, not only height
                const float blockH = stepLane().reduced (0.f, 3.f).getHeight() / 4.f;
                for (int k = 0; k < note.ratchet; ++k)
                {
                    g.setColour (Theme::note.withAlpha (note.ratchet > 1 ? 1.f : 0.45f).brighter (hot ? 0.25f : 0.f));
                    g.fillRoundedRectangle (bar.getX(), bar.getBottom() - blockH * (float) (k + 1) + 1.f, bar.getWidth(),
                                            blockH - 2.f, 1.5f);
                }
                if (note.ratchet > 1)
                {
                    g.setColour (Theme::text);
                    g.setFont (f);
                    g.drawText (String::charToString ((juce_wchar) 0x00D7) + String (note.ratchet), (int) bar.getRight() + 2,
                                (int) bar.getY() - 1, 30, 14, Justification::centredLeft);
                }
                break;
            }
        }
    }
}

Rectangle<float> PianoRoll::drumLane() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (kGutter).withTrimmedTop (kRuler).withHeight (kDrum);
}

float PianoRoll::laneHeight() const
{
    const auto r = laneRange();
    return gridArea().getHeight() / (float) (r.hi - r.lo + 1);
}

float PianoRoll::tickToX (int tick) const
{
    const auto g = gridArea();
    return g.getX() + g.getWidth() * (float) (tick - viewStartTick()) / (float) viewLengthTicks();
}

float PianoRoll::displayX (int tick) const
{
    return tickToX (bw::swingTick (tick, proc.currentRenderParams().swing));
}

int PianoRoll::xToStep (float x) const
{
    const auto g = gridArea();
    const int steps = barsPerPage() * bw::kStepsPerBar;
    const int local = jlimit (0, steps - 1, (int) ((x - g.getX()) / g.getWidth() * (float) steps));
    return viewStartTick() / bw::kTicksPer16th + local;
}

float PianoRoll::laneToY (int lane) const
{
    return gridArea().getBottom() - (float) (lane - laneRange().lo + 1) * laneHeight();
}

int PianoRoll::yToLane (float y) const
{
    const auto r = laneRange();
    return jlimit (r.lo, r.hi, r.lo + (int) ((gridArea().getBottom() - y) / laneHeight()));
}

Rectangle<float> PianoRoll::noteRect (int i) const
{
    const auto& pat = shown();
    const int n = (int) pat.notes.size();
    const auto& note = pat.notes[(size_t) i];
    const float gate = proc.currentRenderParams().gate;

    int endTick;
    const bool hasNext = n > 1;
    const auto& next = pat.notes[(size_t) ((i + 1) % n)];
    const int nextStart = i + 1 < n ? next.startTick : pat.lengthTicks() + pat.notes[0].startTick;
    if (note.slide && hasNext && absDegree (next) == absDegree (note))
        endTick = nextStart;                               // tie: the note simply holds
    else if (note.slide && hasNext)
        endTick = nextStart;                               // glide: drawn to the next note, connector added
    else
        endTick = note.startTick + std::max (6, (int) (note.lengthTicks * gate));

    const float x0 = displayX (note.startTick);
    const float x1 = std::max (x0 + 5.f, displayX (std::min (endTick, pat.lengthTicks())));
    const float h = laneHeight();
    return { x0 + 1.f, laneToY (absDegree (note)) + 2.f, x1 - x0 - 2.f, h - 4.f };
}

int PianoRoll::hitNote (Point<float> p) const
{
    const auto& pat = shown();
    for (int i = (int) pat.notes.size() - 1; i >= 0; --i)
        if (noteRect (i).expanded (1.f, 1.f).contains (p))
            return i;
    return -1;
}

//==============================================================================
void PianoRoll::paint (Graphics& g)
{
    const auto& pat = shown();
    const auto rp = proc.currentRenderParams();
    const auto& style = bw::getStyles()[(size_t) proc.currentGenParams().style];
    const auto& scale = bw::getScales()[(size_t) rp.scale];
    const auto r = laneRange();
    const auto area = gridArea();
    const float laneH = laneHeight();
    const int v0 = viewStartTick(), vLen = viewLengthTicks();

    g.fillAll (Theme::panel);

    // ---- lanes + note names
    for (int lane = r.lo; lane <= r.hi; ++lane)
    {
        const float y = laneToY (lane);
        const bool isRoot = ((lane % 7) + 7) % 7 == 0;
        g.setColour (isRoot ? Theme::laneRoot : (lane % 2 == 0 ? Theme::laneB : Theme::laneA));
        g.fillRect (area.getX(), y, area.getWidth(), laneH);

        const int pitch = 36 + rp.key + 12 * rp.octave + proc.getTranspose() + bw::degreeToSemitones (scale, lane);
        g.setColour (isRoot ? Theme::accent : Theme::dim);
        g.setFont (Theme::font (11.f, isRoot ? Theme::Weight::Bold : Theme::Weight::Medium));
        g.drawText (bw::midiNoteName (pitch), 0, (int) y, (int) kGutter - 7, (int) laneH, Justification::centredRight);
    }

    // ---- grid + ruler
    const int steps = vLen / bw::kTicksPer16th;
    for (int s = 0; s <= steps; ++s)
    {
        const float x = tickToX (v0 + s * bw::kTicksPer16th);
        const bool bar = s % 16 == 0, beat = s % 4 == 0;
        g.setColour (bar ? Theme::gridBar : beat ? Theme::gridBeat : Theme::gridStep);
        g.drawVerticalLine ((int) x, area.getY(), area.getBottom());
        if (bar && s < steps)
        {
            g.setColour (Theme::dim);
            g.setFont (Theme::font (11.f, Theme::Weight::SemiBold));
            g.drawText (String ((v0 / bw::kTicksPerBar) + s / 16 + 1), (int) x + 4, 1, 30, (int) kRuler - 1,
                        Justification::centredLeft);
        }
    }

    // ---- drum reference lane (genre aware)
    const bool fourFloor = isFourOnFloor (style.genre);
    const auto drum = drumLane();
    g.setColour (Theme::dim);
    g.setFont (Theme::font (11.f, Theme::Weight::Bold));
    g.drawText (fourFloor ? "KICK" : "DRUMS", 0, (int) drum.getY(), (int) kGutter - 7, (int) drum.getHeight(),
                Justification::centredRight);
    const float cw = area.getWidth() / (float) steps;
    for (int s = 0; s < steps; ++s)
    {
        const int stepInBar = s % 16;
        const auto cell = Rectangle<float> (tickToX (v0 + s * bw::kTicksPer16th) + 2.f, drum.getY() + 4.f, cw - 4.f,
                                            drum.getHeight() - 8.f);
        const bool kick = fourFloor ? stepInBar % 4 == 0 : (stepInBar == 0 || stepInBar == 10);
        const bool snare = ! fourFloor && stepInBar == 8;
        if (kick)
        {
            g.setColour (Theme::kick);
            g.fillRoundedRectangle (cell, 2.f);
        }
        else if (snare) // distinct from kick and from the octave outline: short, light, filled
        {
            g.setColour (Theme::dim);
            g.fillRoundedRectangle (cell.withSizeKeepingCentre (cell.getWidth(), 4.f), 2.f);
        }
    }

    // ---- notes
    const int n = (int) pat.notes.size();
    const bool kickClashMatters = style.avoidKick && proc.currentGenParams().avoidKick;
    for (int i = 0; i < n; ++i)
    {
        const auto& note = pat.notes[(size_t) i];
        if (note.startTick < v0 - bw::kTicksPerBar || note.startTick >= v0 + vLen)
            continue;
        const auto rect = noteRect (i);
        const float velAlpha = 0.6f + 0.4f * (float) note.velocity / 127.f;
        auto col = (note.accent ? Theme::noteAccent : Theme::note).withMultipliedAlpha (velAlpha);
        if (i == hoverIndex || (dragging && i == dragIndex))
            col = col.brighter (0.25f);
        if (note.probability < 100) // fainter, with a dashed edge (shape, not colour alone)
            col = col.withMultipliedAlpha (0.35f + 0.5f * (float) note.probability / 100.f);
        g.setColour (col);
        g.fillRoundedRectangle (rect, 3.f);
        if (note.probability < 100)
        {
            Path outline, dashed;
            outline.addRoundedRectangle (rect.reduced (0.5f), 3.f);
            const float dash[] { 3.f, 2.f };
            PathStrokeType (1.f).createDashedStroke (dashed, outline, dash, 2);
            g.setColour (Theme::text.withAlpha (0.8f));
            g.fillPath (dashed);
        }
        if (note.ratchet > 1) // split marks where the repeats fall
        {
            const int span = std::min (note.lengthTicks, 2 * bw::kTicksPer16th);
            const int hitLen = std::max (3, span / note.ratchet);
            g.setColour (Theme::ground);
            for (int k = 1; k < note.ratchet; ++k)
            {
                const float x = displayX (note.startTick + k * hitLen);
                if (x > rect.getX() + 2.f && x < rect.getRight() - 1.f)
                    g.fillRect (x - 1.f, rect.getY() + 1.f, 2.f, rect.getHeight() - 2.f);
            }
        }

        if (note.accent) // shape marker, not colour alone
        {
            const float t = jlimit (3.f, 7.f, std::min (rect.getWidth(), rect.getHeight()) * 0.35f);
            Path tri;
            tri.addTriangle (rect.getRight() - t, rect.getY(), rect.getRight(), rect.getY(), rect.getRight(), rect.getY() + t);
            g.setColour (Theme::ground);
            g.fillPath (tri);
        }
        if (note.octave != 0)
        {
            g.setColour (Theme::text);
            g.drawRoundedRectangle (rect.expanded (1.f), 3.5f, 1.5f);
        }
        if (kickClashMatters && note.startTick % bw::kTicksPerBeat == 0)
        {
            g.setColour (Theme::error);
            g.fillEllipse (rect.getX() + 2.f, rect.getY() - 6.f, 5.f, 5.f);
        }

        if (note.slide && n > 1)
        {
            const auto& next = pat.notes[(size_t) ((i + 1) % n)];
            if (absDegree (next) != absDegree (note)) // glides only; ties are drawn as the held note itself
            {
                const float nx = i + 1 < n ? displayX (next.startTick) + 2.f : area.getRight();
                const float ny = laneToY (absDegree (next)) + laneH * 0.5f;
                g.setColour (Theme::slide);
                g.drawLine (rect.getRight() - 2.f, rect.getCentreY(), nx, ny, 2.f);
            }
        }
    }

    paintStepLane (g);

    // ---- playhead
    const double ph = proc.getPlayheadTick();
    if (ph >= v0 && ph < v0 + vLen)
    {
        const float x = tickToX ((int) ph);
        g.setColour (Theme::playhead);
        g.fillRect (x - 0.75f, drum.getY(), 1.5f, area.getBottom() - drum.getY());
        g.fillRect (x - 0.75f, stepLane().getY(), 1.5f, stepLane().getHeight());
    }

    g.setColour (Theme::line);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), Theme::radius, 1.f);
}

//==============================================================================
void PianoRoll::commit (bw::Pattern p)
{
    bw::fitLengths (p, proc.currentGenParams().style);
    proc.setPatternFromEdit (p);
}

void PianoRoll::showNoteMenu (int idx)
{
    const auto& note = proc.getPattern().notes[(size_t) idx];
    PopupMenu m;
    m.addSectionHeader ("Note");
    m.addItem (1, "Slide into next note", true, note.slide);
    m.addItem (2, "Octave jump (Shift-click)", true, note.octave != 0);
    m.addItem (3, "Accent (Alt-click)", true, note.accent);
    PopupMenu chance, repeats;
    for (int v : { 100, 75, 50, 25 })
        chance.addItem (100 + v, String (v) + "%", true, note.probability == v);
    for (int v = 1; v <= 4; ++v)
        repeats.addItem (200 + v, v == 1 ? String ("Off") : String::charToString ((juce_wchar) 0x00D7) + String (v), true, note.ratchet == v);
    m.addSubMenu ("Chance", chance);
    m.addSubMenu ("Repeats", repeats);
    m.addSeparator();
    m.addItem (4, "Delete (double-click)", proc.getPattern().notes.size() > 1);

    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                     [this, idx] (int result) {
                         auto pat = proc.getPattern();
                         if (result == 0 || idx >= (int) pat.notes.size())
                             return;
                         auto& nt = pat.notes[(size_t) idx];
                         if (result > 100 && result <= 200) { nt.probability = result - 100; commit (pat); return; }
                         if (result > 200 && result <= 204) { nt.ratchet = result - 200; commit (pat); return; }
                         switch (result)
                         {
                             case 1: nt.slide = ! nt.slide; break;
                             case 2: nt.octave = nt.octave != 0 ? 0 : 1; break;
                             case 3: nt.accent = ! nt.accent; nt.velocity = nt.accent ? 120 : 100; break;
                             case 4: pat.notes.erase (pat.notes.begin() + idx); break;
                             default: return;
                         }
                         commit (pat);
                     });
}

void PianoRoll::mouseMove (const MouseEvent& e)
{
    for (int i = 0; i < 3; ++i)
        if (laneModeRow (i).contains (e.position))
        {
            setTooltip (kLaneTips[i]);
            setMouseCursor (MouseCursor::PointingHandCursor);
            return;
        }
    if (stepLane().contains (e.position))
    {
        setTooltip (String (kLaneTips[(int) getLaneMode()]) + ". Click or drag across the bars to set them");
        const int h = laneNoteAt (e.position.x);
        setMouseCursor (h >= 0 ? MouseCursor::UpDownResizeCursor : MouseCursor::NormalCursor);
        if (h != hoverIndex)
        {
            hoverIndex = h;
            repaint();
        }
        return;
    }
    setTooltip ("Click to add a note, drag to move it, right-click a note for slide / octave / accent / delete");
    const int h = hitNote (e.position);
    if (h != hoverIndex)
    {
        hoverIndex = h;
        setMouseCursor (h >= 0 ? MouseCursor::DraggingHandCursor : MouseCursor::NormalCursor);
        repaint();
    }
}

void PianoRoll::mouseExit (const MouseEvent&)
{
    hoverIndex = -1;
    repaint();
}

void PianoRoll::mouseDown (const MouseEvent& e)
{
    pendingAdd = false;
    for (int i = 0; i < 3; ++i)
        if (laneModeRow (i).contains (e.position))
        {
            proc.setLaneMode (i); // remembered with the project
            repaint();
            return;
        }
    if (stepLane().contains (e.position) && ! e.mods.isPopupMenu())
    {
        editPattern = proc.getPattern();
        laneDragging = true;
        setLaneValue (laneNoteAt (e.position.x), e.position.y);
        repaint();
        return;
    }
    if (! gridArea().contains (e.position))
        return;
    // (step lane handled above)
    const int idx = hitNote (e.position);

    if (idx >= 0)
    {
        auto pat = proc.getPattern();
        auto& note = pat.notes[(size_t) idx];
        if (e.mods.isPopupMenu())
        {
            showNoteMenu (idx);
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
        return;
    }

    if (! e.mods.isPopupMenu())
        pendingAdd = true; // added on a clean click-up, so a drag across empty space does nothing
}

void PianoRoll::mouseDrag (const MouseEvent& e)
{
    if (laneDragging)
    {
        setLaneValue (laneNoteAt (e.position.x), e.position.y); // paint across bars
        repaint();
        return;
    }
    if (pendingAdd && e.getDistanceFromDragStart() > 4)
        pendingAdd = false;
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

void PianoRoll::mouseUp (const MouseEvent& e)
{
    if (laneDragging)
    {
        laneDragging = false;
        if (! (editPattern == proc.getPattern()))
            commit (editPattern);
        repaint();
        return;
    }
    if (pendingAdd)
    {
        pendingAdd = false;
        auto pat = proc.getPattern();
        bw::Note nn;
        nn.startTick = xToStep (e.position.x) * bw::kTicksPer16th;
        nn.degree = yToLane (e.position.y);
        nn.lengthTicks = bw::kTicksPer16th * 2;
        nn.velocity = 100;
        pat.notes.push_back (nn);
        commit (pat);
        return;
    }
    if (! dragging)
        return;
    dragging = false;
    if (! (editPattern == proc.getPattern()))
        commit (editPattern);
    dragIndex = -1;
    repaint();
}

void PianoRoll::mouseDoubleClick (const MouseEvent& e)
{
    dragging = false;
    pendingAdd = false;
    const int idx = hitNote (e.position);
    if (idx < 0)
        return;
    auto pat = proc.getPattern();
    if (pat.notes.size() <= 1)
        return;
    pat.notes.erase (pat.notes.begin() + idx);
    hoverIndex = -1;
    commit (pat);
}
