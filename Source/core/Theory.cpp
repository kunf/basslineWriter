#include "Theory.h"

namespace bw
{
const std::vector<Scale>& getScales()
{
    static const std::vector<Scale> scales {
        { "Minor (Aeolian)",    { 0, 2, 3, 5, 7, 8, 10 } },
        { "Dorian",             { 0, 2, 3, 5, 7, 9, 10 } },
        { "Phrygian",           { 0, 1, 3, 5, 7, 8, 10 } },
        { "Harmonic Minor",     { 0, 2, 3, 5, 7, 8, 11 } },
        { "Minor Pentatonic",   { 0, 3, 3, 5, 7, 10, 10 } },
        { "Major (Ionian)",     { 0, 2, 4, 5, 7, 9, 11 } },
        { "Mixolydian",         { 0, 2, 4, 5, 7, 9, 10 } },
        { "Phrygian Dominant",  { 0, 1, 4, 5, 7, 8, 10 } },
        { "Major Pentatonic",   { 0, 2, 4, 4, 7, 9, 9 } },
        { "Blues Minor",        { 0, 3, 5, 6, 7, 10, 10 } },
    };
    return scales;
}

int findScale (const std::string& name)
{
    const auto& s = getScales();
    for (size_t i = 0; i < s.size(); ++i)
        if (name == s[i].name)
            return (int) i;
    return -1;
}

const std::array<const char*, 12>& getKeyNames()
{
    static const std::array<const char*, 12> names { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return names;
}

int degreeToSemitones (const Scale& scale, int degree)
{
    int octave = degree >= 0 ? degree / 7 : -((-degree + 6) / 7);
    int idx = degree - octave * 7;
    return scale.semis[(size_t) idx] + 12 * octave;
}

std::string midiNoteName (int midiNote)
{
    int octave = midiNote / 12 - 2; // Ableton: 60 = C3
    return std::string (getKeyNames()[(size_t) (midiNote % 12)]) + std::to_string (octave);
}

} // namespace bw
