#pragma once

#include "../PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** Scale-locked piano roll: rows are scale degrees, so every edit stays in key.

    click empty cell     add a note
    drag note            move it (time / pitch)
    double-click note    delete
    right-click note     menu: slide, octave, accent, delete
    shift-click note     toggle octave jump      alt-click note   toggle accent

    A drum reference lane (genre aware) runs above the notes; notes that land on a
    kick in kick-avoiding styles are marked. Long patterns are shown 4 bars per page.

    The step lane under the notes edits one per-note value at a time, chosen in its
    gutter: VELOCITY, CHANCE (probability per loop pass) or REPEATS (ratchets 1-4).
    Click or drag across the bars to set them.
*/
class PianoRoll : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit PianoRoll (BasslineProcessor& p);
    ~PianoRoll() override { stopTimer(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    int getNumPages() const;
    int getPage() const { return juce::jmin (page, getNumPages() - 1); }
    void setPage (int p);
    int barsPerPage() const;
    std::function<void()> onPageChange;

    enum class LaneMode { Velocity, Chance, Repeats };
    LaneMode getLaneMode() const { return (LaneMode) proc.getLaneMode(); }

private:
    void timerCallback() override;
    const bw::Pattern& shown() const { return dragging || laneDragging ? editPattern : proc.getPattern(); }

    struct Range { int lo, hi; };
    Range laneRange() const;
    juce::Rectangle<float> gridArea() const;
    juce::Rectangle<float> drumLane() const;
    juce::Rectangle<float> stepLane() const;
    juce::Rectangle<float> laneModeRow (int i) const;
    juce::Rectangle<float> laneBar (int index) const;
    int laneNoteAt (float x) const;
    void setLaneValue (int index, float y);
    void paintStepLane (juce::Graphics& g);
    int viewStartTick() const;
    int viewLengthTicks() const;
    float tickToX (int tick) const;          // tick in pattern time, unswung
    float displayX (int tick) const;         // swung, as heard
    int xToStep (float x) const;             // absolute step in the pattern
    int yToLane (float y) const;
    float laneToY (int lane) const;
    float laneHeight() const;
    int hitNote (juce::Point<float> p) const;
    juce::Rectangle<float> noteRect (int index) const;
    void commit (bw::Pattern p);
    void showNoteMenu (int index);

    BasslineProcessor& proc;
    bool dragging = false, pendingAdd = false;
    int dragIndex = -1, hoverIndex = -1;
    int dragStartLane = 0, dragStartStep = 0;
    int origDegree = 0, origOctave = 0, origTick = 0;
    Range frozenRange { 0, 0 };
    bw::Pattern editPattern;
    int page = 0;
    bool laneDragging = false;

    int lastVersion = -1;
    double lastPlayhead = -2.0;
    juce::String lastRenderSig;
};
