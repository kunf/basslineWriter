#pragma once

#include "Pattern.h"

#include <cstdint>
#include <string>
#include <vector>

namespace bw
{
/** Writes a Standard MIDI File (type 0, 96 PPQ) containing the rendered notes.
    Notes are clipped to `lengthTicks` so the clip loops cleanly in a DAW. */
std::vector<uint8_t> writeMidiFile (const std::vector<RenderedNote>& notes,
                                    int lengthTicks,
                                    double bpm,
                                    const std::string& trackName,
                                    int channel = 0,
                                    const std::vector<BendPoint>& bends = {});
} // namespace bw
