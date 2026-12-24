#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "BandSplitter.h"
#include "PeakLimiter.h"
#include "SpectrumAnalyzer.h"

class FreqMaximizerProcessor  : public juce::AudioProcessor
{
public:
    FreqMaximizerProcessor();
    ~FreqMaximizerProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override          { return JucePlugin_Name; }
    bool   acceptsMidi() const override                   { return false; }
    bool   producesMidi() const override                  { return false; }
    bool   isMidiEffect() const override                  { return false; }
    double getTailLengthSeconds() const override          { return 0.0; }

    int  getNumPrograms() override                        { return 1; }
    int  getCurrentProgram() override                     { return 0; }
    void setCurrentProgram (int) override                 {}
    const juce::String getProgramName (int) override      { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    float getCurrentGainReductionDB() const noexcept { return limiter.getGainReductionDB(); }
    SpectrumAnalyzer& getSpectrumAnalyzerInput()  noexcept { return inputSpectrum; }
    SpectrumAnalyzer& getSpectrumAnalyzerOutput() noexcept { return outputSpectrum; }

    static juce::String paramLowCutId()    { return "lowCut"; }
    static juce::String paramHighCutId()   { return "highCut"; }
    static juce::String paramThresholdId() { return "threshold"; }
    static juce::String paramCeilingId()   { return "ceiling"; }
    static juce::String paramAttackId()    { return "attack"; }
    static juce::String paramReleaseId()   { return "release"; }
    static juce::String paramOutGainId()   { return "outGain"; }
    static juce::String paramMixId()       { return "mix"; }
    static juce::String paramBypassId()    { return "bypass"; }

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void pullParamPointers();
    void applyParamsToDsp();

    BandSplitter      bandSplitter;
    PeakLimiter       limiter;
    SpectrumAnalyzer  inputSpectrum;
    SpectrumAnalyzer  outputSpectrum;

    juce::AudioBuffer<float> lowBand, midBand, midDryBand, highBand;

    std::atomic<float>* pLowCut   = nullptr;
    std::atomic<float>* pHighCut  = nullptr;
    std::atomic<float>* pThresh   = nullptr;
    std::atomic<float>* pCeiling  = nullptr;
    std::atomic<float>* pAttack   = nullptr;
    std::atomic<float>* pRelease  = nullptr;
    std::atomic<float>* pOutGain  = nullptr;
    std::atomic<float>* pMix      = nullptr;
    std::atomic<float>* pBypass   = nullptr;

    float lastLowCut   = 0.0f;
    float lastHighCut  = 0.0f;
    float lastThresh   = 0.0f;
    float lastCeiling  = 0.0f;
    float lastAttack   = 0.0f;
    float lastRelease  = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FreqMaximizerProcessor)
};
