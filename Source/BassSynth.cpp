#include "BassSynth.h"

#include <algorithm>

namespace
{
constexpr float kPi = 3.14159265358979f;
}

const char* BassSynth::soundName (int s)
{
    static const char* names[] = { "Sub", "808", "Reese", "Acid 303", "Pluck", "Rubber (Tech House)" };
    return names[std::clamp (s, 0, (int) NumSounds - 1)];
}

const BassSynth::Preset& BassSynth::preset (int sound)
{
    //                         sine  saw   sq    reese  cutoff  envAmt fDec  reso  aDec  sus   rel   pEnv  drive
    static const Preset presets[] = {
        /* Sub    */ { 1.0f, 0.0f, 0.0f, 0.0f, 900.f, 0.0f, 0.2f, 0.0f, 0.6f, 1.0f, 0.03f, 0.0f, 0.15f },
        /* 808    */ { 1.0f, 0.0f, 0.0f, 0.0f, 1200.f, 0.0f, 0.2f, 0.0f, 1.6f, 0.0f, 0.08f, 7.0f, 0.45f },
        /* Reese  */ { 0.5f, 0.0f, 0.0f, 0.7f, 700.f, 0.8f, 0.4f, 0.25f, 0.6f, 1.0f, 0.05f, 0.0f, 0.35f },
        /* Acid   */ { 0.0f, 0.9f, 0.0f, 0.0f, 280.f, 5.0f, 0.18f, 0.8f, 0.4f, 0.7f, 0.02f, 0.0f, 0.4f },
        /* Pluck  */ { 0.4f, 0.4f, 0.4f, 0.0f, 350.f, 4.0f, 0.12f, 0.3f, 0.25f, 0.15f, 0.04f, 0.0f, 0.2f },
        /* Rubber */ { 0.6f, 0.45f, 0.25f, 0.0f, 320.f, 3.0f, 0.16f, 0.35f, 0.45f, 0.6f, 0.03f, 0.5f, 0.3f },
    };
    return presets[std::clamp (sound, 0, (int) NumSounds - 1)];
}

void BassSynth::prepare (double sampleRate)
{
    sr = sampleRate;
    reset();
}

void BassSynth::reset()
{
    numHeld = 0;
    currentNote = -1;
    ampStage = Idle;
    amp = filterEnv = pitchEnv = 0.f;
    ic1 = ic2 = dcX = dcY = 0.f;
}

void BassSynth::allNotesOff()
{
    numHeld = 0;
    currentNote = -1;
    if (ampStage != Idle)
        ampStage = Release;
}

static float noteToHz (float note) { return 440.f * std::pow (2.f, (note - 69.f) / 12.f); }

void BassSynth::startNote (int note, int velocity, bool legato)
{
    currentNote = note;
    targetFreq = noteToHz ((float) note);
    accent = velocity >= 115 ? 1.f : 0.f;

    if (! legato)
    {
        freq = targetFreq;
        velGain = 0.45f + 0.55f * (float) velocity / 127.f;
        ampStage = Attack;
        filterEnv = 1.f;
        pitchEnv = 1.f;
        if (amp < 0.001f)
            phase1 = phase2 = phase3 = subPhase = 0.f;
    }
    else
    {
        // 303 style: an accented slide re-kicks the filter a little
        if (accent > 0.f)
            filterEnv = std::max (filterEnv, 0.6f);
    }
}

void BassSynth::noteOn (int note, int velocity)
{
    const bool legato = numHeld > 0 && ampStage != Idle && ampStage != Release;
    for (int i = 0; i < numHeld; ++i)
        if (held[(size_t) i] == note)
        {
            // re-trigger of a held note: move it to the top
            std::rotate (held.begin() + i, held.begin() + i + 1, held.begin() + numHeld);
            held[(size_t) numHeld - 1] = note;
            startNote (note, velocity, false);
            return;
        }
    if (numHeld < (int) held.size())
        held[(size_t) numHeld++] = note;
    startNote (note, velocity, legato);
}

void BassSynth::noteOff (int note)
{
    int idx = -1;
    for (int i = 0; i < numHeld; ++i)
        if (held[(size_t) i] == note)
            idx = i;
    if (idx < 0)
        return;
    std::rotate (held.begin() + idx, held.begin() + idx + 1, held.begin() + numHeld);
    --numHeld;

    if (note != currentNote)
        return;
    if (numHeld > 0)
    {
        currentNote = held[(size_t) numHeld - 1];
        targetFreq = noteToHz ((float) currentNote);
    }
    else
    {
        ampStage = Release;
    }
}

float BassSynth::polyBlep (float t, float dt)
{
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.f;
    }
    if (t > 1.f - dt)
    {
        t = (t - 1.f) / dt;
        return t * t + t + t + 1.f;
    }
    return 0.f;
}

float BassSynth::nextSample()
{
    const Preset& p = preset (params.sound);
    const float fs = (float) sr;

    // --- glide (exponential in pitch)
    const float glideS = std::max (0.0005f, params.glideMs * 0.001f);
    const float gCoef = 1.f - std::exp (-1.f / (glideS * 0.35f * fs));
    freq *= std::pow (targetFreq / freq, gCoef);

    // --- envelopes
    const float decayScale = 0.25f + params.decay * 1.75f;
    switch (ampStage)
    {
        case Attack:
            amp += 1.f / (0.002f * fs);
            if (amp >= 1.f) { amp = 1.f; ampStage = Decay; }
            break;
        case Decay:
        {
            const float c = std::exp (-1.f / (p.ampDecayS * decayScale * fs));
            amp = p.sustain + (amp - p.sustain) * c;
            break;
        }
        case Release:
            amp *= std::exp (-1.f / (p.releaseS * fs));
            if (amp < 0.0001f) { amp = 0.f; ampStage = Idle; }
            break;
        case Idle: break;
    }
    filterEnv *= std::exp (-1.f / (p.filterDecayS * decayScale * fs));
    pitchEnv *= std::exp (-1.f / (0.018f * fs));

    if (ampStage == Idle)
        return 0.f;

    // --- oscillators
    const float f = freq * std::pow (2.f, p.pitchEnvSemis * pitchEnv / 12.f);
    const float dt1 = std::min (0.45f, f / fs);
    const float dt2 = std::min (0.45f, f * 1.0075f / fs);
    const float dt3 = std::min (0.45f, f * 0.9925f / fs);

    float s = 0.f;
    s += p.sine * std::sin (2.f * kPi * subPhase);
    if (p.saw > 0.f)
        s += p.saw * (2.f * phase1 - 1.f - polyBlep (phase1, dt1));
    if (p.square > 0.f)
    {
        float sq = phase1 < 0.5f ? 1.f : -1.f;
        sq += polyBlep (phase1, dt1);
        float t2 = phase1 + 0.5f;
        if (t2 >= 1.f) t2 -= 1.f;
        sq -= polyBlep (t2, dt1);
        s += p.square * sq;
    }
    if (p.detunedSaws > 0.f)
    {
        s += p.detunedSaws * 0.5f * (2.f * phase2 - 1.f - polyBlep (phase2, dt2));
        s += p.detunedSaws * 0.5f * (2.f * phase3 - 1.f - polyBlep (phase3, dt3));
    }

    subPhase += dt1; if (subPhase >= 1.f) subPhase -= 1.f;
    phase1 += dt1;   if (phase1 >= 1.f) phase1 -= 1.f;
    phase2 += dt2;   if (phase2 >= 1.f) phase2 -= 1.f;
    phase3 += dt3;   if (phase3 >= 1.f) phase3 -= 1.f;

    // --- filter (TPT state-variable low-pass)
    const float toneMul = std::pow (2.f, (params.tone - 0.5f) * 5.f);
    const float envOct = p.envAmount * filterEnv * (1.f + 0.6f * accent);
    float cutoff = p.cutoffHz * toneMul * std::pow (2.f, envOct);
    cutoff = std::clamp (cutoff, 30.f, 0.45f * fs);
    const float res = std::clamp (p.reso * 0.6f + params.resonance * 0.5f, 0.f, 0.96f);
    const float g = std::tan (kPi * cutoff / fs);
    const float k = 2.f - 2.f * res;
    const float a1 = 1.f / (1.f + g * (g + k));
    const float a2 = g * a1;
    const float a3 = g * a2;
    const float v3 = s - ic2;
    const float v1 = a1 * ic1 + a2 * v3;
    const float v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2.f * v1 - ic1;
    ic2 = 2.f * v2 - ic2;
    float y = v2;

    // --- drive
    const float drv = 1.f + (p.drive + params.drive) * 6.f;
    y = std::tanh (y * drv) / std::tanh (drv) ;

    // --- DC blocker
    const float out = y - dcX + 0.995f * dcY;
    dcX = y;
    dcY = out;

    return out * amp * velGain * (1.f + 0.25f * accent);
}

void BassSynth::render (float* left, float* right, int numSamples)
{
    const float lvl = params.level * 0.5f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float s = nextSample() * lvl;
        left[i] += s;
        if (right != nullptr)
            right[i] += s;
    }
}
