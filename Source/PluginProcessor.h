#pragma once

#include "BassSynth.h"
#include "core/Generator.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <optional>

/**
    Bassline Writer: a VST3 / AU instrument that writes tech house & trap basslines.

    In Ableton Live the plugin is loaded as an instrument. It
      - plays the bassline through its built-in mono bass synth (host-synced),
      - sends the same notes out as MIDI (route another track's "MIDI From" to it),
      - lets you drag the pattern straight into a clip slot as a .mid file.
*/
class BasslineProcessor : public juce::AudioProcessor,
                          private juce::Timer
{
public:
    BasslineProcessor();
    ~BasslineProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Message-thread API used by the editor.
    void generateNew();               // new seed, honours locks
    void mutatePattern();             // small variation
    void regenerateSameSeed();        // re-roll with current settings & seed
    bool undo();
    bool redo();
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }

    void storeSlot (int slot);
    bool recallSlot (int slot);
    bool slotUsed (int slot) const { return slots[(size_t) slot].has_value(); }

    void setPattern (const bw::Pattern& p, bool pushUndo = true); // e.g. piano-roll edits
    const bw::Pattern& getPattern() const { return pattern; }
    uint64_t getSeed() const { return seed; }

    bw::GenParams currentGenParams() const;
    bw::RenderParams currentRenderParams() const;

    /** Writes the current pattern as a .mid file into a temp folder and returns it. */
    juce::File exportMidiToTempFile();
    juce::String suggestedFileName() const;
    std::vector<uint8_t> currentMidiBytes() const;

    double getPlayheadTick() const { return playheadTick.load(); } // <0 when stopped
    int getTranspose() const { return transpose.load(); }
    int getPatternVersion() const { return patternVersion.load(); }

    juce::AudioProcessorValueTreeState apvts;

    static juce::StringArray styleNames();
    static juce::StringArray scaleNames();
    static juce::StringArray keyNames();
    static juce::StringArray progressionNames();
    static juce::StringArray soundNames();
    static const juce::StringArray barChoices;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void publishEvents();              // message thread -> audio thread
    void applyStyleDefaults (int styleIndex);
    void pushUndo();

    int choice (const char* id) const;
    float value (const char* id) const;
    bool flag (const char* id) const;

    // ---- message-thread state
    bw::Pattern pattern;
    uint64_t seed = 1;
    std::vector<bw::Pattern> undoStack, redoStack;
    std::array<std::optional<bw::Pattern>, 8> slots;
    std::atomic<int> patternVersion { 0 };

    // change detection (timer)
    juce::String lastGenSignature, lastRenderSignature;
    int lastStyle = -1;
    int pendingRegenCountdown = -1;

    // ---- audio-thread hand-over
    struct Event
    {
        int tick;
        int pitch;   // un-transposed
        int velocity; // 0 = note off
    };
    static constexpr int kMaxEvents = 2048;
    struct EventList
    {
        std::array<Event, kMaxEvents> events;
        int count = 0;
        int loopTicks = bw::kTicksPerBar * 2;
    };
    EventList pending, active;
    juce::SpinLock eventLock;
    bool pendingDirty = false;

    // ---- audio-thread state
    BassSynth synth;
    double sampleRate = 44100.0;
    bool wasPlaying = false;
    double expectedTick = -1.0;
    double previewTick = 0.0;
    std::array<int, 128> soundingPitch {}; // base pitch -> transposed pitch sounding (-1 = off)
    std::atomic<double> playheadTick { -1.0 };
    std::atomic<int> transpose { 0 };
    std::atomic<double> lastBpm { 125.0 };

    void allNotesOff (juce::MidiBuffer& out, int samplePos);
    void handleIncomingMidi (const juce::MidiBuffer& in);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BasslineProcessor)
};
