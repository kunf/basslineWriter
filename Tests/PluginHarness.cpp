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

    // state round trip
    MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<BasslineProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    pump (400); // timers must not overwrite the restored pattern
    EXPECT (proc2->getPattern() == proc->getPattern(), "state restores pattern");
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
        EXPECT (ons == (int) proc->getPattern().notes.size(), "exported .mid contains every note");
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
