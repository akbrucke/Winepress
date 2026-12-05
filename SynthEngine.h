#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <chowdsp_wdf/chowdsp_wdf.h>
#include "Microtuning.h"
#include <array>
#include <cmath>
#include <random>
#include <algorithm>
#include <vector>

namespace WinepressDSP
{
    enum ModDest : int
    {
        DestOff = 0,
        DestOsc1Pitch,
        DestOsc2Pitch,
        DestAllPitch,
        DestOsc1Shape,
        DestOsc2Shape,
        DestOsc1Bias,
        DestOsc2Bias,
        DestFilterCutoff,
        DestFilterRes,
        DestAmpLevel,
        DestSpread,
        kNumModDests
    };

    struct LfoParams
    {
        bool  sync     = false;
        float rateHz   = 1.2f;
        int   syncIdx  = 3;
        float shape    = 0.33f;
        float noisePct = 20.0f;
    };

    struct ModNodeParams
    {
        int   dest   = DestOff;
        float depth  = 0.0f;
        float slewMs = 15.0f;
    };

    struct GlobalParams
    {
        int   voiceLimit      = 8;
        float variacVolts     = 120.0f;
        bool  osc1On          = true;
        float osc1Shape       = 0.5f;
        float osc1Bias        = 0.15f;
        float osc1Level       = 0.8f;
        float osc1Drive       = 0.0f;
        bool  osc2On          = true;
        float osc2Shape       = 0.5f;
        float osc2Semi        = 0.0f;
        float osc2Detune      = 6.0f;
        float osc2Bias        = 0.15f;
        float osc2Level       = 0.8f;
        bool  subOn           = true;
        float subLevel        = 0.25f;
        float filterCutoff    = 1800.0f;
        float filterRes       = 0.25f;
        float filterEnvAmt    = 0.45f;
        float filterKeyTrack  = 0.5f;
        bool  filter24dB      = true;
        float ampA = 0.015f, ampD = 0.35f, ampS = 0.75f, ampR = 0.45f;
        float fltA = 0.025f, fltD = 0.45f, fltS = 0.25f, fltR = 0.50f;
        float glideTime       = 0.01f;
        float spreadPct       = 65.0f;
        float tolerancePct    = 35.0f;
        float rectifierSagPct = 40.0f;
        float masterGainDb    = -4.0f;
        bool  agedVoicing     = false;
        double hostBpm        = 120.0;

        std::array<LfoParams, 2>     lfos {};
        std::array<ModNodeParams, 4> modNodes {};
    };

    struct ModBusValues
    {
        std::array<float, kNumModDests> vals {};
        void clear() { vals.fill (0.0f); }
    };

    class DirtyLFO
    {
    public:
        void init (unsigned int seed)
        {
            rng.seed (seed);
            shValue = dist (rng);
        }

        void prepare (double sr)
        {
            sampleRate = std::max (1.0, sr);
            phase = 0.0f;
            pinkState = 0.0f;
            whiteLpState = 0.0f;
        }

        float process (const LfoParams& lp, double hostBpm, float starvation, float mainsRipple)
        {
            float freq = lp.rateHz;
            if (lp.sync)
            {
                constexpr float beats[8] = { 4.0f, 2.0f, 1.5f, 1.0f, 0.75f, 0.5f, 0.3333333f, 0.25f };
                const int idx = juce::jlimit (0, 7, lp.syncIdx);
                const float bps = static_cast<float> (std::max (20.0, hostBpm)) / 60.0f;
                freq = bps / beats[idx];
            }

            const float dt = juce::jlimit (0.000001f, 0.25f, freq / static_cast<float> (sampleRate));
            phase += dt;
            if (phase >= 1.0f)
            {
                phase -= 1.0f;
                shValue = dist (rng);
            }

            float cleanWave = 0.0f;
            if (lp.shape <= 0.3333f)
            {
                const float b = lp.shape * 3.0f;
                const float tri = 1.0f - 4.0f * std::abs (std::round (phase - 0.25f) - (phase - 0.25f));
                const float sinW = std::sin (phase * juce::MathConstants<float>::twoPi);
                cleanWave = tri * (1.0f - b) + sinW * b;
            }
            else if (lp.shape <= 0.6666f)
            {
                const float b = (lp.shape - 0.3333f) * 3.0f;
                const float sinW = std::sin (phase * juce::MathConstants<float>::twoPi);
                const float saw  = 2.0f * phase - 1.0f;
                cleanWave = sinW * (1.0f - b) + saw * b;
            }
            else
            {
                const float b = (lp.shape - 0.6666f) * 3.0f;
                const float saw = 2.0f * phase - 1.0f;
                const float sqSh = 0.6f * (phase < 0.5f ? 1.0f : -1.0f) + 0.4f * shValue;
                cleanWave = saw * (1.0f - b) + sqSh * b;
            }

            // Band-limit thermal noise to sub-audio CV drift (~85 Hz) so Slew = 0 ms never leaks white noise
            const float white = dist (rng);
            const float noiseCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 85.0f / static_cast<float> (sampleRate));
            whiteLpState += noiseCoeff * (white - whiteLpState);
            pinkState = 0.985f * pinkState + 0.015f * whiteLpState;

            const float baseNoise = lp.noisePct * 0.01f;
            const float totalNoiseAmt = juce::jlimit (0.0f, 1.25f, baseNoise * (0.45f + starvation * 1.45f) + starvation * 0.28f);
            const float dirtyComponent = (pinkState * 4.5f + whiteLpState * 0.65f) * totalNoiseAmt
                                       + mainsRipple * (8.0f + starvation * 22.0f);

            return juce::jlimit (-1.35f, 1.35f, cleanWave + dirtyComponent);
        }

    private:
        double sampleRate = 48000.0;
        float phase = 0.0f;
        float pinkState = 0.0f;
        float whiteLpState = 0.0f;
        float shValue = 0.0f;
        std::mt19937 rng { 44100u };
        std::uniform_real_distribution<float> dist { -1.0f, 1.0f };
    };

    class AnalogADSR
    {
    public:
        enum class Stage { Idle, Attack, Decay, Sustain, Release };

        void setSampleRate (double sr) { sampleRate = std::max (1.0, sr); }

        void noteOn()  { stage = Stage::Attack; }
        void noteOff() { if (stage != Stage::Idle) stage = Stage::Release; }
        void reset()   { stage = Stage::Idle; value = 0.0f; slewState = 0.0f; }

        bool isActive() const noexcept { return stage != Stage::Idle; }
        float getValue() const noexcept { return slewState; }

        float process (float aSec, float dSec, float sLevel, float rSec,
                       float capScale, float railFactor, float starvation)
        {
            const float starvedInertia = 1.0f + starvation * 0.45f;
            const float effectiveScale = (capScale * starvedInertia) / juce::jlimit (0.50f, 1.0f, railFactor);

            auto calcCoeff = [&] (float timeSec) -> float
            {
                const float t = std::max (0.0015f, timeSec * effectiveScale);
                return 1.0f - std::exp (-1.0f / (t * static_cast<float> (sampleRate)));
            };

            switch (stage)
            {
                case Stage::Idle:
                    value = 0.0f;
                    break;

                case Stage::Attack:
                {
                    const float c = calcCoeff (aSec * 0.72f);
                    value += c * (1.24f - value);
                    if (value >= 1.0f)
                    {
                        value = 1.0f;
                        stage = Stage::Decay;
                    }
                    break;
                }

                case Stage::Decay:
                {
                    const float c = calcCoeff (dSec);
                    value += c * (sLevel - value);
                    if (std::abs (value - sLevel) < 0.0005f)
                    {
                        value = sLevel;
                        stage = Stage::Sustain;
                    }
                    break;
                }

                case Stage::Sustain:
                {
                    const float c = calcCoeff (0.06f);
                    value += c * (sLevel - value);
                    break;
                }

                case Stage::Release:
                {
                    const float c = calcCoeff (rSec * (1.0f + (1.0f - railFactor) * 0.35f));
                    value += c * (-0.002f - value);
                    if (value <= 0.0f)
                    {
                        value = 0.0f;
                        stage = Stage::Idle;
                    }
                    break;
                }
            }

            const float slewMs = 0.8f + (1.0f - railFactor) * 14.0f + starvation * 8.0f;
            const float slewCoeff = 1.0f - std::exp (-1.0f / ((slewMs * 0.001f) * static_cast<float> (sampleRate)));
            slewState += slewCoeff * (value - slewState);

            return slewState;
        }

    private:
        double sampleRate = 48000.0;
        Stage stage = Stage::Idle;
        float value = 0.0f;
        float slewState = 0.0f;
    };

    class PolyphaseHalfBand2x
    {
    public:
        void reset()
        {
            s0a = s0b = s1a = s1b = 0.0f;
            d0a = d0b = d1a = d1b = 0.0f;
            lastEven = 0.0f;
        }

        // Upsamples 1 base-rate sample into 2 oversampled sub-samples (os0, os1)
        inline void upsample (float x, float& os0, float& os1) noexcept
        {
            float y0 = 0.161758f * (x - s0a) + s0a;
            s0a = x - 0.161758f * (x - s0a);
            float out0 = 0.733029f * (y0 - s0b) + s0b;
            s0b = y0 - 0.733029f * (y0 - s0b);

            float y1 = 0.412185f * (x - s1a) + s1a;
            s1a = x - 0.412185f * (x - s1a);
            float out1 = 0.903577f * (y1 - s1b) + s1b;
            s1b = y1 - 0.903577f * (y1 - s1b);

            os0 = out0;
            os1 = out1;
        }

        // Downsamples 2 oversampled sub-samples (os0, os1) back to 1 base-rate sample
        inline float downsample (float os0, float os1) noexcept
        {
            float y0 = 0.161758f * (os0 - d0a) + d0a;
            d0a = os0 - 0.161758f * (os0 - d0a);
            float out0 = 0.733029f * (y0 - d0b) + d0b;
            d0b = y0 - 0.733029f * (y0 - d0b);

            float y1 = 0.412185f * (lastEven - d1a) + d1a;
            d1a = lastEven - 0.412185f * (lastEven - d1a);
            float out1 = 0.903577f * (y1 - d1b) + d1b;
            d1b = y1 - 0.903577f * (y1 - d1b);

            lastEven = os1;
            return 0.5f * (out0 + out1);
        }

    private:
        float s0a = 0.0f, s0b = 0.0f, s1a = 0.0f, s1b = 0.0f;
        float d0a = 0.0f, d0b = 0.0f, d1a = 0.0f, d1b = 0.0f;
        float lastEven = 0.0f;
    };

    class WDFLadderFilter
    {
    public:
        void setSampleRate (double sr)
        {
            baseSampleRate = std::max (1.0, sr);
            osSampleRate   = baseSampleRate * 2.0;

            c1.prepare (static_cast<float> (osSampleRate));
            c2.prepare (static_cast<float> (osSampleRate));
            c3.prepare (static_cast<float> (osSampleRate));
            c4.prepare (static_cast<float> (osSampleRate));
            cIn.prepare (static_cast<float> (osSampleRate));
            rIn.setResistanceValue (120.0f);

            smoothCoeff = 1.0f - std::exp (-1.0f / (0.0025f * static_cast<float> (baseSampleRate)));
            smoothFc    = 1000.0f;
            smoothRes   = 0.0f;
            smoothRail  = 1.0f;
            lastVt      = -1.0f;

            updateComponents (smoothFc, smoothRail);
        }

        void reset()
        {
            hb2x.reset();
            c1.reset();
            c2.reset();
            c3.reset();
            c4.reset();
            cIn.reset();
            fbState    = 0.0f;
            smoothFc   = targetFc;
            smoothRes  = targetRes;
            smoothRail = targetRail;
            snapNext   = true;
        }

        float process (float input, float cutoffHz, float resonance, bool is24dB, float railHeadroom)
        {
            const float nyquist = static_cast<float> (baseSampleRate) * 0.45f;
            targetFc   = juce::jlimit (20.0f, nyquist, cutoffHz);
            targetRes  = juce::jlimit (0.0f, 1.0f, resonance);
            targetRail = juce::jlimit (0.45f, 1.0f, railHeadroom);

            if (snapNext)
            {
                smoothFc   = targetFc;
                smoothRes  = targetRes;
                smoothRail = targetRail;
                snapNext   = false;
            }
            else
            {
                smoothFc   += smoothCoeff * (targetFc   - smoothFc);
                smoothRes  += smoothCoeff * (targetRes  - smoothRes);
                smoothRail += smoothCoeff * (targetRail - smoothRail);
            }

            updateComponents (smoothFc, smoothRail);

            const float hfTaper = juce::jlimit (0.55f, 1.0f, 1.0f - std::max (0.0f, smoothFc - 3200.0f) / 16000.0f);
            const float k       = juce::jlimit (0.0f, 3.92f, smoothRes * 3.92f * hfTaper);
            const float comp    = 1.0f + 0.36f * smoothRes * hfTaper;

            float os0 = 0.0f, os1 = 0.0f;
            hb2x.upsample (input, os0, os1);

            const float y0 = tickWdfCore (os0, k, is24dB, comp);
            const float y1 = tickWdfCore (os1, k, is24dB, comp);

            return hb2x.downsample (y0, y1);
        }

    private:
        using Resistor  = chowdsp::wdft::ResistorT<float>;
        using Capacitor = chowdsp::wdft::CapacitorT<float>;
        using Series    = chowdsp::wdft::WDFSeriesT<float, Resistor, Capacitor>;
        using Inverter  = chowdsp::wdft::PolarityInverterT<float, Series>;
        using DiodePair = chowdsp::wdft::DiodePairT<float, Inverter>;

        double baseSampleRate = 48000.0;
        double osSampleRate   = 96000.0;
        PolyphaseHalfBand2x hb2x;
        float fbState = 0.0f;

        float smoothCoeff = 0.01f;
        float targetFc = 1000.0f, smoothFc = 1000.0f;
        float targetRes = 0.0f,   smoothRes = 0.0f;
        float targetRail = 1.0f,  smoothRail = 1.0f;
        float lastVt = -1.0f;
        bool snapNext = true;

        static constexpr float kCapFarads = 1.0e-7f; // 100 nF ladder capacitors

        // 4 reactive WDF RC-capacitor ladder stages + nonlinear differential-pair input clamp
        Resistor  rIn { 1500.0f };
        Capacitor cIn { kCapFarads };
        Series    sIn { rIn, cIn };
        Inverter  invIn { sIn };
        DiodePair diffPair { invIn, 2.52e-9f, 0.02585f };

        Resistor  r1 { 1500.0f };
        Capacitor c1 { kCapFarads };
        Series    s1 { r1, c1 };

        Resistor  r2 { 1500.0f };
        Capacitor c2 { kCapFarads };
        Series    s2 { r2, c2 };

        Resistor  r3 { 1500.0f };
        Capacitor c3 { kCapFarads };
        Series    s3 { r3, c3 };

        Resistor  r4 { 1500.0f };
        Capacitor c4 { kCapFarads };
        Series    s4 { r4, c4 };

        void updateComponents (float fc, float railHeadroom)
        {
            const float wd = juce::MathConstants<float>::pi * fc / static_cast<float> (osSampleRate);
            const float g  = std::tan (wd);
            const float R  = 1.0f / (2.0f * static_cast<float> (osSampleRate) * kCapFarads * std::max (1.0e-5f, g));

            r1.setResistanceValue (R);
            r2.setResistanceValue (R);
            r3.setResistanceValue (R);
            r4.setResistanceValue (R);

            const float vt = 0.02585f * juce::jlimit (0.45f, 1.0f, railHeadroom);
            if (std::abs (vt - lastVt) > 1.0e-5f)
            {
                diffPair.setDiodeParameters (2.52e-9f, vt, 1.0f);
                lastVt = vt;
            }
        }

        inline float tickWdfCore (float x, float k, bool is24dB, float comp) noexcept
        {
            const float diffIn = (x - k * fbState) * 0.18f;
            diffPair.incident (invIn.reflected());
            const float clamped = (diffIn + chowdsp::wdft::voltage<float> (cIn) * 0.35f) * 3.2f;
            invIn.incident (diffPair.reflected());
            cIn.incident (sIn.reflected());

            s1.incident (clamped);
            const float y1 = chowdsp::wdft::voltage<float> (c1);
            c1.incident (s1.reflected());

            s2.incident (y1);
            const float y2 = chowdsp::wdft::voltage<float> (c2);
            c2.incident (s2.reflected());

            s3.incident (y2);
            const float y3 = chowdsp::wdft::voltage<float> (c3);
            c3.incident (s3.reflected());

            s4.incident (y3);
            const float y4 = chowdsp::wdft::voltage<float> (c4);
            c4.incident (s4.reflected());

            fbState = 0.5f * (fbState + y4);

            return (is24dB ? y4 : y2) * comp;
        }
    };

    class WinepressVoice
    {
    public:
        struct Tolerances
        {
            float pitchCents   = 0.0f;
            float cutoffRatio  = 1.0f;
            float capTimeScale = 1.0f;
            float biasOffset   = 0.0f;
        };

        void initVoice (int index, unsigned int seed)
        {
            voiceIndex = index;
            std::mt19937 rng (seed + static_cast<unsigned int> (index * 7919));
            std::uniform_real_distribution<float> dist (-1.0f, 1.0f);

            tol.pitchCents   = dist (rng) * 14.0f;
            tol.cutoffRatio  = dist (rng) * 0.14f;
            tol.capTimeScale = dist (rng) * 0.16f;
            tol.biasOffset   = dist (rng) * 0.12f;

            driftPhase = (dist (rng) + 1.0f) * 3.14159f;
            driftRate  = 0.18f + (dist (rng) + 1.0f) * 0.22f;
        }

        void prepare (double sr)
        {
            sampleRate = std::max (1.0, sr);
            stealFadeCoeff = std::exp (-1.0f / (0.003f * static_cast<float> (sampleRate))); // 3 ms de-click tail
            ampEnv.setSampleRate (sampleRate);
            fltEnv.setSampleRate (sampleRate);
            filter.setSampleRate (sampleRate);
            reset();
        }

        void reset()
        {
            phase1 = phase2 = subPhase = 0.0f;
            millerLpState = outputLpState = 0.0f;
            dcIn = dcOut = 0.0f;
            lastOutput = 0.0f;
            stealTail = 0.0f;
            ampEnv.reset();
            fltEnv.reset();
            filter.reset();
            activeNote = -1;
            activeChannel = 0;
            velocity = 0.0f;
        }

        void noteOn (int midiNote, int midiChan, float startMidi, float mappedPitch, float vel, bool isSameNoteRetrigger = true)
        {
            const bool wasActive = ampEnv.isActive();

            if (! wasActive)
            {
                // Cold start from silence: clean phase and zeroed filter caps
                phase1 = phase2 = subPhase = 0.0f;
                millerLpState = outputLpState = 0.0f;
                dcIn = dcOut = 0.0f;
                stealTail = 0.0f;
                filter.reset();
                currentMidi = startMidi;
            }
            else if (! isSameNoteRetrigger)
            {
                // Stealing a voice from a DIFFERENT pitch: crossfade old output over 3 ms
                stealTail = lastOutput;
                filter.reset();
                currentMidi = startMidi;
            }
            // If wasActive && isSameNoteRetrigger: keep filter capacitors, phases,
            // currentMidi, and envelope slewState continuous so there is zero step jump.

            activeNote    = midiNote;
            activeChannel = midiChan;
            velocity      = vel;
            targetMidi    = mappedPitch;

            ampEnv.noteOn();
            fltEnv.noteOn();
            ageCounter = 0;
        }

        void noteOff()
        {
            ampEnv.noteOff();
            fltEnv.noteOff();
        }

        bool isActive() const noexcept { return ampEnv.isActive(); }
        int  getNote() const noexcept  { return activeNote; }
        uint64_t getAge() const noexcept { return ageCounter; }

        float renderSample (const GlobalParams& p, const ModBusValues& mod,
                            const WinepressTuning::MicrotuningEngine& tuning,
                            float pitchBendSemis, float bPlusNorm, float rippleVolts)
        {
            if (! ampEnv.isActive())
            {
                lastOutput = 0.0f;
                return 0.0f;
            }

            ++ageCounter;

            // Continuously track microtuning / MTS-ESP pitch updates
            if (activeNote >= 0)
                targetMidi = tuning.getMappedMidiNote (activeNote, activeChannel);

            const float tolNorm = p.tolerancePct * 0.01f;
            const float capScale = 1.0f + tol.capTimeScale * tolNorm;

            const float starvation = juce::jlimit (0.0f, 1.0f, (120.0f - p.variacVolts) / 55.0f);
            driftPhase += (driftRate * (1.0f + starvation * 2.5f)) / static_cast<float> (sampleRate);
            if (driftPhase > juce::MathConstants<float>::twoPi)
                driftPhase -= juce::MathConstants<float>::twoPi;

            const float thermalCents   = std::sin (driftPhase) * (1.5f + starvation * 15.0f);
            const float railDroopCents = (bPlusNorm - 1.0f) * (20.0f + starvation * 38.0f);
            const float rippleCents    = rippleVolts * (12.0f + starvation * 28.0f);

            const float starvedGlide = p.glideTime * capScale * (1.0f + starvation * 0.65f + (1.0f - bPlusNorm) * 0.5f);
            const float glideSec     = std::max (0.0005f, starvedGlide);
            const float glideCoeff   = 1.0f - std::exp (-1.0f / (glideSec * static_cast<float> (sampleRate)));
            currentMidi += glideCoeff * (targetMidi - currentMidi);

            const float modAllSemis  = mod.vals[DestAllPitch]  * 12.0f;
            const float modOsc1Semis = mod.vals[DestOsc1Pitch] * 12.0f + modAllSemis;
            const float modOsc2Semis = mod.vals[DestOsc2Pitch] * 12.0f + modAllSemis;

            const float baseNote   = currentMidi + pitchBendSemis
                                   + (tol.pitchCents * tolNorm + thermalCents + railDroopCents + rippleCents) * 0.01f;
            const float totalNote1 = baseNote + modOsc1Semis;
            const float totalNote2 = baseNote + p.osc2Semi + (p.osc2Detune * 0.01f) + modOsc2Semis;

            const float freq1 = 440.0f * std::pow (2.0f, (totalNote1 - 69.0f) / 12.0f);
            const float freq2 = 440.0f * std::pow (2.0f, (totalNote2 - 69.0f) / 12.0f);

            const float dt1 = juce::jlimit (0.00001f, 0.45f, freq1 / static_cast<float> (sampleRate));
            const float dt2 = juce::jlimit (0.00001f, 0.45f, freq2 / static_cast<float> (sampleRate));

            phase1 += dt1;
            if (phase1 >= 1.0f) phase1 -= 1.0f;

            phase2 += dt2;
            if (phase2 >= 1.0f) phase2 -= 1.0f;

            subPhase += dt1 * 0.5f;
            if (subPhase >= 1.0f) subPhase -= 1.0f;

            const float shape1 = juce::jlimit (0.0f, 1.0f, p.osc1Shape + mod.vals[DestOsc1Shape]);
            const float shape2 = juce::jlimit (0.0f, 1.0f, p.osc2Shape + mod.vals[DestOsc2Shape]);

            const float raw1 = p.osc1On ? generateMorphWave (phase1, dt1, shape1) : 0.0f;
            const float raw2 = p.osc2On ? generateMorphWave (phase2, dt2, shape2) : 0.0f;
            const float sub  = p.subOn  ? ((subPhase < 0.5f ? 1.0f : -1.0f) - polyBlep (subPhase, dt1 * 0.5f)
                                         + polyBlep (std::fmod (subPhase + 0.5f, 1.0f), dt1 * 0.5f))
                                        : 0.0f;

            const float railHeadroom = juce::jlimit (0.45f, 1.0f, bPlusNorm + rippleVolts * 0.5f);
            const float sagBiasShift = (1.0f - railHeadroom) * 0.25f;
            const float bias1 = juce::jlimit (-1.0f, 1.0f, p.osc1Bias + tol.biasOffset * tolNorm + sagBiasShift + mod.vals[DestOsc1Bias]);
            const float bias2 = juce::jlimit (-1.0f, 1.0f, p.osc2Bias - tol.biasOffset * tolNorm + sagBiasShift + mod.vals[DestOsc2Bias]);

            const float tube1 = p.osc1On ? shapeTriode (raw1 * p.osc1Level, bias1, railHeadroom, p.osc1Drive) : 0.0f;
            const float tube2 = p.osc2On ? shapeTriode (raw2 * p.osc2Level, bias2, railHeadroom, 0.0f) : 0.0f;

            const float rawMix = (tube1 + tube2 + sub * p.subLevel * 0.65f) * 0.42f;
            const float millerHz = 11500.0f - starvation * 4800.0f;
            const float millerCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * millerHz / static_cast<float> (sampleRate));
            millerLpState += millerCoeff * (rawMix - millerLpState);
            const float oscMix = millerLpState;

            const float aEnv = ampEnv.process (p.ampA, p.ampD, p.ampS, p.ampR, capScale, bPlusNorm, starvation);
            const float fEnv = fltEnv.process (p.fltA, p.fltD, p.fltS, p.fltR, capScale, bPlusNorm, starvation);

            const float keyOffsetSemis = (currentMidi - 60.0f) * p.filterKeyTrack;
            const float envSemis       = fEnv * p.filterEnvAmt * 48.0f;
            const float modCutoffSemis = mod.vals[DestFilterCutoff] * 48.0f;
            const float baseCutoff     = p.filterCutoff * (1.0f + tol.cutoffRatio * tolNorm) * railHeadroom;
            const float maxCeiling     = p.filter24dB ? 14500.0f : 11500.0f;
            const float modCutoff      = juce::jlimit (20.0f, maxCeiling,
                                                       baseCutoff * std::pow (2.0f, (keyOffsetSemis + envSemis + modCutoffSemis) / 12.0f));

            const float modRes = juce::jlimit (0.0f, 1.0f, p.filterRes + mod.vals[DestFilterRes]);

            const float filtered = filter.process (oscMix, modCutoff, modRes, p.filter24dB, railHeadroom);

            const float ampMod = juce::jlimit (0.0f, 1.5f, 1.0f + mod.vals[DestAmpLevel] * 0.85f);
            const float vcaOut = filtered * aEnv * ampMod * (0.35f + 0.65f * velocity) * railHeadroom;

            const float outLpHz = 14500.0f - starvation * 3500.0f;
            const float outLpCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * outLpHz / static_cast<float> (sampleRate));
            outputLpState += outLpCoeff * (vcaOut - outputLpState);

            constexpr float dcR = 0.9996f;
            const float clean = outputLpState - dcIn + dcR * dcOut;
            dcIn  = outputLpState;
            dcOut = clean;

            // Blend out any stolen-voice discontinuity over 3 ms
            const float out = clean + stealTail;
            stealTail *= stealFadeCoeff;
            if (std::abs (stealTail) < 1.0e-7f)
                stealTail = 0.0f;

            lastOutput = out;
            return out;
        }

    private:
        int voiceIndex = 0;
        double sampleRate = 48000.0;
        Tolerances tol;

        int activeNote = -1;
        int activeChannel = 0;
        float velocity = 0.0f;
        float currentMidi = -1.0f;
        float targetMidi  = 60.0f;
        uint64_t ageCounter = 0;

        float phase1 = 0.0f, phase2 = 0.0f, subPhase = 0.0f;
        float millerLpState = 0.0f, outputLpState = 0.0f;
        float driftPhase = 0.0f, driftRate = 0.25f;
        float dcIn = 0.0f, dcOut = 0.0f;
        float lastOutput = 0.0f;
        float stealTail = 0.0f;
        float stealFadeCoeff = 0.99f;

        AnalogADSR ampEnv;
        AnalogADSR fltEnv;
        WDFLadderFilter filter;

        static float polyBlep (float t, float dt)
        {
            if (t < dt)
            {
                t /= dt;
                return t + t - t * t - 1.0f;
            }
            if (t > 1.0f - dt)
            {
                t = (t - 1.0f) / dt;
                return t * t + t + t + 1.0f;
            }
            return 0.0f;
        }

        static float generateMorphWave (float t, float dt, float shape)
        {
            float saw = 2.0f * t - 1.0f - polyBlep (t, dt);

            if (shape <= 0.5f)
            {
                const float tri = 1.0f - 4.0f * std::abs (std::round (t - 0.25f) - (t - 0.25f));
                const float blend = shape * 2.0f;
                return tri * (1.0f - blend) + saw * blend;
            }
            else
            {
                const float blend = (shape - 0.5f) * 2.0f;
                const float pw = 0.5f - blend * 0.32f;
                float sq = (t < pw) ? 1.0f : -1.0f;
                sq += polyBlep (t, dt);
                sq -= polyBlep (std::fmod (t + (1.0f - pw), 1.0f), dt);
                return saw * (1.0f - blend) + sq * blend;
            }
        }

        static float shapeTriode (float x, float bias, float railHeadroom, float drive)
        {
            const float d = juce::jlimit (0.0f, 1.0f, drive);
            const float gain = (1.15f + d * d * 5.35f + d * 3.0f) / railHeadroom;

            const float effectiveBias = juce::jlimit (-1.5f, 1.5f, bias * (1.0f + d * 0.85f));
            const float bShift = effectiveBias * 0.55f;

            auto evalTriode = [] (float s) -> float
            {
                return (s >= 0.0f) ? (s / (1.0f + 0.55f * std::abs (s)))
                                   : (std::tanh (s * 0.85f) / 0.85f);
            };

            const float stage1 = evalTriode (x * gain + bShift) - evalTriode (bShift);

            const float clipGain = 1.0f + d * 1.45f;
            const float clipped  = std::tanh (stage1 * clipGain) / std::tanh (clipGain);
            const float makeup   = 1.0f + d * 0.42f;

            return clipped * railHeadroom * makeup;
        }
    };

    class WDFOutputStage
    {
    public:
        WDFOutputStage()
            : oversampler (2, 3, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false)
        {
        }

        void prepare (double baseSampleRate, int maxBlockSize = 4096)
        {
            const double osRate = baseSampleRate * 8.0;
            oversampler.initProcessing (static_cast<size_t> (std::max (64, maxBlockSize)));
            oversampler.reset();

            // Precompute transformer winding roll-off coefficients at 8x sample rate
            // Nominal (120 V): 11.5 kHz | Starved (65 V): 8.5 kHz
            const float coeffNom     = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 11500.0f / static_cast<float> (osRate));
            const float coeffStarved = 1.0f - std::exp (-juce::MathConstants<float>::twoPi *  8500.0f / static_cast<float> (osRate));

            for (int ch = 0; ch < 2; ++ch)
            {
                auto& st = channels[static_cast<size_t> (ch)];
                st.cCoupling.prepare (static_cast<float> (osRate));
                st.lPrimary.prepare (static_cast<float> (osRate));
                st.cCoupling.reset();
                st.lPrimary.reset();
                st.xfmrLpState    = 0.0f;
                st.lpCoeffNominal = coeffNom;
                st.lpCoeffStarved = coeffStarved;
                st.lastVt         = -1.0f;
                st.lastInductance = -1.0f;
            }
        }

        void processBlock (float* left, float* right,
                        const float* railCeilings, float starvation, bool agedVoicing, int numSamples)
        {
            if (numSamples <= 0)
                return;

            float* ptrs[2] = { left, right };
            juce::dsp::AudioBlock<float> baseBlock (ptrs, 2, static_cast<size_t> (numSamples));

            auto osBlock = oversampler.processSamplesUp (baseBlock);
            const float indH = 1.8f - starvation * 0.65f;

            for (int ch = 0; ch < 2; ++ch)
            {
                float* chData = osBlock.getChannelPointer (static_cast<size_t> (ch));
                auto& st      = channels[static_cast<size_t> (ch)];

                if (std::abs (indH - st.lastInductance) > 1.0e-4f)
                {
                    st.lPrimary.setInductanceValue (indH);
                    st.lastInductance = indH;
                }

                const float lpCoeff = agedVoicing
                                    ? (st.lpCoeffNominal + starvation * (st.lpCoeffStarved - st.lpCoeffNominal))
                                    : 1.0f;

                for (int i = 0; i < numSamples; ++i)
                {
                    const float railCeiling = railCeilings[i];
                    const float gridVt      = 0.032f * juce::jlimit (0.45f, 1.0f, railCeiling);

                    if (std::abs (gridVt - st.lastVt) > 1.0e-5f)
                    {
                        st.gridDiode.setDiodeParameters (1.5e-8f, gridVt, 1.0f);
                        st.lastVt = gridVt;
                    }

                    const int baseIdx = i * 8;
                    for (int s = 0; s < 8; ++s)
                        chData[baseIdx + s] = st.tickSample (chData[baseIdx + s], railCeiling, starvation, lpCoeff);
                }
            }

            oversampler.processSamplesDown (baseBlock);
        }

    private:
        struct ChannelCircuit
        {
            using Resistor   = chowdsp::wdft::ResistorT<float>;
            using Capacitor  = chowdsp::wdft::CapacitorT<float>;
            using Inductor   = chowdsp::wdft::InductorT<float>;
            using SeriesRC   = chowdsp::wdft::WDFSeriesT<float, Capacitor, Resistor>;
            using Inverter   = chowdsp::wdft::PolarityInverterT<float, SeriesRC>;
            using GridDiode  = chowdsp::wdft::DiodeT<float, Inverter>;
            using ParallelLR = chowdsp::wdft::WDFParallelT<float, Inductor, Resistor>;

            Capacitor cCoupling { 4.7e-7f };
            Resistor  rGrid     { 220000.0f };
            SeriesRC  sGrid     { cCoupling, rGrid };
            Inverter  invGrid   { sGrid };
            GridDiode gridDiode { invGrid, 1.5e-8f, 0.032f };

            Inductor   lPrimary { 1.8f };
            Resistor   rLoad    { 600.0f };
            ParallelLR pXfmr    { lPrimary, rLoad };

            float xfmrLpState    = 0.0f;
            float lpCoeffNominal = 0.17f;
            float lpCoeffStarved = 0.13f;
            float lastVt         = -1.0f;
            float lastInductance = -1.0f;

            inline float tickSample (float x, float railCeiling, float starvation, float lpCoeff) noexcept
            {
                const float gridDrive = (x * 0.45f) / railCeiling;
                gridDiode.incident (invGrid.reflected() + gridDrive);
                const float gridClipped = gridDrive - chowdsp::wdft::voltage<float> (cCoupling) * 0.55f;
                invGrid.incident (gridDiode.reflected());
                cCoupling.incident (sGrid.reflected());

                const float asym = (0.045f + starvation * 0.065f) * (gridClipped * gridClipped) / (1.0f + std::abs (gridClipped));
                const float plateOut = (std::tanh (gridClipped * 1.15f) / 1.15f + asym) * railCeiling * 2.15f;

                pXfmr.incident (plateOut);
                const float xfmrFlux = chowdsp::wdft::current<float> (lPrimary);
                const float coreSat  = std::tanh (xfmrFlux * (180.0f + starvation * 140.0f)) * (0.045f + starvation * 0.055f);
                lPrimary.incident (pXfmr.reflected());

                const float rawOut = plateOut - coreSat * railCeiling;
                xfmrLpState += lpCoeff * (rawOut - xfmrLpState);
                return xfmrLpState;
            }
        };

        juce::dsp::Oversampling<float> oversampler;
        std::array<ChannelCircuit, 2> channels;
    };

    class PolySynthEngine
    {
    public:
        static constexpr int kMaxVoices = 16;

        PolySynthEngine()
        {
            for (int i = 0; i < kMaxVoices; ++i)
                voices[static_cast<size_t> (i)].initVoice (i, 197409u);

            lfos[0].init (10139u);
            lfos[1].init (29173u);
        }

        void prepare (double sr, int maxBlockSize = 4096)
        {
            sampleRate = sr;
            bPlusRail = 1.0f;
            mainsPhase = 0.0f;
            pitchBendTarget = 0.0f;
            pitchBendSmoothed = 0.0f;
            outputStage.prepare (sr, maxBlockSize);
            railBuffer.assign (static_cast<size_t> (std::max (64, maxBlockSize)), 1.0f);
            nodeSlewStates.fill (0.0f);
            lastPlayedMidi = -1.0f;
            heldNotes.fill (false);
            for (auto& lfo : lfos)
                lfo.prepare (sr);
            for (auto& v : voices)
                v.prepare (sr);
        }

        void handleMidiMessage (const juce::MidiMessage& msg,
                                const WinepressTuning::MicrotuningEngine& tuning,
                                int voiceLimit, float glideTime)
        {
            if (msg.isNoteOn())
            {
                const int note = msg.getNoteNumber();
                const int chan = juce::jlimit (0, 15, msg.getChannel() - 1);
                if (tuning.isNoteFiltered (note, chan))
                    return;

                bool anyKeyHeld = false;
                for (bool held : heldNotes)
                {
                    if (held)
                    {
                        anyKeyHeld = true;
                        break;
                    }
                }

                if (note >= 0 && note < 128)
                    heldNotes[static_cast<size_t> (note)] = true;

                const float mappedPitch = tuning.getMappedMidiNote (note, chan);
                const float vel = msg.getFloatVelocity();
                const float startPitch = (anyKeyHeld && lastPlayedMidi > 0.0f && glideTime > 0.002f)
                                       ? lastPlayedMidi
                                       : mappedPitch;
                lastPlayedMidi = mappedPitch;

                // Retrigger existing active voice of the same pitch seamlessly
                for (int i = 0; i < voiceLimit; ++i)
                {
                    if (voices[static_cast<size_t> (i)].isActive()
                        && voices[static_cast<size_t> (i)].getNote() == note)
                    {
                        voices[static_cast<size_t> (i)].noteOn (note, chan, mappedPitch, mappedPitch, vel, true);
                        return;
                    }
                }

                int chosen = -1;
                for (int i = 0; i < voiceLimit; ++i)
                {
                    if (! voices[static_cast<size_t> (i)].isActive())
                    {
                        chosen = i;
                        break;
                    }
                }

                if (chosen < 0)
                {
                    uint64_t oldestAge = 0;
                    chosen = 0;
                    for (int i = 0; i < voiceLimit; ++i)
                    {
                        if (voices[static_cast<size_t> (i)].getAge() >= oldestAge)
                        {
                            oldestAge = voices[static_cast<size_t> (i)].getAge();
                            chosen = i;
                        }
                    }
                }

                voices[static_cast<size_t> (chosen)].noteOn (note, chan, startPitch, mappedPitch, vel);
            }
            else if (msg.isNoteOff())
            {
                const int note = msg.getNoteNumber();
                if (note >= 0 && note < 128)
                    heldNotes[static_cast<size_t> (note)] = false;

                for (int i = 0; i < kMaxVoices; ++i)
                {
                    if (voices[static_cast<size_t> (i)].isActive()
                        && voices[static_cast<size_t> (i)].getNote() == note)
                    {
                        voices[static_cast<size_t> (i)].noteOff();
                    }
                }
            }
            else if (msg.isPitchWheel())
            {
                const int raw = msg.getPitchWheelValue();
                pitchBendTarget = ((static_cast<float> (raw) - 8192.0f) / 8192.0f) * 2.0f;
            }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                for (auto& v : voices)
                    v.reset();
                heldNotes.fill (false);
                lastPlayedMidi = -1.0f;
            }
        }

        void renderPreOutputSample (const GlobalParams& p,
                                    const WinepressTuning::MicrotuningEngine& tuning,
                                    float& outL, float& outR, float& outRailCeiling)
        {
            const int activeLimit = juce::jlimit (1, kMaxVoices, p.voiceLimit);
            const float variacNorm = juce::jlimit (0.5f, 1.0f, p.variacVolts / 120.0f);
            const float starvation = juce::jlimit (0.0f, 1.0f, (120.0f - p.variacVolts) / 55.0f);
            const float sagAmt     = p.rectifierSagPct * 0.01f;

            mainsPhase += 60.0f / static_cast<float> (sampleRate);
            if (mainsPhase >= 1.0f)
                mainsPhase -= 1.0f;

            const float fullWavePhase = std::fmod (mainsPhase * 2.0f, 1.0f);
            const float rawRipple     = (1.0f - fullWavePhase) - 0.5f;
            const float railDroopAmt  = std::max (0.0f, 1.0f - bPlusRail);
            const float rippleDepth   = (0.0008f + starvation * 0.0085f + railDroopAmt * 0.012f) * (0.25f + 0.75f * sagAmt);
            const float rippleVolts   = rawRipple * rippleDepth;

            const float lfoOut[2] = {
                lfos[0].process (p.lfos[0], p.hostBpm, starvation, rippleVolts),
                lfos[1].process (p.lfos[1], p.hostBpm, starvation, rippleVolts)
            };

            ModBusValues modBus;
            modBus.clear();

            for (int n = 0; n < 4; ++n)
            {
                const auto& node = p.modNodes[static_cast<size_t> (n)];
                const float src  = lfoOut[n / 2];

                const float effectiveSlewMs = std::max (0.6f, node.slewMs);
                const float tauSec = effectiveSlewMs * 0.001f;
                const float coeff  = 1.0f - std::exp (-1.0f / (tauSec * static_cast<float> (sampleRate)));
                nodeSlewStates[static_cast<size_t> (n)] += coeff * (src - nodeSlewStates[static_cast<size_t> (n)]);

                if (node.dest > DestOff && node.dest < kNumModDests && std::abs (node.depth) > 0.0001f)
                    modBus.vals[static_cast<size_t> (node.dest)] += nodeSlewStates[static_cast<size_t> (n)] * node.depth;
            }

            const float effectiveSpread = juce::jlimit (0.0f, 100.0f, p.spreadPct + modBus.vals[DestSpread] * 100.0f);

            const float bendCoeff = 1.0f - std::exp (-1.0f / (0.004f * static_cast<float> (sampleRate)));
            pitchBendSmoothed += bendCoeff * (pitchBendTarget - pitchBendSmoothed);

            float sumL = 0.0f;
            float sumR = 0.0f;
            float totalCurrentDraw = 0.0f;

            for (int i = 0; i < activeLimit; ++i)
            {
                auto& v = voices[static_cast<size_t> (i)];
                if (! v.isActive())
                    continue;

                const float mono = v.renderSample (p, modBus, tuning, pitchBendSmoothed, bPlusRail, rippleVolts);
                totalCurrentDraw += std::abs (mono);

                const float pan = computeVoicePan (i, activeLimit, effectiveSpread);
                const float angle = (pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
                sumL += mono * std::cos (angle);
                sumR += mono * std::sin (angle);
            }

            const float targetRail = variacNorm * (1.0f - juce::jlimit (0.0f, 0.36f, totalCurrentDraw * 0.085f * sagAmt));

            const bool drooping = (targetRail < bPlusRail);
            const float timeSec = drooping ? 0.016f : (0.16f + sagAmt * 0.34f);
            const float coeff   = 1.0f - std::exp (-1.0f / (timeSec * static_cast<float> (sampleRate)));
            bPlusRail += coeff * (targetRail - bPlusRail);

            const float masterGain        = juce::Decibels::decibelsToGain (p.masterGainDb) * 2.0f;
            const float voiceHeadroomComp = (activeLimit > 8) ? 0.34f : 0.42f;

            outL           = sumL * masterGain * voiceHeadroomComp;
            outR           = sumR * masterGain * voiceHeadroomComp;
            outRailCeiling = juce::jlimit (0.48f, 1.0f, bPlusRail);
        }

        void processOutputBlock (float* left, float* right,
                              const float* railCeilings, float variacVolts, bool agedVoicing, int numSamples)
        {
            const float starvation = juce::jlimit (0.0f, 1.0f, (120.0f - variacVolts) / 55.0f);
            outputStage.processBlock (left, right, railCeilings, starvation, agedVoicing, numSamples);
        }

        float* getRailBufferData (int requiredSamples) noexcept
        {
            if (static_cast<int> (railBuffer.size()) < requiredSamples)
                railBuffer.resize (static_cast<size_t> (requiredSamples), 1.0f);
            return railBuffer.data();
        }

        float getCurrentBPlusVolts() const noexcept { return bPlusRail * 120.0f; }

        int countActiveVoices (int limit) const noexcept
        {
            int count = 0;
            for (int i = 0; i < limit; ++i)
                if (voices[static_cast<size_t> (i)].isActive())
                    ++count;
            return count;
        }

    private:
        double sampleRate = 48000.0;
        float bPlusRail = 1.0f;
        float mainsPhase = 0.0f;
        float pitchBendTarget = 0.0f;
        float pitchBendSmoothed = 0.0f;
        WDFOutputStage outputStage;
        std::vector<float> railBuffer;

        std::array<DirtyLFO, 2> lfos;
        std::array<float, 4> nodeSlewStates {};
        std::array<WinepressVoice, kMaxVoices> voices;
        float lastPlayedMidi = -1.0f;
        std::array<bool, 128> heldNotes {};

        static float computeVoicePan (int voiceIdx, int totalVoices, float spreadPct)
        {
            const float s = juce::jlimit (0.0f, 100.0f, spreadPct) * 0.01f;
            if (s <= 0.001f)
                return 0.0f;

            const float side = (voiceIdx % 2 == 0) ? -1.0f : 1.0f;

            if (s <= 0.80f)
            {
                const float norm = s / 0.80f;
                const float tier = static_cast<float> (voiceIdx / 2 + 1)
                                 / static_cast<float> (std::max (1, totalVoices / 2));
                return side * norm * (0.28f + 0.54f * tier);
            }
            else
            {
                const float dualBlend = (s - 0.80f) / 0.20f;
                const float tier = static_cast<float> (voiceIdx / 2 + 1)
                                 / static_cast<float> (std::max (1, totalVoices / 2));
                const float fanPan = side * (0.28f + 0.54f * tier);
                return fanPan + dualBlend * (side - fanPan);
            }
        }
    };
}