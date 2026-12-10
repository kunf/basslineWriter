#pragma once

#include "../PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** Scale-locked piano roll: rows are scale degrees, so every edit stays in key.

    click empty cell     add a note
    drag note            move it (time / pitch)
    double-click note    delete
    right-click note     toggle slide (glide into the next note)
    shift-click note     toggle octave jump
    alt-click note       toggle accent
*/
class PianoRoll : public juce::Component, private juce::Timer
{
public:
    explicit PianoRoll (BasslineProcessor& p);
    ~PianoRoll() override { stopTimer(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    const bw::Pattern& shown() const { return dragging ? editPattern : proc.getPattern(); }

    struct Range { int lo, hi; };
    Range laneRange() const;
    juce::Rectangle<float> gridArea() const;
    float tickToX (int tick) const;
    int xToStep (float x) const;
    int yToLane (float y) const;
    float laneToY (int lane) const;
    int hitNote (juce::Point<float> p) const;
    void commit (bw::Pattern p);

    BasslineProcessor& proc;
    bool dragging = false;
    int dragIndex = -1;
    int dragStartLane = 0, dragStartStep = 0;
    int origDegree = 0, origOctave = 0, origTick = 0;
    Range frozenRange { 0, 0 };
    bw::Pattern editPattern;

    int lastVersion = -1;
    double lastPlayhead = -2.0;
    juce::String lastRenderSig;
};
