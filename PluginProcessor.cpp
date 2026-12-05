#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

WinepressAudioProcessor::WinepressAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout WinepressAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Global Voice & Power
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "voiceMode", 1 }, "Polyphony", juce::StringArray { "8 Voices", "16 Voices" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "variac", 1 }, "AC-X",
        juce::NormalisableRange<float> (65.0f, 120.0f, 0.5f), 120.0f, "V"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "glide", 1 }, "Glide",
        juce::NormalisableRange<float> (0.001f, 1.5f, 0.001f, 0.4f), 0.015f, "s"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "masterGain", 1 }, "Master",
        juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), -4.0f, "dB"));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "outputVoicing", 1 }, "Output Voicing", juce::StringArray { "New", "Aged" }, 0));

    // Oscillator Enable Toggles
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "osc1On", 1 }, "Osc 1 Enable", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "osc2On", 1 }, "Osc 2 Enable", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "subOn", 1 }, "Sub Enable", true));

    // Oscillator 1
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "osc1Shape", 1 }, "Osc 1 Shape",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "osc1Bias", 1 }, "Osc 1 Grid Bias",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 0.5f), 15.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "osc1Level", 1 }, "Osc 1 Level",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 85.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "osc1Drive", 1 }, "Osc 1 Drive",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, "%"));

    // Oscillator 2 + Sub
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "osc2Shape", 1 }, "Osc 2 Shape",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 55.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "osc2Semi", 1 }, "Osc 2 Pitch",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 1.0f), 0.0f, "st"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "osc2Detune", 1 }, "Osc 2 Detune",
        juce::NormalisableRange<float> (-50.0f, 50.0f, 0.1f), 7.0f, "ct"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "osc2Bias", 1 }, "Osc 2 Grid Bias",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 0.5f), 20.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "osc2Level", 1 }, "Osc 2 Level",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 80.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "subLevel", 1 }, "Sub Level",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f, "%"));

    // ZDF / TPT Filter
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "filterSlope", 1 }, "Filter Slope", juce::StringArray { "12 dB", "24 dB" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterCutoff", 1 }, "Cutoff",
        juce::NormalisableRange<float> (20.0f, 14000.0f, 1.0f, 0.3f), 1800.0f, "Hz"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterRes", 1 }, "Resonance",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 22.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterEnvAmt", 1 }, "Filter Env",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 0.5f), 45.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterKeyTrack", 1 }, "Key Track",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 50.0f, "%"));

    // Amp Envelope
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ampAttack", 1 }, "Amp Attack",
        juce::NormalisableRange<float> (0.002f, 5.0f, 0.001f, 0.4f), 0.015f, "s"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ampDecay", 1 }, "Amp Decay",
        juce::NormalisableRange<float> (0.005f, 8.0f, 0.001f, 0.4f), 0.40f, "s"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ampSustain", 1 }, "Amp Sustain",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 78.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ampRelease", 1 }, "Amp Release",
        juce::NormalisableRange<float> (0.005f, 10.0f, 0.001f, 0.4f), 0.55f, "s"));

    // Filter Envelope
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fltAttack", 1 }, "Filter Attack",
        juce::NormalisableRange<float> (0.002f, 5.0f, 0.001f, 0.4f), 0.035f, "s"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fltDecay", 1 }, "Filter Decay",
        juce::NormalisableRange<float> (0.005f, 8.0f, 0.001f, 0.4f), 0.55f, "s"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fltSustain", 1 }, "Filter Sustain",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 30.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fltRelease", 1 }, "Filter Release",
        juce::NormalisableRange<float> (0.005f, 10.0f, 0.001f, 0.4f), 0.65f, "s"));

    // Bottom Drawer Calibration Trimmers
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "voiceSpread", 1 }, "Voice Spread",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 65.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compTolerance", 1 }, "Component Tolerance",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 35.0f, "%"));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "rectifierSag", 1 }, "Rectifier Sag",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 40.0f, "%"));

    // Dirty LFO 1 & LFO 2
    const juce::StringArray syncDivs { "1/1", "1/2", "1/4D", "1/4", "1/8D", "1/8", "1/8T", "1/16" };
    for (int i = 1; i <= 2; ++i)
    {
        const auto prefix = "lfo" + juce::String (i);
        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { prefix + "Sync", 1 }, "LFO " + juce::String (i) + " Sync", false));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { prefix + "Rate", 1 }, "LFO " + juce::String (i) + " Rate",
            juce::NormalisableRange<float> (0.05f, 25.0f, 0.01f, 0.35f), i == 1 ? 1.2f : 0.35f, "Hz"));

        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { prefix + "SyncDiv", 1 }, "LFO " + juce::String (i) + " Sync Div", syncDivs, 3));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { prefix + "Shape", 1 }, "LFO " + juce::String (i) + " Shape",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), i == 1 ? 33.0f : 0.0f, "%"));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { prefix + "Noise", 1 }, "LFO " + juce::String (i) + " Noise",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 20.0f, "%"));
    }

    // 4 Modulation Routing Nodes (1A, 1B, 2A, 2B) with Per-Node CV Slew
    const juce::StringArray destNames {
        "Off", "Osc 1 Pitch", "Osc 2 Pitch", "All Pitch",
        "Osc 1 Shape", "Osc 2 Shape", "Osc 1 Bias", "Osc 2 Bias",
        "Filter Cutoff", "Filter Res", "Amp Level", "Voice Spread"
    };
    const char* nodeTags[4] = { "1A", "1B", "2A", "2B" };
    for (int n = 0; n < 4; ++n)
    {
        const auto prefix = "mod" + juce::String (nodeTags[n]);
        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { prefix + "Dest", 1 }, "Node " + juce::String (nodeTags[n]) + " Dest", destNames, 0));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { prefix + "Depth", 1 }, "Node " + juce::String (nodeTags[n]) + " Depth",
            juce::NormalisableRange<float> (-100.0f, 100.0f, 0.5f), 0.0f, "%"));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { prefix + "Slew", 1 }, "Node " + juce::String (nodeTags[n]) + " CV Slew",
            juce::NormalisableRange<float> (0.0f, 500.0f, 0.5f, 0.45f), 15.0f, "ms"));
    }

    return { params.begin(), params.end() };
}

void WinepressAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    synthEngine.prepare (sampleRate, std::max (64, samplesPerBlock));
    for (int i = 0; i < kScopeSize; ++i)
    {
        scopeL[static_cast<size_t> (i)].store (0.0f);
        scopeR[static_cast<size_t> (i)].store (0.0f);
    }
}

void WinepressAudioProcessor::releaseResources() {}

bool WinepressAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void WinepressAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0)
        return;

    WinepressDSP::GlobalParams p;
    const int vMode  = static_cast<int> (apvts.getRawParameterValue ("voiceMode")->load());
    p.voiceLimit     = (vMode == 0) ? 8 : 16;
    p.variacVolts    = apvts.getRawParameterValue ("variac")->load();
    p.glideTime      = apvts.getRawParameterValue ("glide")->load();
    p.masterGainDb   = apvts.getRawParameterValue ("masterGain")->load();

    p.osc1On         = apvts.getRawParameterValue ("osc1On")->load() > 0.5f;
    p.osc1Shape      = apvts.getRawParameterValue ("osc1Shape")->load() * 0.01f;
    p.osc1Bias       = apvts.getRawParameterValue ("osc1Bias")->load() * 0.01f;
    p.osc1Level      = apvts.getRawParameterValue ("osc1Level")->load() * 0.01f;
    p.osc1Drive      = apvts.getRawParameterValue ("osc1Drive")->load() * 0.01f;

    p.osc2On         = apvts.getRawParameterValue ("osc2On")->load() > 0.5f;
    p.osc2Shape      = apvts.getRawParameterValue ("osc2Shape")->load() * 0.01f;
    p.osc2Semi       = apvts.getRawParameterValue ("osc2Semi")->load();
    p.osc2Detune     = apvts.getRawParameterValue ("osc2Detune")->load();
    p.osc2Bias       = apvts.getRawParameterValue ("osc2Bias")->load() * 0.01f;
    p.osc2Level      = apvts.getRawParameterValue ("osc2Level")->load() * 0.01f;

    p.subOn          = apvts.getRawParameterValue ("subOn")->load() > 0.5f;
    p.subLevel       = apvts.getRawParameterValue ("subLevel")->load() * 0.01f;

    p.filter24dB     = apvts.getRawParameterValue ("filterSlope")->load() > 0.5f;
    p.filterCutoff   = apvts.getRawParameterValue ("filterCutoff")->load();
    p.filterRes      = apvts.getRawParameterValue ("filterRes")->load() * 0.01f;
    p.filterEnvAmt   = apvts.getRawParameterValue ("filterEnvAmt")->load() * 0.01f;
    p.filterKeyTrack = apvts.getRawParameterValue ("filterKeyTrack")->load() * 0.01f;

    p.ampA           = apvts.getRawParameterValue ("ampAttack")->load();
    p.ampD           = apvts.getRawParameterValue ("ampDecay")->load();
    p.ampS           = apvts.getRawParameterValue ("ampSustain")->load() * 0.01f;
    p.ampR           = apvts.getRawParameterValue ("ampRelease")->load();

    p.fltA           = apvts.getRawParameterValue ("fltAttack")->load();
    p.fltD           = apvts.getRawParameterValue ("fltDecay")->load();
    p.fltS           = apvts.getRawParameterValue ("fltSustain")->load() * 0.01f;
    p.fltR           = apvts.getRawParameterValue ("fltRelease")->load();

    p.spreadPct       = apvts.getRawParameterValue ("voiceSpread")->load();
    p.tolerancePct    = apvts.getRawParameterValue ("compTolerance")->load();
    p.rectifierSagPct = apvts.getRawParameterValue ("rectifierSag")->load();

    p.hostBpm = 120.0;
    p.masterGainDb   = apvts.getRawParameterValue ("masterGain")->load();
    p.agedVoicing    = apvts.getRawParameterValue ("outputVoicing")->load() > 0.5f;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                p.hostBpm = *bpm;
    }

    for (int i = 0; i < 2; ++i)
    {
        const auto prefix = "lfo" + juce::String (i + 1);
        p.lfos[static_cast<size_t> (i)].sync     = apvts.getRawParameterValue (prefix + "Sync")->load() > 0.5f;
        p.lfos[static_cast<size_t> (i)].rateHz   = apvts.getRawParameterValue (prefix + "Rate")->load();
        p.lfos[static_cast<size_t> (i)].syncIdx  = static_cast<int> (apvts.getRawParameterValue (prefix + "SyncDiv")->load());
        p.lfos[static_cast<size_t> (i)].shape    = apvts.getRawParameterValue (prefix + "Shape")->load() * 0.01f;
        p.lfos[static_cast<size_t> (i)].noisePct = apvts.getRawParameterValue (prefix + "Noise")->load();
    }

    const char* nodeTags[4] = { "1A", "1B", "2A", "2B" };
    for (int n = 0; n < 4; ++n)
    {
        const auto prefix = "mod" + juce::String (nodeTags[n]);
        p.modNodes[static_cast<size_t> (n)].dest   = static_cast<int> (apvts.getRawParameterValue (prefix + "Dest")->load());
        p.modNodes[static_cast<size_t> (n)].depth  = apvts.getRawParameterValue (prefix + "Depth")->load() * 0.01f;
        p.modNodes[static_cast<size_t> (n)].slewMs = apvts.getRawParameterValue (prefix + "Slew")->load();
    }

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);
    float* railBuf = synthEngine.getRailBufferData (numSamples);

    auto renderSubSlice = [&] (int startSample, int endSample)
    {
        const int sliceLen = endSample - startSample;
        if (sliceLen <= 0)
            return;

        for (int s = startSample; s < endSample; ++s)
        {
            float sL = 0.0f, sR = 0.0f, rail = 1.0f;
            synthEngine.renderPreOutputSample (p, microtuning, sL, sR, rail);
            outL[s]    = sL;
            outR[s]    = sR;
            railBuf[s] = rail;
        }

        synthEngine.processOutputBlock (outL + startSample, outR + startSample,
                                     railBuf + startSample, p.variacVolts, p.agedVoicing, sliceLen);

        for (int s = startSample; s < endSample; ++s)
        {
            if (++scopeDecimator >= 4)
            {
                scopeDecimator = 0;
                const int w = scopeWritePos.load (std::memory_order_relaxed);
                scopeL[static_cast<size_t> (w)].store (outL[s], std::memory_order_relaxed);
                scopeR[static_cast<size_t> (w)].store (outR[s], std::memory_order_relaxed);
                scopeWritePos.store ((w + 1) % kScopeSize, std::memory_order_relaxed);
            }
        }
    };

    int currentSample = 0;
    for (const auto metadata : midiMessages)
    {
        const int msgSample = juce::jlimit (0, numSamples, metadata.samplePosition);
        if (msgSample > currentSample)
        {
            renderSubSlice (currentSample, msgSample);
            currentSample = msgSample;
        }
        synthEngine.handleMidiMessage (metadata.getMessage(), microtuning, p.voiceLimit, p.glideTime);
    }

    if (currentSample < numSamples)
        renderSubSlice (currentSample, numSamples);

    const float peak = std::max (buffer.getMagnitude (0, 0, numSamples), buffer.getMagnitude (1, 0, numSamples));
    meterOutDb.store (juce::Decibels::gainToDecibels (peak, -100.0f));
    activeVolts.store (synthEngine.getCurrentBPlusVolts());
    activeVoices.store (synthEngine.countActiveVoices (p.voiceLimit));
}

juce::AudioProcessorEditor* WinepressAudioProcessor::createEditor()
{
    return new WinepressAudioProcessorEditor (*this);
}

void WinepressAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    microtuning.saveToXml (*xml);
    copyXmlToBinary (*xml, destData);
}

void WinepressAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
        microtuning.loadFromXml (*xmlState);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new WinepressAudioProcessor();
}