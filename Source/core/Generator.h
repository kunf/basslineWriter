#pragma once

#include "Pattern.h"
#include "Styles.h"
#include "Theory.h"

#include <cstdint>
#include <vector>

namespace bw
{
/** Small deterministic PRNG (splitmix64): identical results on every
    platform and compiler, so a seed always reproduces the same bassline. */
class Rng
{
public:
    explicit Rng (uint64_t seed) : state (seed ^ 0x9E3779B97F4A7C15ull) {}

    uint64_t next()
    {
        uint64_t z = (state += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }

    float uniform() { return (float) ((next() >> 40) * (1.0 / 16777216.0)); } // [0,1)
    bool chance (float p) { return uniform() < p; }
    int range (int lo, int hiInclusive) { return lo + (int) (next() % (uint64_t) (hiInclusive - lo + 1)); }
    float bipolar() { return uniform() * 2.f - 1.f; }

private:
    uint64_t state;
};

struct GenParams
{
    int style = 0;
    int bars = 2;            // 1, 2, 4, 8
    int progression = 0;     // index into getProgressions()
    float density = 0.6f;    // 0..1  how many optional notes appear
    float complexity = 0.4f; // 0..1  pitch variety / departure from the style template
    float octaveJumps = 0.3f;
    float slides = 0.3f;
    float humanize = 0.2f;   // velocity variation
    bool avoidKick = true;   // only honoured by styles that want it
    bool lockRhythm = false;
    bool lockPitch = false;
    uint64_t seed = 1;
};

struct RenderParams
{
    int key = 0;          // 0 = C ... 11 = B
    int scale = 0;        // index into getScales()
    int octave = 0;       // -2..+2 relative to the C1 (MIDI 36) register
    int transpose = 0;    // semitones, e.g. from MIDI key-follow
    float swing = 0.5f;   // 0.5 straight .. 0.75
    float gate = 0.85f;   // 0.1..1 note length multiplier
};

/** Builds a new pattern. If `previous` is given and a lock is on, the locked
    aspect (rhythm or pitch sequence) is carried over from it. */
Pattern generate (const GenParams& params, const Pattern* previous = nullptr);

/** Small, musical variations of an existing pattern (amount 0..1). Honours
    lockRhythm / lockPitch from params. */
Pattern mutate (const Pattern& source, const GenParams& params, float amount, uint64_t seed);

/** Resolves degrees into MIDI pitches, applies swing, gate and slides. */
std::vector<RenderedNote> render (const Pattern& pattern, const RenderParams& params);

/** For MIDI export: turns each chain of slides into one held note plus pitch-bend
    ramps (range in semitones, matching the synth's bend range), so slides play on
    any synth. Slides wider than the range stay as plain notes. */
std::vector<RenderedNote> slidesToPitchBend (const std::vector<RenderedNote>& notes, int bendRange,
                                             std::vector<BendPoint>& bends);

/** Sorts the notes and recomputes their natural lengths for the style
    (call after editing notes by hand). */
void fitLengths (Pattern& pattern, int styleIndex);

/** Applies 16th-note swing to a tick position. */
int swingTick (int tick, float swing);

} // namespace bw
