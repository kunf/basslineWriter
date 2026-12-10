// Command-line bassline generator: handy for auditioning the algorithm without a DAW.
//   bassgen --list
//   bassgen --style 0 --key 9 --bars 4 --seed 7 --out bass.mid
#include "../Source/core/Generator.h"
#include "../Source/core/MidiWriter.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

using namespace bw;

int main (int argc, char** argv)
{
    GenParams p;
    RenderParams rp;
    std::string out = "bassline.mid";
    double bpm = 0;
    bool scaleGiven = false, swingGiven = false;

    for (int i = 1; i < argc; ++i)
    {
        auto is = [&] (const char* a) { return std::strcmp (argv[i], a) == 0 && i + 1 < argc; };
        if (std::strcmp (argv[i], "--list") == 0)
        {
            for (size_t s = 0; s < getStyles().size(); ++s)
                std::printf ("%2zu  %s\n", s, getStyles()[s].name.c_str());
            return 0;
        }
        if (is ("--style")) p.style = std::atoi (argv[++i]);
        else if (is ("--key")) rp.key = std::atoi (argv[++i]);
        else if (is ("--scale")) { rp.scale = std::atoi (argv[++i]); scaleGiven = true; }
        else if (is ("--bars")) p.bars = std::atoi (argv[++i]);
        else if (is ("--seed")) p.seed = (uint64_t) std::strtoull (argv[++i], nullptr, 10);
        else if (is ("--density")) p.density = (float) std::atof (argv[++i]);
        else if (is ("--complexity")) p.complexity = (float) std::atof (argv[++i]);
        else if (is ("--slides")) p.slides = (float) std::atof (argv[++i]);
        else if (is ("--prog")) p.progression = std::atoi (argv[++i]);
        else if (is ("--swing")) { rp.swing = (float) std::atof (argv[++i]); swingGiven = true; }
        else if (is ("--bpm")) bpm = std::atof (argv[++i]);
        else if (is ("--out")) out = argv[++i];
    }

    const auto& style = getStyles()[(size_t) p.style];
    if (! scaleGiven) rp.scale = findScale (style.defaultScale);
    if (! swingGiven) rp.swing = style.defaultSwing;
    if (bpm <= 0) bpm = (style.bpmLow + style.bpmHigh) / 2.0;

    const auto pat = generate (p);
    const auto notes = render (pat, rp);
    for (const auto& n : notes)
        std::printf ("bar %d step %5.2f  %-4s len %3d vel %3d%s\n", n.startTick / kTicksPerBar + 1,
                     (n.startTick % kTicksPerBar) / (double) kTicksPer16th + 1, midiNoteName (n.pitch).c_str(),
                     n.lengthTicks, n.velocity, n.slide ? "  ~slide" : "");

    const auto bytes = writeMidiFile (notes, pat.lengthTicks(), bpm, style.name);
    std::ofstream (out, std::ios::binary).write ((const char*) bytes.data(), (std::streamsize) bytes.size());
    std::printf ("wrote %s (%s, %.0f BPM)\n", out.c_str(), style.name.c_str(), bpm);
    return 0;
}
