#include "Generator.h"

#include <algorithm>
#include <cmath>

namespace bw
{
//==============================================================================
void Pattern::sort()
{
    std::stable_sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.startTick < b.startTick; });
}

bool Pattern::operator== (const Pattern& o) const
{
    if (bars != o.bars || notes.size() != o.notes.size())
        return false;
    for (size_t i = 0; i < notes.size(); ++i)
    {
        const auto& a = notes[i];
        const auto& b = o.notes[i];
        if (a.startTick != b.startTick || a.lengthTicks != b.lengthTicks || a.degree != b.degree || a.octave != b.octave
            || a.velocity != b.velocity || a.slide != b.slide || a.accent != b.accent
            || a.probability != b.probability || a.ratchet != b.ratchet)
            return false;
    }
    return true;
}

//==============================================================================
namespace
{
    const Style& styleFor (const GenParams& p)
    {
        const auto& styles = getStyles();
        return styles[(size_t) std::clamp (p.style, 0, (int) styles.size() - 1)];
    }

    int chordRootForBar (const GenParams& p, int bar)
    {
        const auto& progs = getProgressions();
        const auto& roots = progs[(size_t) std::clamp (p.progression, 0, (int) progs.size() - 1)].roots;
        const int n = (int) roots.size();
        const int idx = p.bars >= n ? (bar * n / std::max (1, p.bars)) : (bar % n);
        return roots[(size_t) idx];
    }

    int pickDegree (const Style& s, float complexity, Rng& rng)
    {
        float total = 0.f;
        float w[16] {};
        const size_t n = std::min<size_t> (s.degreeWeights.size(), 16);
        for (size_t i = 0; i < n; ++i)
        {
            const auto& [deg, wt] = s.degreeWeights[i];
            w[i] = deg == 0 ? wt * (1.f + (1.f - complexity) * 2.f)
                            : wt * (0.25f + complexity * 1.25f);
            total += w[i];
        }
        float r = rng.uniform() * total;
        for (size_t i = 0; i < n; ++i)
        {
            if (r < w[i])
                return s.degreeWeights[i].first;
            r -= w[i];
        }
        return 0;
    }

    bool isKickStep (int tick) { return tick % kTicksPerBeat == 0; }

    void applyOctaveJump (Note& n, const GenParams& p, const Style& s, Rng& rng)
    {
        if (rng.chance (p.octaveJumps * s.octaveProb * 1.6f))
            n.octave = n.degree >= 7 ? -1 : 1;
    }

    /** Builds one bar (ticks relative to the bar start) from a template. */
    std::vector<Note> buildBar (const Style& s, const BarTemplate& t, const GenParams& p, Rng& rng)
    {
        std::vector<Note> out;
        for (int i = 0; i < kStepsPerBar && i < (int) t.rhythm.size(); ++i)
        {
            const char c = t.rhythm[(size_t) i];
            bool hit = false, accent = false, ghost = false;

            if (c == 'x' || c == 'X')
            {
                hit = p.density >= 0.2f || rng.chance (0.5f + p.density * 2.5f);
                accent = c == 'X';
            }
            else if (c == 'o')
            {
                hit = rng.chance (p.density * 0.95f);
            }
            else if (c == '.')
            {
                hit = rng.chance (s.ghostProb * std::max (0.f, p.density - 0.55f) * 2.2f);
                ghost = hit;
            }

            if (! hit)
                continue;
            if (p.avoidKick && s.avoidKick && i % 4 == 0)
                continue;

            int hold = 0;
            for (int j = i + 1; j < kStepsPerBar && j < (int) t.rhythm.size() && t.rhythm[(size_t) j] == '-'; ++j)
                ++hold;

            Note n;
            n.startTick = i * kTicksPer16th;
            n.lengthTicks = (1 + hold) * kTicksPer16th;
            n.accent = accent || (! ghost && rng.chance (s.accentProb * 0.4f));

            int deg = 0;
            const bool hinted = i < (int) t.pitch.size() && hintToDegree (t.pitch[(size_t) i], deg);
            const float keepHint = 1.f - 0.75f * p.complexity;
            if (ghost)
                deg = rng.chance (0.6f) ? 0 : 7;
            else if (! hinted || ! rng.chance (keepHint))
                deg = (out.empty() && rng.chance (0.75f)) ? 0 : pickDegree (s, p.complexity, rng);
            n.degree = deg;

            if (! out.empty() && ! ghost)
                applyOctaveJump (n, p, s, rng);

            const bool slideHint = i < (int) t.slide.size() && t.slide[(size_t) i] == '~';
            n.slide = (slideHint && rng.chance (0.3f + p.slides * 0.7f))
                      || rng.chance (p.slides * s.slideProb * 0.6f);

            n.velocity = ghost ? 72 : (n.accent ? 118 : 100);
            out.push_back (n);
        }
        return out;
    }

    void finalizeLengths (Pattern& pat, const Style& s)
    {
        pat.sort();
        const int len = pat.lengthTicks();
        const int n = (int) pat.notes.size();
        const int natural = (int) std::lround (s.noteSteps * kTicksPer16th);
        for (int i = 0; i < n; ++i)
        {
            auto& note = pat.notes[(size_t) i];
            const int next = i + 1 < n ? pat.notes[(size_t) i + 1].startTick : pat.notes[0].startTick + len;
            const int gap = std::max (1, next - note.startTick);
            int L = s.longNotes ? gap : std::min (gap, std::max (note.lengthTicks, natural));
            note.lengthTicks = std::max (std::min (L, gap), 6);
        }
        // slides need a following note
        if (n < 2)
            for (auto& note : pat.notes)
                note.slide = false;
    }

    void humanizeVelocities (Pattern& pat, float amount, Rng& rng)
    {
        for (auto& n : pat.notes)
        {
            int base = n.velocity >= 110 ? 118 : (n.velocity < 80 ? 72 : 100);
            if (n.accent)
                base = 118;
            const int v = base + (int) std::lround (rng.bipolar() * amount * 20.f);
            n.velocity = std::clamp (v, 1, 127);
        }
    }

    /** Trap-style 808 ratchets: replace the tail of a long note with triplet-16th hits. */
    void addRolls (Pattern& pat, const Style& s, const GenParams& p, Rng& rng)
    {
        if (s.rollProb <= 0.f)
            return;
        std::vector<Note> extra;
        for (auto& n : pat.notes)
        {
            if (n.lengthTicks >= 4 * kTicksPer16th && rng.chance (s.rollProb * (0.4f + p.complexity)))
            {
                const int end = n.startTick + n.lengthTicks;
                n.lengthTicks -= 32;
                n.slide = false;
                for (int k = 0; k < 2; ++k)
                {
                    Note r = n;
                    r.startTick = (end - 32 + k * 16) % pat.lengthTicks(); // wraps when the gap crosses the loop end
                    r.lengthTicks = 16;
                    r.accent = false;
                    r.velocity = 90;
                    if (k == 1 && rng.chance (0.4f))
                        r.octave = n.octave + 1;
                    extra.push_back (r);
                }
            }
        }
        pat.notes.insert (pat.notes.end(), extra.begin(), extra.end());
    }

    bool tickFree (const Pattern& pat, int tick, int exclude = -1)
    {
        for (size_t i = 0; i < pat.notes.size(); ++i)
            if ((int) i != exclude && std::abs (pat.notes[i].startTick - tick) < kTicksPer16th / 2)
                return false;
        return true;
    }

    Pattern buildFresh (const GenParams& p, const Style& s, Rng& rng)
    {
        Pattern pat;
        pat.bars = std::clamp (p.bars, 1, 16);

        const int T = (int) s.templates.size();
        const int a = rng.chance (0.5f) ? 0 : rng.range (0, T - 1);
        int b = T > 1 ? rng.range (0, T - 2) : 0;
        if (T > 1 && b >= a)
            ++b;

        const auto cellA = buildBar (s, s.templates[(size_t) a], p, rng);

        for (int bar = 0; bar < pat.bars; ++bar)
        {
            std::vector<Note> cell;
            const bool fillBar = (pat.bars >= 4 && bar % 4 == 3) || (pat.bars == 2 && bar == 1 && rng.chance (0.25f));
            if (fillBar)
            {
                cell = buildBar (s, s.templates[(size_t) b], p, rng);
            }
            else
            {
                cell = cellA;
                if (bar % 2 == 1) // answer bar: light variation of the call
                    for (size_t i = 1; i < cell.size(); ++i)
                        if (rng.chance (p.complexity * 0.35f))
                        {
                            cell[i].degree = pickDegree (s, p.complexity, rng);
                            cell[i].octave = 0;
                            applyOctaveJump (cell[i], p, s, rng);
                        }
            }

            const int root = chordRootForBar (p, bar);
            for (auto n : cell)
            {
                n.startTick += bar * kTicksPerBar;
                n.degree += root;
                pat.notes.push_back (n);
            }
        }

        finalizeLengths (pat, s);
        addRolls (pat, s, p, rng);
        finalizeLengths (pat, s);
        return pat;
    }
} // namespace

//==============================================================================
Pattern generate (const GenParams& p, const Pattern* previous)
{
    const Style& s = styleFor (p);
    Rng rng (p.seed);

    const bool havePrev = previous != nullptr && ! previous->notes.empty();

    if (havePrev && p.lockRhythm && p.lockPitch)
    {
        Pattern pat = *previous;
        humanizeVelocities (pat, p.humanize, rng);
        return pat;
    }

    if (havePrev && p.lockRhythm)
    {
        Pattern pat = *previous;
        int lastBar = -1;
        for (size_t i = 0; i < pat.notes.size(); ++i)
        {
            auto& n = pat.notes[i];
            const int bar = n.startTick / kTicksPerBar;
            const bool firstInBar = bar != lastBar;
            lastBar = bar;
            n.degree = (firstInBar && rng.chance (0.75f) ? 0 : pickDegree (s, p.complexity, rng)) + chordRootForBar (p, bar);
            n.octave = 0;
            if (! firstInBar)
                applyOctaveJump (n, p, s, rng);
            n.slide = i + 1 < pat.notes.size() && rng.chance (p.slides * std::max (0.15f, s.slideProb));
        }
        humanizeVelocities (pat, p.humanize, rng);
        return pat;
    }

    Pattern pat = buildFresh (p, s, rng);

    if (havePrev && p.lockPitch)
    {
        const auto& src = previous->notes;
        for (size_t i = 0; i < pat.notes.size(); ++i)
        {
            pat.notes[i].degree = src[i % src.size()].degree;
            pat.notes[i].octave = src[i % src.size()].octave;
        }
    }

    humanizeVelocities (pat, p.humanize, rng);
    return pat;
}

Pattern mutate (const Pattern& source, const GenParams& p, float amount, uint64_t seed)
{
    const Style& s = styleFor (p);
    Rng rng (seed * 7919ull + 17ull);
    Pattern pat = source;
    if (pat.notes.empty())
        return generate (p, nullptr);

    const int len = pat.lengthTicks();
    const int ops = 1 + (int) std::lround (std::clamp (amount, 0.f, 1.f) * 6.f);

    enum Op { Repitch, Octave, Shift, Add, Remove, Slide, Ratchet };
    std::vector<Op> allowed { Slide };
    if (! p.lockPitch)
        allowed.insert (allowed.end(), { Repitch, Repitch, Octave });
    if (! p.lockRhythm)
        allowed.insert (allowed.end(), { Shift, Add, Remove });
    if (! p.lockRhythm && s.rollProb > 0.f)
        allowed.push_back (Ratchet); // trap / drill styles: 808 rolls

    for (int k = 0; k < ops; ++k)
    {
        const Op op = allowed[(size_t) rng.range (0, (int) allowed.size() - 1)];
        const int idx = rng.range (0, (int) pat.notes.size() - 1);
        auto& n = pat.notes[(size_t) idx];
        const int bar = n.startTick / kTicksPerBar;

        switch (op)
        {
            case Repitch:
                n.degree = pickDegree (s, std::max (0.4f, p.complexity), rng) + chordRootForBar (p, bar);
                n.octave = 0;
                applyOctaveJump (n, p, s, rng);
                break;
            case Octave:
                n.octave = n.octave != 0 ? 0 : (n.degree >= 7 ? -1 : 1);
                break;
            case Slide:
                n.slide = ! n.slide;
                break;
            case Shift:
            {
                const int t = n.startTick + (rng.chance (0.5f) ? kTicksPer16th : -kTicksPer16th);
                if (t >= 0 && t < len && tickFree (pat, t, idx) && ! (p.avoidKick && s.avoidKick && isKickStep (t)))
                    n.startTick = t;
                break;
            }
            case Add:
            {
                for (int tries = 0; tries < 8; ++tries)
                {
                    const int t = rng.range (0, pat.bars * kStepsPerBar - 1) * kTicksPer16th;
                    if (! tickFree (pat, t) || (p.avoidKick && s.avoidKick && isKickStep (t)))
                        continue;
                    Note nn;
                    nn.startTick = t;
                    nn.lengthTicks = kTicksPer16th;
                    nn.degree = (rng.chance (0.5f) ? 0 : pickDegree (s, p.complexity, rng)) + chordRootForBar (p, t / kTicksPerBar);
                    nn.velocity = 96;
                    pat.notes.push_back (nn);
                    break;
                }
                break;
            }
            case Ratchet:
                n.ratchet = n.ratchet > 1 ? 1 : rng.range (2, 3);
                break;
            case Remove:
                if (pat.notes.size() > 2 && idx != 0)
                    pat.notes.erase (pat.notes.begin() + idx);
                break;
        }
    }

    finalizeLengths (pat, s);
    return pat;
}

void fitLengths (Pattern& pat, int styleIndex)
{
    GenParams p;
    p.style = styleIndex;
    finalizeLengths (pat, styleFor (p));
}

//==============================================================================
int swingTick (int tick, float swing)
{
    const int eighth = kTicksPer16th * 2;
    const float d = (std::clamp (swing, 0.5f, 0.75f) - 0.5f) * (float) eighth;
    const int base = (tick / eighth) * eighth;
    const float pos = (float) (tick - base);
    const float half = (float) kTicksPer16th;
    const float mapped = pos <= half ? pos * (half + d) / half
                                     : half + d + (pos - half) * (half - d) / half;
    return base + (int) std::lround (mapped);
}

std::vector<RenderedNote> render (const Pattern& pat, const RenderParams& rp)
{
    const auto& scales = getScales();
    const Scale& scale = scales[(size_t) std::clamp (rp.scale, 0, (int) scales.size() - 1)];
    const int rootMidi = 36 + std::clamp (rp.key, 0, 11) + 12 * std::clamp (rp.octave, -3, 3) + rp.transpose;
    const int len = pat.lengthTicks();
    const int n = (int) pat.notes.size();

    auto pitchOf = [&] (const Note& note) {
        return std::clamp (rootMidi + degreeToSemitones (scale, note.degree) + 12 * note.octave, 0, 127);
    };

    std::vector<RenderedNote> out;
    out.reserve ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        const auto& note = pat.notes[(size_t) i];
        RenderedNote r;
        r.pitch = pitchOf (note);
        r.velocity = note.velocity;
        r.probability = std::clamp (note.probability, 0, 100);
        r.source = i;
        r.startTick = swingTick (note.startTick, rp.swing);

        int endTick;
        if (note.slide && n > 1)
        {
            const auto& nextNote = pat.notes[(size_t) ((i + 1) % n)];
            const int next = i + 1 < n ? swingTick (nextNote.startTick, rp.swing)
                                       : len + swingTick (pat.notes[0].startTick, rp.swing);
            // Overlap -> legato glide on mono synths. A "slide" to the same pitch is a tie:
            // overlapping identical pitches would cut the next note off, so end exactly at it.
            const bool samePitch = pitchOf (nextNote) == r.pitch;
            endTick = samePitch ? next : next + 8;
            r.slide = ! samePitch;
        }
        else
        {
            const int gated = std::max (6, (int) std::lround ((float) note.lengthTicks * std::clamp (rp.gate, 0.05f, 1.f)));
            endTick = swingTick (note.startTick + gated, rp.swing);
            if (endTick <= r.startTick)
                endTick = r.startTick + 6;
        }

        // Ratchets: N quick hits spread over the note's first two 16ths (or its whole length if
        // shorter): x2 = 16ths, x3 = 16th triplets, x4 = 32nds on a note of two steps or more.
        // The last hit carries the rest of the note, including its slide.
        const int hits = std::clamp (note.ratchet, 1, 4);
        if (hits > 1)
        {
            const int span = std::min (note.lengthTicks, 2 * kTicksPer16th);
            const int hitLen = std::max (3, span / hits);
            for (int k = 0; k < hits - 1; ++k)
            {
                RenderedNote h = r;
                const int s0 = note.startTick + k * hitLen;
                h.startTick = swingTick (s0, rp.swing);
                h.lengthTicks = std::max (3, swingTick (s0 + hitLen * 3 / 4, rp.swing) - h.startTick);
                h.slide = false;
                out.push_back (h);
            }
            r.startTick = swingTick (note.startTick + (hits - 1) * hitLen, rp.swing);
            if (endTick <= r.startTick)
                endTick = r.startTick + std::max (3, hitLen * 3 / 4);
        }

        r.lengthTicks = endTick - r.startTick;
        out.push_back (r);
    }
    return out;
}

std::vector<RenderedNote> slidesToPitchBend (const std::vector<RenderedNote>& in, int bendRange,
                                             std::vector<BendPoint>& bends)
{
    bends.clear();
    const int range = std::clamp (bendRange, 1, 48);
    constexpr int glideTicks = 12; // a 32nd: quick, like an 808 or 303 slide
    std::vector<RenderedNote> out;
    const int n = (int) in.size();
    auto toValue = [range] (int semis) { return std::clamp ((int) std::lround (semis * 8192.0 / range), -8192, 8191); };

    int i = 0;
    while (i < n)
    {
        RenderedNote merged = in[(size_t) i];
        int j = i;
        // follow a chain of slides while every target stays inside the bend range
        while (in[(size_t) j].slide && j + 1 < n && std::abs (in[(size_t) j + 1].pitch - merged.pitch) <= range)
        {
            const auto& from = in[(size_t) j];
            const auto& to = in[(size_t) j + 1];
            const int v0 = toValue (from.pitch - merged.pitch), v1 = toValue (to.pitch - merged.pitch);
            const int g = std::max (2, std::min (glideTicks, to.lengthTicks));
            for (int t = 0; t <= g; t += 2)
                bends.push_back ({ to.startTick + t, v0 + (v1 - v0) * t / g });
            ++j;
        }
        const auto& last = in[(size_t) j];
        int end = last.startTick + last.lengthTicks;
        if (last.slide && j + 1 < n) // slide out of bend range: end where the next note starts
            end = std::min (end, in[(size_t) j + 1].startTick);
        merged.lengthTicks = std::max (1, end - merged.startTick);
        merged.slide = false;
        out.push_back (merged);
        if (j > i)
            bends.push_back ({ end, 0 }); // back to centre before the next note
        i = j + 1;
    }
    return out;
}

} // namespace bw
