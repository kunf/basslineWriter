#pragma once

#include <string>
#include <utility>
#include <vector>

namespace bw
{
/** One bar of rhythm on a 16-step grid (step 0 = downbeat, kicks on 0/4/8/12).

    rhythm:  'X' accented hit   'x' hit   'o' optional hit (density controlled)
             '-' hold previous note   '.' rest
    pitch:   per-step pitch hint for hits:
             'R' root  '2' 2nd  '3' 3rd  '4' 4th  '5' 5th  '6' 6th  '7' 7th  'O' octave
             'L' fifth below  'l' seventh below   '?' / ' ' / '.' = let the generator choose
    slide:   '~' at a hit = glide from this note into the next one. May be empty.
*/
struct BarTemplate
{
    std::string rhythm;
    std::string pitch;
    std::string slide;
};

enum class Genre { TechHouse, House, Acid, Trap, Drill, Phonk };

struct Style
{
    std::string name;
    Genre genre;
    int bpmLow, bpmHigh;
    std::vector<BarTemplate> templates; // [0] = main groove, others = variations / fills

    // Weighted scale degrees used when the generator picks pitches itself.
    std::vector<std::pair<int, float>> degreeWeights;

    std::string defaultScale;
    float defaultSwing;      // 0.5 = straight, 0.66 = triplet
    bool avoidKick;          // remove hits on 0/4/8/12 (sidechain-friendly house bass)
    bool longNotes;          // 808 style: notes sustain until the next hit
    float noteSteps;         // natural length in 16ths for short-note styles
    float slideProb;         // style's tendency to add glides
    float octaveProb;        // style's tendency to jump octaves
    float accentProb;
    float rollProb;          // trap triplet rolls / ratchets
    float ghostProb;         // extra short notes on empty steps at high density
    int defaultSound;        // index into synth sound presets
};

const std::vector<Style>& getStyles();

/** Bar-by-bar chord root movement (diatonic degree offsets). */
struct Progression
{
    std::string name;
    std::vector<int> roots;
};

const std::vector<Progression>& getProgressions();

/** Pitch-hint character to diatonic degree. Returns false for "choose". */
bool hintToDegree (char c, int& degreeOut);

} // namespace bw
