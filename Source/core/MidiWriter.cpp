#include "MidiWriter.h"

#include <algorithm>
#include <cmath>

namespace bw
{
namespace
{
    struct Ev
    {
        int tick;
        int order; // note-offs (0), then pitch bends (1), then note-ons (2) at the same tick
        uint8_t status, d1, d2;
    };

    void writeVarLen (std::vector<uint8_t>& out, uint32_t v)
    {
        uint8_t buf[5];
        int n = 0;
        buf[n++] = (uint8_t) (v & 0x7F);
        while ((v >>= 7) != 0)
            buf[n++] = (uint8_t) ((v & 0x7F) | 0x80);
        while (n > 0)
            out.push_back (buf[--n]);
    }

    void write32 (std::vector<uint8_t>& out, uint32_t v)
    {
        for (int s = 24; s >= 0; s -= 8)
            out.push_back ((uint8_t) (v >> s));
    }
} // namespace

std::vector<uint8_t> writeMidiFile (const std::vector<RenderedNote>& notes, int lengthTicks, double bpm,
                                    const std::string& trackName, int channel,
                                    const std::vector<BendPoint>& bends)
{
    const uint8_t ch = (uint8_t) (std::clamp (channel, 0, 15));
    std::vector<Ev> evs;
    for (const auto& n : notes)
    {
        if (n.startTick >= lengthTicks || n.startTick < 0)
            continue;
        const int end = std::min (n.startTick + std::max (1, n.lengthTicks), lengthTicks);
        const auto p = (uint8_t) std::clamp (n.pitch, 0, 127);
        evs.push_back ({ n.startTick, 2, (uint8_t) (0x90 | ch), p, (uint8_t) std::clamp (n.velocity, 1, 127) });
        evs.push_back ({ end, 0, (uint8_t) (0x80 | ch), p, 64 });
    }
    for (const auto& b : bends)
    {
        if (b.tick < 0 || b.tick > lengthTicks)
            continue;
        const int v = std::clamp (b.value, -8192, 8191) + 8192;
        evs.push_back ({ b.tick, 1, (uint8_t) (0xE0 | ch), (uint8_t) (v & 0x7F), (uint8_t) (v >> 7) });
    }
    if (! bends.empty()) // always end centred, so the loop restarts in tune
        evs.push_back ({ lengthTicks, 1, (uint8_t) (0xE0 | ch), 0x00, 0x40 });
    std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b) {
        return a.tick != b.tick ? a.tick < b.tick : a.order < b.order;
    });

    std::vector<uint8_t> trk;
    // track name
    trk.push_back (0);
    trk.insert (trk.end(), { 0xFF, 0x03 });
    writeVarLen (trk, (uint32_t) trackName.size());
    trk.insert (trk.end(), trackName.begin(), trackName.end());
    // tempo
    const uint32_t uspq = (uint32_t) std::lround (60000000.0 / std::max (20.0, bpm));
    trk.push_back (0);
    trk.insert (trk.end(), { 0xFF, 0x51, 0x03, (uint8_t) (uspq >> 16), (uint8_t) (uspq >> 8), (uint8_t) uspq });
    // time signature 4/4
    trk.push_back (0);
    trk.insert (trk.end(), { 0xFF, 0x58, 0x04, 0x04, 0x02, 0x18, 0x08 });

    int last = 0;
    for (const auto& e : evs)
    {
        writeVarLen (trk, (uint32_t) (e.tick - last));
        last = e.tick;
        trk.insert (trk.end(), { e.status, e.d1, e.d2 });
    }
    writeVarLen (trk, (uint32_t) std::max (0, lengthTicks - last));
    trk.insert (trk.end(), { 0xFF, 0x2F, 0x00 });

    std::vector<uint8_t> out { 'M', 'T', 'h', 'd' };
    write32 (out, 6);
    out.insert (out.end(), { 0, 0, 0, 1, 0, (uint8_t) kTicksPerBeat });
    out.insert (out.end(), { 'M', 'T', 'r', 'k' });
    write32 (out, (uint32_t) trk.size());
    out.insert (out.end(), trk.begin(), trk.end());
    return out;
}

} // namespace bw
