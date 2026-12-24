#pragma once

#include <juce_dsp/juce_dsp.h>
#include <atomic>

class PeakLimiter
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();

    void setThresholdDB (float dB);
    void setCeilingDB   (float dB);
    void setAttackMs    (float ms);
    void setReleaseMs   (float ms);
    void setLookaheadMs (float ms);

    int   getLatencySamples() const noexcept   { return lookaheadSamples; }
    float getGainReductionDB() const noexcept  { return currentGRdB.load (std::memory_order_relaxed); }

    void process (juce::AudioBuffer<float>& buffer);

private:
    void recomputeCoeffs();

    double sampleRate = 44100.0;
    int    numChannels = 0;

    float thresholdDB = -6.0f;
    float ceilingDB   = -0.1f;
    float attackMs    = 1.0f;
    float releaseMs   = 100.0f;
    float lookaheadMs = 5.0f;

    float preGain     = 1.0f;
    float ceilingLin  = 0.988f;
    float attackCoef  = 0.0f;
    float releaseCoef = 0.0f;

    int   lookaheadSamples = 0;
    int   delayBufferSize  = 0;
    int   writePos         = 0;

    juce::AudioBuffer<float> delayBuffer;
    std::vector<float>       absMaxBuffer;

    float envelopeGain = 1.0f;
    std::atomic<float> currentGRdB { 0.0f };
};
