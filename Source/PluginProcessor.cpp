#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/MidiWriter.h"

#include <algorithm>
#include <cmath>

using namespace juce;

const StringArray BasslineProcessor::barChoices { "1 bar", "2 bars", "4 bars", "8 bars" };
static const int kBarValues[] = { 1, 2, 4, 8 };

//==============================================================================
StringArray BasslineProcessor::styleNames()
{
    StringArray a;
    for (const auto& s : bw::getStyles())
        a.add (s.name);
    return a;
}
StringArray BasslineProcessor::scaleNames()
{
    StringArray a;
    for (const auto& s : bw::getScales())
        a.add (s.name);
    return a;
}
StringArray BasslineProcessor::keyNames()
{
    StringArray a;
    for (auto k : bw::getKeyNames())
        a.add (k);
    return a;
}
StringArray BasslineProcessor::progressionNames()
{
    StringArray a;
    for (const auto& p : bw::getProgressions())
        a.add (p.name);
    return a;
}
StringArray BasslineProcessor::soundNames()
{
    StringArray a;
    for (int i = 0; i < BassSynth::NumSounds; ++i)
        a.add (BassSynth::soundName (i));
    return a;
}

AudioProcessorValueTreeState::ParameterLayout BasslineProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto choiceP = [&] (const char* id, const char* name, const StringArray& c, int def) {
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, def));
    };
    // value display: '%' = 0..1 shown as percent, 's' = swing percent, 'm' = ms, 'd' = dB, ' ' = plain
    auto floatP = [&] (const char* id, const char* name, float lo, float hi, float def, const char* label = "",
                       char fmt = '%') {
        auto toText = [fmt] (float v, int) -> String {
            switch (fmt)
            {
                case '%': return String (roundToInt (v * 100.f)) + "%";
                case 's': return String (v, 1) + "%";
                case 'm': return String (roundToInt (v)) + " ms";
                case 'd': return String (v, 1) + " dB";
                default:  return String (v, 2);
            }
        };
        auto fromText = [fmt] (const String& t) -> float {
            const float v = t.retainCharacters ("-0123456789.").getFloatValue();
            return fmt == '%' ? v / 100.f : v;
        };
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi), def,
                                                      AudioParameterFloatAttributes()
                                                          .withLabel (label)
                                                          .withStringFromValueFunction (toText)
                                                          .withValueFromStringFunction (fromText)));
    };
    auto boolP = [&] (const char* id, const char* name, bool def) {
        l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };

    const auto& firstStyle = bw::getStyles()[0];

    // pattern
    choiceP ("style", "Style", styleNames(), 0);
    choiceP ("key", "Key", keyNames(), 9); // A
    choiceP ("scale", "Scale", scaleNames(), std::max (0, bw::findScale (firstStyle.defaultScale)));
    choiceP ("bars", "Length", barChoices, 1);
    choiceP ("progression", "Progression", progressionNames(), 0);
    floatP ("density", "Density", 0.f, 1.f, 0.6f);
    floatP ("complexity", "Complexity", 0.f, 1.f, 0.4f);
    floatP ("octaveJumps", "Octave Jumps", 0.f, 1.f, 0.3f);
    floatP ("slides", "Slides", 0.f, 1.f, 0.3f);
    floatP ("humanize", "Humanize", 0.f, 1.f, 0.2f);
    floatP ("mutation", "Mutation Amount", 0.f, 1.f, 0.3f);
    boolP ("avoidKick", "Avoid Kick", true);
    boolP ("lockRhythm", "Lock Rhythm", false);
    boolP ("lockPitch", "Lock Pitch", false);

    // groove (live)
    floatP ("swing", "Swing", 50.f, 75.f, firstStyle.defaultSwing * 100.f, "%", 's');
    floatP ("gate", "Gate", 0.1f, 1.f, 0.85f);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Octave", -2, 2, 0));
    boolP ("keyFollow", "MIDI Key Follow", false);
    boolP ("preview", "Preview (free-run)", false);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "slideExport", 1 }, "Slides in Exported MIDI",
                                                   slideExportChoices, 0,
                                                   AudioParameterChoiceAttributes().withAutomatable (false)));

    // sound
    boolP ("synthOn", "Internal Sound", true);
    choiceP ("sound", "Sound", soundNames(), firstStyle.defaultSound);
    floatP ("tone", "Tone", 0.f, 1.f, 0.5f);
    floatP ("resonance", "Resonance", 0.f, 1.f, 0.3f);
    floatP ("drive", "Drive", 0.f, 1.f, 0.25f);
    floatP ("glide", "Glide", 5.f, 400.f, 80.f, "ms", 'm');
    floatP ("decay", "Decay", 0.f, 1.f, 0.5f);
    floatP ("level", "Level", -36.f, 6.f, -6.f, "dB", 'd');
    return l;
}

//==============================================================================
BasslineProcessor::BasslineProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    soundingPitch.fill (-1);
    seed = (uint64_t) Random::getSystemRandom().nextInt (999999) + 1; // short enough to read and type
    pattern = bw::generate (currentGenParams());
    publishEvents();
    lastStyle = choice ("style");
    startTimerHz (30);
}

BasslineProcessor::~BasslineProcessor() { stopTimer(); }

int BasslineProcessor::choice (const char* id) const
{
    return (int) std::lround (apvts.getRawParameterValue (id)->load());
}
float BasslineProcessor::value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
bool BasslineProcessor::flag (const char* id) const { return apvts.getRawParameterValue (id)->load() > 0.5f; }

bw::GenParams BasslineProcessor::currentGenParams() const
{
    bw::GenParams p;
    p.style = choice ("style");
    p.bars = kBarValues[std::clamp (choice ("bars"), 0, 3)];
    p.progression = choice ("progression");
    p.density = value ("density");
    p.complexity = value ("complexity");
    p.octaveJumps = value ("octaveJumps");
    p.slides = value ("slides");
    p.humanize = value ("humanize");
    p.avoidKick = flag ("avoidKick");
    p.lockRhythm = flag ("lockRhythm");
    p.lockPitch = flag ("lockPitch");
    p.seed = seed;
    return p;
}

bw::RenderParams BasslineProcessor::currentRenderParams() const
{
    bw::RenderParams r;
    r.key = choice ("key");
    r.scale = choice ("scale");
    r.octave = choice ("octave");
    r.swing = value ("swing") / 100.f;
    r.gate = value ("gate");
    return r;
}

//==============================================================================
void BasslineProcessor::pushUndo()
{
    undoStack.push_back (pattern);
    if (undoStack.size() > 100)
        undoStack.erase (undoStack.begin());
    redoStack.clear();
}

void BasslineProcessor::setPattern (const bw::Pattern& p, bool withUndo)
{
    if (withUndo)
        pushUndo();
    pattern = p;
    patternEdited = false;
    settingsStale = false;
    activeSlot = -1;
    ++patternVersion;
    publishEvents();
}

void BasslineProcessor::setPatternFromEdit (const bw::Pattern& p)
{
    setPattern (p);
    patternEdited = true;
}

void BasslineProcessor::notify (const String& text, NoticeAction action, bool error)
{
    notice.text = text;
    notice.action = action;
    notice.error = error;
    ++notice.id;
}

void BasslineProcessor::runNoticeAction()
{
    const auto action = notice.action;
    notice.action = NoticeAction::None;
    if (action == NoticeAction::UndoPattern)
    {
        if (undo())
            notify ("Restored the previous bassline");
    }
    else if (action == NoticeAction::UndoSlot && lastSlotChanged >= 0)
    {
        slots[(size_t) lastSlotChanged] = slotBackup;
        notify ("Slot " + String (lastSlotChanged + 1) + " restored");
        lastSlotChanged = -1;
    }
}

void BasslineProcessor::generateWithSeed (uint64_t newSeed)
{
    seed = newSeed;
    auto gp = currentGenParams();
    gp.lockPitch = gp.lockRhythm = false;
    setPattern (bw::generate (gp, nullptr));
    notify ("Seed " + String ((int64) seed) + " loaded", NoticeAction::UndoPattern);
}

void BasslineProcessor::applySettings()
{
    regenerateSameSeed();
    notify ("Re-rolled with the new settings", NoticeAction::UndoPattern);
}

void BasslineProcessor::generateNew()
{
    seed = (uint64_t) Random::getSystemRandom().nextInt (999999) + 1;
    auto gp = currentGenParams();
    setPattern (bw::generate (gp, &pattern));
}

void BasslineProcessor::regenerateSameSeed()
{
    // Settings tweaks re-roll from the same seed but ignore locks, so the
    // result is a pure function of (settings, seed).
    auto gp = currentGenParams();
    gp.lockPitch = gp.lockRhythm = false;
    setPattern (bw::generate (gp, nullptr));
}

void BasslineProcessor::mutatePattern()
{
    auto gp = currentGenParams();
    const auto mSeed = (uint64_t) Random::getSystemRandom().nextInt64();
    setPattern (bw::mutate (pattern, gp, value ("mutation"), mSeed));
}

bool BasslineProcessor::undo()
{
    if (undoStack.empty())
        return false;
    redoStack.push_back (pattern);
    pattern = undoStack.back();
    undoStack.pop_back();
    ++patternVersion;
    publishEvents();
    return true;
}

bool BasslineProcessor::redo()
{
    if (redoStack.empty())
        return false;
    undoStack.push_back (pattern);
    pattern = redoStack.back();
    redoStack.pop_back();
    ++patternVersion;
    publishEvents();
    return true;
}

void BasslineProcessor::storeSlot (int slot)
{
    const bool overwrite = slots[(size_t) slot].has_value();
    slotBackup = slots[(size_t) slot];
    lastSlotChanged = slot;
    slots[(size_t) slot] = pattern;
    activeSlot = slot;
    notify (overwrite ? "Slot " + String (slot + 1) + " overwritten" : "Stored in slot " + String (slot + 1),
            NoticeAction::UndoSlot);
}

void BasslineProcessor::clearSlot (int slot)
{
    if (! slots[(size_t) slot])
        return;
    slotBackup = slots[(size_t) slot];
    lastSlotChanged = slot;
    slots[(size_t) slot].reset();
    if (activeSlot == slot)
        activeSlot = -1;
    notify ("Slot " + String (slot + 1) + " cleared", NoticeAction::UndoSlot);
}

bool BasslineProcessor::recallSlot (int slot)
{
    if (! slots[(size_t) slot])
        return false;
    setPattern (*slots[(size_t) slot]);
    activeSlot = slot;
    return true;
}

void BasslineProcessor::applyStyleDefaults (int styleIndex)
{
    const auto& s = bw::getStyles()[(size_t) std::clamp (styleIndex, 0, (int) bw::getStyles().size() - 1)];
    auto set = [&] (const char* id, float plainValue) {
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (plainValue));
    };
    set ("scale", (float) std::max (0, bw::findScale (s.defaultScale)));
    set ("swing", s.defaultSwing * 100.f);
    set ("sound", (float) s.defaultSound);
    set ("slides", s.slideProb > 0.2f ? 0.5f : 0.3f);
}

//==============================================================================
void BasslineProcessor::timerCallback()
{
    const int style = choice ("style");
    if (style != lastStyle)
    {
        lastStyle = style;
        applyStyleDefaults (style);
        regenerateSameSeed();
        notify ("New " + bw::getStyles()[(size_t) style].name + " bassline", NoticeAction::UndoPattern);
        lastGenSignature = {}; // force signature refresh below without a second regen
        pendingRegenCountdown = -1;
    }
    lastStyle = style;

    const auto gp = currentGenParams();
    const String genSig = String (gp.bars) + "|" + String (gp.progression) + "|" + String (gp.density, 3) + "|"
                          + String (gp.complexity, 3) + "|" + String (gp.octaveJumps, 3) + "|" + String (gp.slides, 3) + "|"
                          + String (gp.humanize, 3) + "|" + String ((int) gp.avoidKick);
    if (lastGenSignature.isEmpty())
        lastGenSignature = genSig;
    else if (genSig != lastGenSignature)
    {
        lastGenSignature = genSig;
        pendingRegenCountdown = 8; // ~250 ms debounce while a knob is moving
    }
    if (pendingRegenCountdown > 0 && --pendingRegenCountdown == 0)
    {
        pendingRegenCountdown = -1;
        if (patternEdited)
            settingsStale = true; // never overwrite hand edits silently; GENERATE becomes APPLY
        else
        {
            regenerateSameSeed();
            notify ("Re-rolled with the new settings", NoticeAction::UndoPattern);
        }
    }

    const auto rp = currentRenderParams();
    const String renderSig = String (rp.key) + "|" + String (rp.scale) + "|" + String (rp.octave) + "|"
                             + String (rp.swing, 3) + "|" + String (rp.gate, 3);
    if (renderSig != lastRenderSignature)
    {
        lastRenderSignature = renderSig;
        publishEvents();
    }
}

void BasslineProcessor::publishEvents()
{
    const auto notes = bw::render (pattern, currentRenderParams());
    const int loop = pattern.lengthTicks();

    std::vector<Event> evs;
    evs.reserve (notes.size() * 2);
    for (const auto& n : notes)
    {
        const int len = std::clamp (n.lengthTicks, 1, loop - 1);
        evs.push_back ({ ((n.startTick % loop) + loop) % loop, n.pitch, std::max (1, n.velocity), n.probability, n.source });
        evs.push_back ({ (n.startTick + len) % loop, n.pitch, 0, 100, n.source });
    }
    std::stable_sort (evs.begin(), evs.end(), [] (const Event& a, const Event& b) {
        if (a.tick != b.tick)
            return a.tick < b.tick;
        return a.velocity == 0 && b.velocity != 0; // offs first
    });

    const SpinLock::ScopedLockType sl (eventLock);
    pending.count = (int) std::min<size_t> (evs.size(), kMaxEvents);
    std::copy_n (evs.begin(), pending.count, pending.events.begin());
    pending.loopTicks = loop;
    pending.salt = seed * 2654435761ull + (uint64_t) patternVersion.load();
    pendingDirty = true;
}

//==============================================================================
void BasslineProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    synth.prepare (sr);
    wasPlaying = false;
    soundingPitch.fill (-1);
    skippedPitch.fill (false);
}

bool BasslineProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::stereo() || out == AudioChannelSet::mono();
}

void BasslineProcessor::allNotesOff (MidiBuffer& out, int samplePos)
{
    for (int i = 0; i < 128; ++i)
        if (soundingPitch[(size_t) i] >= 0)
        {
            out.addEvent (MidiMessage::noteOff (1, soundingPitch[(size_t) i]), samplePos);
            soundingPitch[(size_t) i] = -1;
        }
    skippedPitch.fill (false);
    synth.allNotesOff();
}

bool BasslineProcessor::rollPlays (uint64_t salt, int64_t loopIndex, int group, int probability)
{
    if (probability >= 100)
        return true;
    if (probability <= 0)
        return false;
    // splitmix64 of (pattern, loop pass, note): the same pass always rolls the same way
    uint64_t z = salt + (uint64_t) loopIndex * 0x9E3779B97F4A7C15ull + (uint64_t) group * 0xD1B54A32D192ED03ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return (int) (z % 100) < probability;
}

void BasslineProcessor::handleIncomingMidi (const MidiBuffer& in)
{
    if (! flag ("keyFollow"))
        return;
    const int key = choice ("key");
    for (const auto meta : in)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            int t = (m.getNoteNumber() % 12) - key;
            while (t > 5) t -= 12;
            while (t < -6) t += 12;
            transpose = t;
        }
    }
}

void BasslineProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    handleIncomingMidi (midi);
    MidiBuffer out;

    // pick up a new pattern from the message thread
    {
        const SpinLock::ScopedTryLockType tl (eventLock);
        if (tl.isLocked() && pendingDirty)
        {
            active.count = pending.count;
            std::copy_n (pending.events.begin(), pending.count, active.events.begin());
            active.loopTicks = pending.loopTicks;
            active.salt = pending.salt;
            pendingDirty = false;
            allNotesOff (out, 0);
        }
    }

    // transport
    bool hostPlaying = false;
    double ppq = 0.0, bpm = lastBpm.load();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            hostPlaying = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) ppq = *p;
            if (auto b = pos->getBpm()) bpm = *b;
        }
    bpm = jlimit (20.0, 400.0, bpm);
    lastBpm = bpm;

    const bool preview = flag ("preview");
    const bool playing = hostPlaying || preview;
    hostPlayingFlag = hostPlaying;
    previewingFlag = preview && ! hostPlaying;
    const double tps = bpm / 60.0 * bw::kTicksPerBeat / sampleRate; // ticks per sample

    if (! playing)
    {
        if (wasPlaying)
            allNotesOff (out, 0);
        wasPlaying = false;
        previewTick = 0.0;
        playheadTick = -1.0;
    }
    else
    {
        const double startTick = hostPlaying ? ppq * bw::kTicksPerBeat : previewTick;
        if (wasPlaying && std::abs (startTick - expectedTick) > 1.0)
            allNotesOff (out, 0); // loop / jump in the host
        const double endTick = startTick + n * tps;
        const int L = std::max (1, active.loopTicks);
        const int tr = transpose.load();

        const auto k0 = (int64) std::floor (startTick / L);
        const auto k1 = (int64) std::floor (endTick / L);
        for (int64 k = k0; k <= k1; ++k)
        {
            const double base = (double) k * L;
            const double ws = std::max (startTick, base) - base;
            const double we = std::min (endTick, base + L) - base;
            for (int i = 0; i < active.count; ++i)
            {
                const auto& e = active.events[(size_t) i];
                if (e.tick < ws || e.tick >= we)
                    continue;
                const int s = jlimit (0, n - 1, (int) ((base + e.tick - startTick) / tps));
                auto& sp = soundingPitch[(size_t) e.pitch];
                auto& skipped = skippedPitch[(size_t) e.pitch];
                if (e.velocity > 0 && ! rollPlays (active.salt, k, e.group, e.probability))
                {
                    skipped = true; // this pass the note rests; swallow its note-off too
                }
                else if (e.velocity > 0)
                {
                    skipped = false;
                    if (sp >= 0)
                        out.addEvent (MidiMessage::noteOff (1, sp), s);
                    sp = jlimit (0, 127, e.pitch + tr);
                    out.addEvent (MidiMessage::noteOn (1, sp, (uint8) e.velocity), s);
                }
                else if (skipped)
                {
                    skipped = false;
                }
                else if (sp >= 0)
                {
                    out.addEvent (MidiMessage::noteOff (1, sp), s);
                    sp = -1;
                }
            }
        }

        expectedTick = endTick;
        if (! hostPlaying)
            previewTick = endTick;
        wasPlaying = true;
        playheadTick = std::fmod (startTick, (double) L);
    }

    // internal synth
    BassSynth::Params sp;
    sp.sound = choice ("sound");
    sp.tone = value ("tone");
    sp.resonance = value ("resonance");
    sp.drive = value ("drive");
    sp.glideMs = value ("glide");
    sp.decay = value ("decay");
    sp.level = Decibels::decibelsToGain (value ("level"));
    synth.setParams (sp);

    if (flag ("synthOn"))
    {
        float* left = buffer.getWritePointer (0);
        float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        int pos = 0;
        for (const auto meta : out)
        {
            const int s = jlimit (0, n, meta.samplePosition);
            if (s > pos)
            {
                synth.render (left + pos, right ? right + pos : nullptr, s - pos);
                pos = s;
            }
            const auto m = meta.getMessage();
            if (m.isNoteOn())
                synth.noteOn (m.getNoteNumber(), m.getVelocity());
            else if (m.isNoteOff())
                synth.noteOff (m.getNoteNumber());
        }
        if (pos < n)
            synth.render (left + pos, right ? right + pos : nullptr, n - pos);
    }
    else
    {
        synth.allNotesOff();
    }

    midi.swapWith (out); // MIDI out = the generated bassline
}

//==============================================================================
const StringArray BasslineProcessor::slideExportChoices { "Overlapping notes (legato)", "Pitch bend, range 2",
                                                          "Pitch bend, range 12", "Pitch bend, range 24" };

std::vector<uint8_t> BasslineProcessor::currentMidiBytes() const
{
    const auto& style = bw::getStyles()[(size_t) choice ("style")];
    auto notes = bw::render (pattern, currentRenderParams());
    static constexpr int ranges[] { 0, 2, 12, 24 };
    const int range = ranges[jlimit (0, 3, choice ("slideExport"))];
    std::vector<bw::BendPoint> bends;
    if (range > 0)
        notes = bw::slidesToPitchBend (notes, range, bends);
    return bw::writeMidiFile (notes, pattern.lengthTicks(), lastBpm.load(), style.name, 0, bends);
}

String BasslineProcessor::suggestedFileName() const
{
    const auto& style = bw::getStyles()[(size_t) choice ("style")];
    const auto& scale = bw::getScales()[(size_t) choice ("scale")];
    String name;
    name << "BW " << style.name << " " << bw::getKeyNames()[(size_t) choice ("key")] << " " << scale.name << " "
         << (int) std::lround (lastBpm.load()) << "bpm s" << String ((int64) seed);
    return File::createLegalFileName (name.replace ("/", "-")) + ".mid";
}

File BasslineProcessor::exportMidiToTempFile()
{
    auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("BasslineWriter");
    if (! dir.createDirectory())
    {
        notify ("Couldn't create the export folder " + dir.getFullPathName() + ". Try SAVE .MID instead.", NoticeAction::None, true);
        return {};
    }
    auto f = dir.getChildFile (suggestedFileName());
    const auto bytes = currentMidiBytes();
    if (! f.replaceWithData (bytes.data(), bytes.size()))
    {
        notify ("Couldn't write " + f.getFileName() + " (disk full or no permission). Try SAVE .MID instead.", NoticeAction::None, true);
        return {};
    }
    return f;
}

//==============================================================================
static String patternToString (const bw::Pattern& p)
{
    String s;
    s << p.bars << "|";
    for (const auto& n : p.notes)
        s << n.startTick << "," << n.lengthTicks << "," << n.degree << "," << n.octave << "," << n.velocity << ","
          << (int) n.slide << "," << (int) n.accent << "," << n.probability << "," << n.ratchet << ";";
    return s;
}

static bool stringToPattern (const String& s, bw::Pattern& p)
{
    if (! s.containsChar ('|'))
        return false;
    p.bars = jlimit (1, 16, s.upToFirstOccurrenceOf ("|", false, false).getIntValue());
    p.notes.clear();
    StringArray items;
    items.addTokens (s.fromFirstOccurrenceOf ("|", false, false), ";", "");
    for (const auto& it : items)
    {
        StringArray f;
        f.addTokens (it, ",", "");
        if (f.size() < 7)
            continue;
        bw::Note n;
        n.startTick = f[0].getIntValue();
        n.lengthTicks = f[1].getIntValue();
        n.degree = f[2].getIntValue();
        n.octave = f[3].getIntValue();
        n.velocity = jlimit (1, 127, f[4].getIntValue());
        n.slide = f[5].getIntValue() != 0;
        n.accent = f[6].getIntValue() != 0;
        if (f.size() >= 9) // older sessions stop at accent
        {
            n.probability = jlimit (0, 100, f[7].getIntValue());
            n.ratchet = jlimit (1, 4, f[8].getIntValue());
        }
        p.notes.push_back (n);
    }
    p.sort();
    return true;
}

void BasslineProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("BASSLINE"), nullptr);
    ValueTree bl ("BASSLINE");
    bl.setProperty ("pattern", patternToString (pattern), nullptr);
    bl.setProperty ("seed", String ((int64) seed), nullptr);
    bl.setProperty ("uiScale", uiScale, nullptr);
    bl.setProperty ("laneMode", laneMode, nullptr);
    bl.setProperty ("edited", patternEdited, nullptr);
    for (size_t i = 0; i < slots.size(); ++i)
        if (slots[i])
            bl.setProperty ("slot" + String ((int) i), patternToString (*slots[i]), nullptr);
    state.appendChild (bl, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void BasslineProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr)
        return;
    auto state = ValueTree::fromXml (*xml);
    if (! state.hasType (apvts.state.getType()))
        return;

    auto bl = state.getChildWithName ("BASSLINE");
    apvts.replaceState (state);

    if (bl.isValid())
    {
        seed = (uint64_t) bl.getProperty ("seed").toString().getLargeIntValue();
        setUiScale ((float) bl.getProperty ("uiScale", 1.0f));
        setLaneMode ((int) bl.getProperty ("laneMode", 0));
        bw::Pattern p;
        if (stringToPattern (bl.getProperty ("pattern").toString(), p))
            pattern = p;
        for (size_t i = 0; i < slots.size(); ++i)
        {
            bw::Pattern sp;
            slots[i].reset();
            if (stringToPattern (bl.getProperty ("slot" + String ((int) i)).toString(), sp))
                slots[i] = sp;
        }
    }
    undoStack.clear();
    redoStack.clear();
    patternEdited = bl.isValid() && (bool) bl.getProperty ("edited", false);
    settingsStale = false;
    activeSlot = -1;

    // the restored pattern wins: don't treat the restored parameters as edits
    lastStyle = choice ("style");
    lastGenSignature = {};
    pendingRegenCountdown = -1;
    ++patternVersion;
    publishEvents();
}

//==============================================================================
AudioProcessorEditor* BasslineProcessor::createEditor() { return new BasslineEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BasslineProcessor(); }
