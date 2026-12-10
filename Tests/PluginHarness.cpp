// Headless integration test for the plugin: drives processBlock with a fake
// host transport, checks MIDI output, audio, state save/restore, and renders
// the editor to a PNG. Run under a display (e.g. xvfb-run) for the snapshot.
#include "../Source/PluginEditor.h"
#include "../Source/PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>

using namespace juce;

namespace juce::detail { bool dispatchNextMessageOnSystemQueue (bool returnIfNoPendingMessages); } // Linux message loop

/** Runs the message loop (timers, async updates) for a while. */
static void pump (int ms)
{
    const auto end = Time::getMillisecondCounter() + (uint32) ms;
    while (Time::getMillisecondCounter() < end)
        if (! detail::dispatchNextMessageOnSystemQueue (true))
            Thread::sleep (1);
}

struct FakePlayHead : AudioPlayHead
{
    double ppq = 0, bpm = 126;
    bool playing = true;
    Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setIsPlaying (playing);
        p.setPpqPosition (ppq);
        p.setBpm (bpm);
        return p;
    }
};

static int failures = 0;
#define EXPECT(c, msg)                                   \
    do                                                   \
    {                                                    \
        if (! (c)) { ++failures; std::printf ("FAIL: %s\n", msg); } \
        else std::printf ("ok:   %s\n", msg);            \
    } while (0)

static void setParam (BasslineProcessor& p, const char* id, float plain)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
}

struct RunResult { int noteOns = 0, noteOffs = 0; float peak = 0; bool finite = true; };

static RunResult run (BasslineProcessor& proc, FakePlayHead& ph, double beats, File wavOut = {})
{
    const double sr = 48000.0;
    const int block = 512;
    RunResult r;
    AudioBuffer<float> all (2, (int) (beats * 60.0 / ph.bpm * sr) + block);
    int written = 0;
    while (written + block < all.getNumSamples())
    {
        AudioBuffer<float> buf (2, block);
        MidiBuffer midi;
        proc.processBlock (buf, midi);
        for (const auto m : midi)
        {
            r.noteOns += m.getMessage().isNoteOn() ? 1 : 0;
            r.noteOffs += m.getMessage().isNoteOff() ? 1 : 0;
        }
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < block; ++i)
            {
                const float v = buf.getSample (c, i);
                r.finite &= std::isfinite (v);
                r.peak = std::max (r.peak, std::abs (v));
            }
        all.copyFrom (0, written, buf, 0, 0, block);
        all.copyFrom (1, written, buf, 1, 0, block);
        written += block;
        ph.ppq += block / sr * ph.bpm / 60.0;
    }
    if (wavOut != File())
    {
        wavOut.deleteFile();
        WavAudioFormat wav;
        if (auto os = wavOut.createOutputStream())
            if (auto w = std::unique_ptr<AudioFormatWriter> (wav.createWriterFor (os.get(), sr, 2, 24, {}, 0)))
            {
                os.release();
                w->writeFromAudioSampleBuffer (all, 0, written);
            }
    }
    return r;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File outDir = argc > 1 ? File (argv[1]) : File::getCurrentWorkingDirectory();

    auto proc = std::make_unique<BasslineProcessor>();
    FakePlayHead ph;
    proc->setPlayHead (&ph);
    proc->prepareToPlay (48000.0, 512);

    const int patternNotes = (int) proc->getPattern().notes.size();
    const int bars = proc->getPattern().bars;
    auto r = run (*proc, ph, bars * 4 * 2, outDir.getChildFile ("techhouse.wav")); // two loops
    std::printf ("  pattern notes %d, note-ons %d, offs %d, peak %.3f\n", patternNotes, r.noteOns, r.noteOffs, r.peak);
    EXPECT (r.noteOns >= patternNotes * 2 - 1 && r.noteOns <= patternNotes * 2 + 1, "MIDI out plays every note each loop");
    EXPECT (r.finite, "audio is finite");
    EXPECT (r.peak > 0.05f && r.peak < 1.5f, "internal synth produces sound at sane level");

    // switch style -> timer applies defaults and regenerates
    setParam (*proc, "style", 7.f); // Trap 808 - Classic
    pump (300);
    EXPECT (proc->currentGenParams().style == 7, "style switched to trap");
    EXPECT (std::abs (proc->apvts.getRawParameterValue ("swing")->load() - 50.f) < 0.01f, "style default swing applied");
    EXPECT ((int) proc->apvts.getRawParameterValue ("sound")->load() == BassSynth::EightOhEight, "style default sound applied (808)");
    ph.bpm = 140;
    r = run (*proc, ph, 16, outDir.getChildFile ("trap.wav"));
    EXPECT (r.noteOns > 0 && r.finite && r.peak > 0.05f, "trap pattern plays");

    // generate / mutate / undo
    const auto before = proc->getPattern();
    proc->generateNew();
    const auto afterGen = proc->getPattern();
    EXPECT (! (afterGen == before), "GENERATE changes the pattern");
    proc->mutatePattern();
    EXPECT (proc->undo() && proc->getPattern() == afterGen, "UNDO restores previous pattern");
    EXPECT (proc->redo(), "REDO works");

    // lock rhythm
    setParam (*proc, "lockRhythm", 1.f);
    const auto locked = proc->getPattern();
    proc->generateNew();
    bool sameRhythm = locked.notes.size() == proc->getPattern().notes.size();
    for (size_t i = 0; sameRhythm && i < locked.notes.size(); ++i)
        sameRhythm = locked.notes[i].startTick == proc->getPattern().notes[i].startTick;
    EXPECT (sameRhythm, "LOCK RHYTHM keeps timing on GENERATE");
    setParam (*proc, "lockRhythm", 0.f);

    // slots
    proc->storeSlot (2);
    const auto slotPat = proc->getPattern();
    proc->generateNew();
    EXPECT (proc->recallSlot (2) && proc->getPattern() == slotPat, "slot store / recall");

    // hand edits are protected from settings re-rolls
    {
        auto edited = proc->getPattern();
        edited.notes.front().degree += 2;
        proc->setPatternFromEdit (edited);
        setParam (*proc, "density", 0.95f);
        pump (600);
        EXPECT (proc->getPattern() == edited, "knob change does not overwrite hand edits");
        EXPECT (proc->hasStaleSettings(), "knob change after edits marks settings stale (APPLY)");
        proc->applySettings();
        EXPECT (! (proc->getPattern() == edited) && ! proc->hasStaleSettings(), "APPLY re-rolls and clears stale state");
        proc->runNoticeAction();
        EXPECT (proc->getPattern() == edited, "notice Undo restores the edited bassline");
    }

    // slot overwrite is undoable
    {
        proc->storeSlot (5);
        const auto first = proc->getPattern();
        proc->generateNew();
        proc->storeSlot (5); // overwrite
        proc->runNoticeAction();
        proc->recallSlot (5);
        EXPECT (proc->getPattern() == first, "slot overwrite can be undone");
        EXPECT (proc->getActiveSlot() == 5, "recalled slot is marked active");
    }

    // seeds reproduce basslines
    {
        proc->generateWithSeed (424242);
        const auto a = proc->getPattern();
        proc->generateNew();
        proc->generateWithSeed (424242);
        EXPECT (proc->getPattern() == a && proc->getSeed() == 424242, "typed seed recalls the same bassline");
    }

    // per-note chance: some passes rest, the same pass always rolls the same way, nothing hangs
    {
        auto pat = proc->getPattern();
        for (auto& n : pat.notes)
            n.probability = 50;
        proc->setPattern (pat);
        pump (100);
        const int loops = 8;
        ph.playing = false; run (*proc, ph, 0.1); ph.playing = true; ph.ppq = 0;
        const auto half = run (*proc, ph, pat.bars * 4 * loops);
        const int full = (int) bw::render (pat, proc->currentRenderParams()).size() * loops;
        std::printf ("  chance 50%%: %d of %d note-ons, %d offs\n", half.noteOns, full, half.noteOffs);
        EXPECT (half.noteOns > full / 5 && half.noteOns < full * 4 / 5, "50% chance plays about half the notes");
        EXPECT (std::abs (half.noteOns - half.noteOffs) <= 1, "skipped notes leave no hanging note-offs or stuck notes");

        for (auto& n : pat.notes)
            n.probability = 0;
        proc->setPattern (pat);
        pump (100);
        EXPECT (run (*proc, ph, pat.bars * 4).noteOns == 0, "0% chance mutes every note");
    }

    // ratchets: every hit is played
    {
        auto pat = proc->getPattern();
        for (auto& n : pat.notes)
        {
            n.probability = 100;
            n.ratchet = 3;
            n.slide = false;
        }
        proc->setPattern (pat);
        pump (100);
        ph.playing = false; run (*proc, ph, 0.1); ph.playing = true; ph.ppq = 0;
        const auto rr = run (*proc, ph, pat.bars * 4 - 0.01);
        std::printf ("  ratchet x3: %d note-ons for %d notes\n", rr.noteOns, (int) pat.notes.size());
        EXPECT (rr.noteOns >= (int) pat.notes.size() * 3 - 1 && rr.noteOns <= (int) pat.notes.size() * 3 + 1, "x3 repeats play three hits per note");
        pat.notes.front().probability = 75;
        pat.notes.front().ratchet = 2;
        proc->setPattern (pat);
    }

    // slides exported as pitch bend
    {
        auto pat = proc->getPattern();
        for (auto& n : pat.notes)
            n.ratchet = 1;
        pat.notes[0].slide = true; // into a different pitch
        pat.notes[1].degree = pat.notes[0].degree + 2;
        pat.notes[1].octave = pat.notes[0].octave;
        proc->setPattern (pat);
        setParam (*proc, "slideExport", 2.f); // range 12
        MidiFile mf;
        const auto bytes = proc->currentMidiBytes();
        MemoryInputStream in (bytes.data(), bytes.size(), false);
        EXPECT (mf.readFrom (in), "pitch-bend export parses");
        int bendsSeen = 0, lastBend = -1;
        for (const auto* ev : *mf.getTrack (0))
            if (ev->message.isPitchWheel())
            {
                ++bendsSeen;
                lastBend = ev->message.getPitchWheelValue();
            }
        EXPECT (bendsSeen > 2 && lastBend == 8192, "slides become pitch-bend ramps that end centred");
        setParam (*proc, "slideExport", 0.f);
        const auto plain = proc->currentMidiBytes();
        MidiFile mf2;
        MemoryInputStream in2 (plain.data(), plain.size(), false);
        mf2.readFrom (in2);
        int bends2 = 0;
        for (const auto* ev : *mf2.getTrack (0))
            bends2 += ev->message.isPitchWheel() ? 1 : 0;
        EXPECT (bends2 == 0, "legato export writes no pitch bend");
        pat.notes.back().probability = 35;
        pat.notes.back().ratchet = 4;
        proc->setPattern (pat);
    }

    // state round trip
    MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<BasslineProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    pump (400); // timers must not overwrite the restored pattern
    EXPECT (proc2->getPattern() == proc->getPattern(), "state restores pattern (incl. chance and repeats)");
    EXPECT (proc2->slotUsed (2), "state restores slots");
    EXPECT (proc2->currentGenParams().style == 7, "state restores parameters");

    // MIDI export
    const auto f = proc->exportMidiToTempFile();
    EXPECT (f.existsAsFile() && f.getSize() > 30, "drag-export writes a .mid file");
    {
        MidiFile mf;
        FileInputStream in (f);
        EXPECT (mf.readFrom (in) && mf.getNumTracks() == 1, "exported .mid parses");
        int ons = 0;
        for (const auto* ev : *mf.getTrack (0))
            ons += ev->message.isNoteOn() ? 1 : 0;
        EXPECT (ons == (int) bw::render (proc->getPattern(), proc->currentRenderParams()).size(),
                "exported .mid contains every note and repeat");
        std::printf ("  exported: %s\n", f.getFileName().toRawUTF8());
    }

    // transport stop -> no hanging notes
    ph.playing = false;
    AudioBuffer<float> buf (2, 512);
    MidiBuffer midi;
    proc->processBlock (buf, midi);
    ph.playing = true;

    // editor snapshot
    for (int st : { 0, 9, 6 })
    {
        setParam (*proc, "style", (float) st);
        setParam (*proc, "bars", st == 6 ? 3.f : 1.f); // acid at 8 bars shows paging
        pump (200);
        ph.playing = true;
        run (*proc, ph, 3);
        proc->storeSlot (1); // show an active slot in the capture
        if (st != 0) // show chance and repeats in the captures
        {
            auto pat = proc->getPattern();
            for (size_t i = 0; i < pat.notes.size(); ++i)
            {
                if (i % 4 == 1) pat.notes[i].probability = 50;
                if (i % 5 == 2) pat.notes[i].ratchet = st == 9 ? 3 : 2;
            }
            proc->setPattern (pat);
        }
        proc->setLaneMode (st == 9 ? 2 : st == 6 ? 1 : 0);
        std::unique_ptr<AudioProcessorEditor> ed (proc->createEditor());
        ed->setVisible (true);
        pump (300);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto png = outDir.getChildFile ("editor_style" + String (st) + ".png");
        png.deleteFile();
        PNGImageFormat fmt;
        if (auto os = png.createOutputStream())
            fmt.writeImageToStream (img, *os);
        EXPECT (png.getSize() > 1000, "editor renders");
    }

    proc->setPlayHead (nullptr);
    std::printf ("%s (%d failures)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
