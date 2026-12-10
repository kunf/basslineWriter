#pragma once

#include <cstdint>
#include <vector>

namespace bw
{
// Time base: 96 ticks per quarter note.
//   16th note       = 24 ticks
//   16th triplet    = 16 ticks
//   32nd note       = 12 ticks
constexpr int kTicksPerBeat = 96;
constexpr int kTicksPer16th = 24;
constexpr int kTicksPerBar = kTicksPerBeat * 4;
constexpr int kStepsPerBar = 16;

/** A note stored in *scale-relative* form so that key / scale / octave can be
    changed after generation without losing the melodic contour. */
struct Note
{
    int startTick = 0;     // position inside the pattern (unswung)
    int lengthTicks = 24;  // "natural" duration before the gate control is applied
    int degree = 0;        // diatonic degree relative to the key root (0 = root, 4 = fifth, 7 = octave, -3 = fifth below ...)
    int octave = 0;        // extra octave shift (octave jumps)
    int velocity = 100;    // 1..127
    bool slide = false;    // glide INTO the next note (note overlaps the following one)
    bool accent = false;
    int probability = 100; // 0..100: chance the note plays on each pass of the loop
    int ratchet = 1;       // 1..4: the note is played as this many quick repeats (see render())
};

struct Pattern
{
    int bars = 2;
    std::vector<Note> notes; // kept sorted by startTick

    int lengthTicks() const { return bars * kTicksPerBar; }
    void sort();
    bool operator== (const Pattern& other) const;
};

/** A concrete, playable note (MIDI pitch, swung timing). */
struct RenderedNote
{
    int startTick = 0;
    int lengthTicks = 0;
    int pitch = 36;
    int velocity = 100;
    bool slide = false;
    int probability = 100; // rolled once per loop pass by the player
    int source = 0;        // index of the pattern note this came from (ratchet hits share it)
};

/** A pitch-bend point for MIDI export (-8192..8191, 0 = centre). */
struct BendPoint
{
    int tick = 0;
    int value = 0;
};

} // namespace bw
