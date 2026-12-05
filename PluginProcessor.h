#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "PresetManager.h"
#include "SynthEngine.h"
#include "Microtuning.h"
#include <array>
#include <atomic>

class WinepressAudioProcessor : public juce::AudioProcessor
{
public:
    WinepressAudioProcessor();
    ~WinepressAudioProcessor() override = default;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager { apvts };
    WinepressTuning::MicrotuningEngine microtuning;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool isDrawerOpen = false;

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static constexpr int kScopeSize = 256;
    std::array<std::atomic<float>, kScopeSize> scopeL {};
    std::array<std::atomic<float>, kScopeSize> scopeR {};
    std::atomic<int>   scopeWritePos { 0 };
    std::atomic<float> meterOutDb    { -100.0f };
    std::atomic<float> activeVolts   { 120.0f };
    std::atomic<int>   activeVoices  { 0 };

private:
    WinepressDSP::PolySynthEngine synthEngine;
    double currentSampleRate = 48000.0;
    int scopeDecimator = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WinepressAudioProcessor)
};