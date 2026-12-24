#pragma once

#include <juce_dsp/juce_dsp.h>

class BandSplitter
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();

    void setLowCutoff  (float hz);
    void setHighCutoff (float hz);

    void process (const juce::AudioBuffer<float>& input,
                  juce::AudioBuffer<float>& low,
                  juce::AudioBuffer<float>& mid,
                  juce::AudioBuffer<float>& high);

private:
    juce::dsp::LinkwitzRileyFilter<float> splitterLow;
    juce::dsp::LinkwitzRileyFilter<float> splitterHigh;
    juce::dsp::LinkwitzRileyFilter<float> compensatorAP;

    double sampleRate = 44100.0;
    float lowCutoffHz  = 150.0f;
    float highCutoffHz = 2000.0f;
};
