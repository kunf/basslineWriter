// Plain C++ unit tests for the bassline core (no framework needed).
#include "../Source/core/Generator.h"
#include "../Source/core/MidiWriter.h"

#include <cstdio>
#include <set>
#include <string>

static int failures = 0;
static int checks = 0;
#define CHECK(cond)                                                                \
    do                                                                             \
    {                                                                              \
        ++checks;                                                                  \
        if (! (cond))                                                              \
        {                                                                          \
            ++failures;                                                            \
            std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);          \
        }                                                                          \
    } while (0)

using namespace bw;

static void testTemplates()
{
    for (const auto& s : getStyles())
    {
        CHECK (! s.templates.empty());
        for (const auto& t : s.templates)
        {
            if (t.rhythm.size() != 16 || t.pitch.size() != 16 || ! (t.slide.empty() || t.slide.size() == 16))
                std::printf ("  bad template in '%s': '%s'\n", s.name.c_str(), t.rhythm.c_str());
            CHECK (t.rhythm.size() == 16);
            CHECK (t.pitch.size() == 16);
            CHECK (t.slide.empty() || t.slide.size() == 16);
        }
        CHECK (findScale (s.defaultScale) >= 0);
    }
}

static void testTheory()
{
    const auto& minor = getScales()[0];
    CHECK (degreeToSemitones (minor, 0) == 0);
    CHECK (degreeToSemitones (minor, 4) == 7);
    CHECK (degreeToSemitones (minor, 7) == 12);
    CHECK (degreeToSemitones (minor, -1) == -2);  // b7 below
    CHECK (degreeToSemitones (minor, -3) == -5);  // 5th below
    CHECK (degreeToSemitones (minor, 14) == 24);
    CHECK (midiNoteName (60) == "C3");
    CHECK (midiNoteName (36) == "C1");
}

static void testSwing()
{
    CHECK (swingTick (24, 0.5f) == 24);
    CHECK (swingTick (0, 0.66f) == 0);
    CHECK (swingTick (48, 0.66f) == 48);
    CHECK (swingTick (24, 0.66f) > 30);
    CHECK (swingTick (72, 0.56f) > 72);
}

static void testGenerateAllStyles()
{
    const int nStyles = (int) getStyles().size();
    for (int st = 0; st < nStyles; ++st)
    {
        for (int bars : { 1, 2, 4, 8 })
        {
            for (uint64_t seed = 1; seed <= 25; ++seed)
            {
                GenParams p;
                p.style = st;
                p.bars = bars;
                p.seed = seed;
                p.density = (float) (seed % 5) / 4.f;
                p.complexity = (float) (seed % 3) / 2.f;
                p.progression = (int) (seed % getProgressions().size());
                const auto pat = generate (p);

                CHECK (pat.bars == bars);
                CHECK (! pat.notes.empty());
                int prev = -1;
                for (const auto& n : pat.notes)
                {
                    CHECK (n.startTick >= 0 && n.startTick < pat.lengthTicks());
                    CHECK (n.startTick >= prev);
                    CHECK (n.lengthTicks >= 6);
                    CHECK (n.velocity >= 1 && n.velocity <= 127);
                    prev = n.startTick;
                    if (getStyles()[(size_t) st].avoidKick && p.avoidKick)
                        CHECK (n.startTick % kTicksPerBeat != 0);
                }

                RenderParams rp;
                rp.key = (int) (seed % 12);
                rp.scale = (int) (seed % getScales().size());
                rp.swing = 0.56f;
                const auto r = render (pat, rp);
                CHECK (r.size() == pat.notes.size());
                for (const auto& rn : r)
                {
                    CHECK (rn.pitch >= 0 && rn.pitch <= 127);
                    CHECK (rn.lengthTicks > 0);
                    // pitch must belong to the scale
                    const auto& sc = getScales()[(size_t) rp.scale];
                    const int pc = ((rn.pitch - rp.key) % 12 + 12) % 12;
                    bool inScale = false;
                    for (int s : sc.semis)
                        inScale |= (s % 12) == pc;
                    CHECK (inScale);
                }
            }
        }
    }
}

static void testDeterminismAndVariety()
{
    GenParams p;
    p.style = 2;
    p.bars = 4;
    p.seed = 42;
    CHECK (generate (p) == generate (p));

    std::set<std::string> distinct;
    for (uint64_t s = 1; s <= 30; ++s)
    {
        p.seed = s;
        const auto pat = generate (p);
        std::string sig;
        for (const auto& n : pat.notes)
            sig += std::to_string (n.startTick) + ":" + std::to_string (n.degree + 7 * n.octave) + ",";
        distinct.insert (sig);
    }
    CHECK (distinct.size() >= 15);
}

static void testLocks()
{
    GenParams p;
    p.style = 1;
    p.bars = 2;
    p.seed = 3;
    p.complexity = 1.f;
    const auto a = generate (p);

    p.seed = 99;
    p.lockRhythm = true;
    const auto b = generate (p, &a);
    CHECK (a.notes.size() == b.notes.size());
    for (size_t i = 0; i < a.notes.size() && i < b.notes.size(); ++i)
        CHECK (a.notes[i].startTick == b.notes[i].startTick);

    p.lockRhythm = false;
    p.lockPitch = true;
    p.style = 7; // trap: different rhythm entirely
    const auto c = generate (p, &a);
    for (size_t i = 0; i < c.notes.size(); ++i)
        CHECK (c.notes[i].degree == a.notes[i % a.notes.size()].degree);

    // mutation with both locks keeps all timing and pitches
    p.lockRhythm = true;
    const auto d = mutate (a, p, 1.f, 5);
    CHECK (d.notes.size() == a.notes.size());
    for (size_t i = 0; i < a.notes.size() && i < d.notes.size(); ++i)
    {
        CHECK (d.notes[i].startTick == a.notes[i].startTick);
        CHECK (d.notes[i].degree == a.notes[i].degree);
    }
}

static void testMutate()
{
    GenParams p;
    p.style = 2;
    p.bars = 2;
    p.seed = 11;
    const auto a = generate (p);
    int changed = 0;
    for (uint64_t s = 1; s <= 20; ++s)
        changed += mutate (a, p, 0.5f, s) == a ? 0 : 1;
    CHECK (changed >= 15);
}

static void testMidiFile()
{
    GenParams p;
    p.style = 7;
    p.bars = 2;
    const auto pat = generate (p);
    const auto bytes = writeMidiFile (render (pat, {}), pat.lengthTicks(), 140.0, "test");
    CHECK (bytes.size() > 30);
    CHECK (bytes[0] == 'M' && bytes[1] == 'T' && bytes[2] == 'h' && bytes[3] == 'd');
    CHECK (bytes[13] == 96);
    CHECK (bytes[bytes.size() - 3] == 0xFF && bytes[bytes.size() - 2] == 0x2F);
}

int main()
{
    testTemplates();
    testTheory();
    testSwing();
    testGenerateAllStyles();
    testDeterminismAndVariety();
    testLocks();
    testMutate();
    testMidiFile();
    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
