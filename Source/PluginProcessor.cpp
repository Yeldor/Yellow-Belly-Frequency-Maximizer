#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::String hzString (float v, int)
    {
        if (v >= 1000.0f) return juce::String (v / 1000.0f, 2) + " kHz";
        return juce::String (v, 1) + " Hz";
    }

    juce::String dbString (float v, int) { return juce::String (std::abs (v) < 0.005f ? 0.0f : v, 2) + " dB"; }   // no "-0.00"
    juce::String msString (float v, int)
    {
        if (v < 10.0f) return juce::String (v, 2) + " ms";
        return juce::String (v, 1) + " ms";
    }
    juce::String pctString (float v, int) { return juce::String (v, 1) + " %"; }
}

FreqMaximizerProcessor::FreqMaximizerProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    pullParamPointers();
}

juce::AudioProcessorValueTreeState::ParameterLayout FreqMaximizerProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back (std::make_unique<AudioParameterFloat>(
        ParameterID { paramLowCutId(), 1 }, "Low Cut",
        NormalisableRange<float> (20.0f, 4000.0f, 0.01f, 0.3f), 100.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (hzString)));

    params.push_back (std::make_unique<AudioParameterFloat>(
        ParameterID { paramHighCutId(), 1 }, "High Cut",
        NormalisableRange<float> (50.0f, 20000.0f, 0.01f, 0.3f), 250.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (hzString)));

    params.push_back (std::make_unique<AudioParameterFloat>(
        ParameterID { paramThresholdId(), 1 }, "Threshold",
        NormalisableRange<float> (-30.0f, 0.0f, 0.01f), -6.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (dbString)));

    params.push_back (std::make_unique<AudioParameterFloat>(
        ParameterID { paramCeilingId(), 1 }, "Ceiling",
        NormalisableRange<float> (-12.0f, 0.0f, 0.01f), -0.1f,
        AudioParameterFloatAttributes().withStringFromValueFunction (dbString)));

    params.push_back (std::make_unique<AudioParameterFloat>(
        ParameterID { paramAttackId(), 1 }, "Attack",
        NormalisableRange<float> (0.05f, 50.0f, 0.001f, 0.3f), 1.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (msString)));

    params.push_back (std::make_unique<AudioParameterFloat>(
        ParameterID { paramReleaseId(), 1 }, "Release",
        NormalisableRange<float> (1.0f, 1000.0f, 0.01f, 0.3f), 100.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (msString)));

    params.push_back (std::make_unique<AudioParameterFloat>(
        ParameterID { paramOutGainId(), 1 }, "Band Gain",
        NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (dbString)));

    params.push_back (std::make_unique<AudioParameterFloat>(
        ParameterID { paramMixId(), 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.01f), 100.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (pctString)));

    params.push_back (std::make_unique<AudioParameterBool>(
        ParameterID { paramBypassId(), 1 }, "Bypass", false));

    return { params.begin(), params.end() };
}

void FreqMaximizerProcessor::pullParamPointers()
{
    pLowCut  = apvts.getRawParameterValue (paramLowCutId());
    pHighCut = apvts.getRawParameterValue (paramHighCutId());
    pThresh  = apvts.getRawParameterValue (paramThresholdId());
    pCeiling = apvts.getRawParameterValue (paramCeilingId());
    pAttack  = apvts.getRawParameterValue (paramAttackId());
    pRelease = apvts.getRawParameterValue (paramReleaseId());
    pOutGain = apvts.getRawParameterValue (paramOutGainId());
    pMix     = apvts.getRawParameterValue (paramMixId());
    pBypass  = apvts.getRawParameterValue (paramBypassId());
}

void FreqMaximizerProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels      = static_cast<juce::uint32> (getTotalNumOutputChannels());

    bandSplitter.prepare (spec);
    limiter.prepare (spec);
    inputSpectrum.prepare (sampleRate);
    outputSpectrum.prepare (sampleRate);

    lowBand   .setSize ((int) spec.numChannels, samplesPerBlock, false, true, true);
    midBand   .setSize ((int) spec.numChannels, samplesPerBlock, false, true, true);
    midDryBand.setSize ((int) spec.numChannels, samplesPerBlock, false, true, true);
    highBand  .setSize ((int) spec.numChannels, samplesPerBlock, false, true, true);

    lastLowCut = lastHighCut = lastThresh = lastCeiling = lastAttack = lastRelease = 0.0f;
    applyParamsToDsp();

    setLatencySamples (limiter.getLatencySamples());
}

void FreqMaximizerProcessor::releaseResources()
{
    bandSplitter.reset();
    limiter.reset();
    inputSpectrum.reset();
    outputSpectrum.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool FreqMaximizerProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    return mainOut == layouts.getMainInputChannelSet();
}
#endif

void FreqMaximizerProcessor::applyParamsToDsp()
{
    const float lowCut   = pLowCut  ->load();
    const float highCut  = juce::jmax (pHighCut->load(), lowCut + 5.0f);
    const float thresh   = pThresh  ->load();
    const float ceiling  = juce::jmin (pCeiling->load(), 0.0f);
    const float attack   = pAttack  ->load();
    const float release  = pRelease ->load();

    if (lowCut  != lastLowCut)  { bandSplitter.setLowCutoff  (lowCut);  lastLowCut  = lowCut; }
    if (highCut != lastHighCut) { bandSplitter.setHighCutoff (highCut); lastHighCut = highCut; }
    if (thresh  != lastThresh)  { limiter.setThresholdDB     (thresh);  lastThresh  = thresh; }
    if (ceiling != lastCeiling) { limiter.setCeilingDB       (ceiling); lastCeiling = ceiling; }
    if (attack  != lastAttack)  { limiter.setAttackMs        (attack);  lastAttack  = attack; }
    if (release != lastRelease) { limiter.setReleaseMs       (release); lastRelease = release; }
}

void FreqMaximizerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    for (int i = totalIn; i < totalOut; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    if (pBypass != nullptr && pBypass->load() > 0.5f)
    {
        inputSpectrum.pushBlock (buffer);
        outputSpectrum.pushBlock (buffer);
        return;
    }

    applyParamsToDsp();
    inputSpectrum.pushBlock (buffer);

    const int numCh      = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    bandSplitter.process (buffer, lowBand, midBand, highBand);

    midDryBand.makeCopyOf (midBand, true);

    limiter.process (midBand);

    const float bandGain = juce::Decibels::decibelsToGain (pOutGain->load());
    midBand.applyGain (bandGain);

    const float mix    = juce::jlimit (0.0f, 1.0f, pMix->load() * 0.01f);
    const float wetAmt = mix;
    const float dryAmt = 1.0f - mix;

    for (int ch = 0; ch < numCh; ++ch)
    {
        auto* out = buffer.getWritePointer (ch);
        const auto* lo = lowBand   .getReadPointer (ch);
        const auto* md = midBand   .getReadPointer (ch);
        const auto* dr = midDryBand.getReadPointer (ch);
        const auto* hi = highBand  .getReadPointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            const float midOut = wetAmt * md[i] + dryAmt * dr[i];
            out[i] = lo[i] + midOut + hi[i];
        }
    }

    outputSpectrum.pushBlock (buffer);
}

juce::AudioProcessorEditor* FreqMaximizerProcessor::createEditor()
{
    return new FreqMaximizerEditor (*this);
}

void FreqMaximizerProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        if (auto xml = state.createXml())
            copyXmlToBinary (*xml, destData);
    }
}

void FreqMaximizerProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FreqMaximizerProcessor();
}
