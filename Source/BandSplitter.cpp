#include "BandSplitter.h"

void BandSplitter::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    splitterLow.prepare (spec);
    splitterHigh.prepare (spec);
    compensatorAP.prepare (spec);

    splitterLow.setType  (juce::dsp::LinkwitzRileyFilterType::lowpass);
    splitterHigh.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
    compensatorAP.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);

    splitterLow.setCutoffFrequency  (lowCutoffHz);
    splitterHigh.setCutoffFrequency (highCutoffHz);
    compensatorAP.setCutoffFrequency (highCutoffHz);
}

void BandSplitter::reset()
{
    splitterLow.reset();
    splitterHigh.reset();
    compensatorAP.reset();
}

void BandSplitter::setLowCutoff (float hz)
{
    const auto nyquist = static_cast<float> (sampleRate * 0.49);
    lowCutoffHz = juce::jlimit (10.0f, nyquist, hz);
    splitterLow.setCutoffFrequency (lowCutoffHz);
}

void BandSplitter::setHighCutoff (float hz)
{
    const auto nyquist = static_cast<float> (sampleRate * 0.49);
    highCutoffHz = juce::jlimit (10.0f, nyquist, hz);
    splitterHigh.setCutoffFrequency  (highCutoffHz);
    compensatorAP.setCutoffFrequency (highCutoffHz);
}

void BandSplitter::process (const juce::AudioBuffer<float>& input,
                            juce::AudioBuffer<float>& low,
                            juce::AudioBuffer<float>& mid,
                            juce::AudioBuffer<float>& high)
{
    const int numChannels = input.getNumChannels();
    const int numSamples  = input.getNumSamples();

    jassert (low.getNumChannels()  >= numChannels && low.getNumSamples()  >= numSamples);
    jassert (mid.getNumChannels()  >= numChannels && mid.getNumSamples()  >= numSamples);
    jassert (high.getNumChannels() >= numChannels && high.getNumSamples() >= numSamples);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        const auto* in = input.getReadPointer (ch);
        auto* lo = low.getWritePointer  (ch);
        auto* md = mid.getWritePointer  (ch);
        auto* hi = high.getWritePointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            float lowOut, aboveLow;
            splitterLow.processSample (ch, in[i], lowOut, aboveLow);

            float midOut, highOut;
            splitterHigh.processSample (ch, aboveLow, midOut, highOut);

            float compLow, compHigh;
            compensatorAP.processSample (ch, lowOut, compLow, compHigh);
            const float lowCompensated = compLow + compHigh;

            lo[i] = lowCompensated;
            md[i] = midOut;
            hi[i] = highOut;
        }
    }
}
