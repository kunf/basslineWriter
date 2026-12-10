#pragma once

#include <array>
#include <cmath>

/** Small monophonic bass synth used to audition patterns inside the plugin.
    Overlapping notes glide (legato), exactly like a 303 / 808 slide. */
class BassSynth
{
public:
    enum Sound { Sub = 0, EightOhEight, Reese, Acid, Pluck, Rubber, NumSounds };
    static const char* soundName (int s);

    struct Params
    {
        int sound = Rubber;
        float tone = 0.5f;      // 0..1 filter brightness offset
        float resonance = 0.3f; // 0..1
        float drive = 0.3f;     // 0..1
        float glideMs = 80.f;
        float decay = 0.5f;     // 0..1 scales envelope decays
        float level = 0.8f;     // linear gain
    };

    void prepare (double sampleRate);
    void setParams (const Params& p) { params = p; }
    void noteOn (int note, int velocity);
    void noteOff (int note);
    void allNotesOff();
    void reset();
    /** Adds into the buffers. */
    void render (float* left, float* right, int numSamples);

private:
    struct Preset
    {
        float sine, saw, square, detunedSaws;
        float cutoffHz, envAmount, filterDecayS, reso;
        float ampDecayS, sustain, releaseS;
        float pitchEnvSemis, drive;
    };
    static const Preset& preset (int sound);

    float nextSample();
    void startNote (int note, int velocity, bool legato);
    static float polyBlep (float t, float dt);

    Params params;
    double sr = 44100.0;

    std::array<int, 16> held {};
    int numHeld = 0;
    int currentNote = -1;

    float freq = 55.f, targetFreq = 55.f;
    float phase1 = 0, phase2 = 0, phase3 = 0, subPhase = 0;
    float velGain = 1.f, accent = 0.f;

    enum Stage { Idle, Attack, Decay, Release } ampStage = Idle;
    float amp = 0.f, filterEnv = 0.f, pitchEnv = 0.f;

    float ic1 = 0, ic2 = 0; // SVF state
    float dcX = 0, dcY = 0;
};
