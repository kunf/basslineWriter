#pragma once

#include <array>
#include <string>
#include <vector>

namespace bw
{
/** Every scale is expressed with 7 slots (one per diatonic degree) so that
    patterns stored as degrees survive switching between, e.g., natural minor
    and minor pentatonic. Pentatonic scales simply repeat a neighbour tone. */
struct Scale
{
    const char* name;
    std::array<int, 7> semis;
};

const std::vector<Scale>& getScales();
int findScale (const std::string& name); // -1 if not found

const std::array<const char*, 12>& getKeyNames();

/** Converts a diatonic degree (any integer) to semitones above the root. */
int degreeToSemitones (const Scale& scale, int degree);

/** Ableton naming convention: MIDI 60 = C3. */
std::string midiNoteName (int midiNote);

} // namespace bw
