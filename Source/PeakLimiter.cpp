#include "PeakLimiter.h"

void PeakLimiter::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate  = spec.sampleRate;
    numChannels = static_cast<int> (spec.numChannels);

    lookaheadSamples = juce::jmax (1, static_cast<int> (lookaheadMs * 0.001 * sampleRate));

    const int maxBlock = static_cast<int> (spec.maximumBlockSize);
    delayBufferSize = juce::nextPowerOfTwo (lookaheadSamples + maxBlock + 4);

    delayBuffer.setSize (numChannels, delayBufferSize, false, true, true);
    delayBuffer.clear();
    absMaxBuffer.assign (static_cast<size_t> (delayBufferSize), 0.0f);

    writePos     = 0;
    envelopeGain = 1.0f;
    currentGRdB.store (0.0f);

    recomputeCoeffs();
}

void PeakLimiter::reset()
{
    delayBuffer.clear();
    std::fill (absMaxBuffer.begin(), absMaxBuffer.end(), 0.0f);
    writePos = 0;
    envelopeGain = 1.0f;
    currentGRdB.store (0.0f);
}

void PeakLimiter::setThresholdDB (float dB)
{
    thresholdDB = dB;
    recomputeCoeffs();
}

void PeakLimiter::setCeilingDB (float dB)
{
    ceilingDB = dB;
    recomputeCoeffs();
}

void PeakLimiter::setAttackMs (float ms)
{
    attackMs = juce::jmax (0.05f, ms);
    recomputeCoeffs();
}

void PeakLimiter::setReleaseMs (float ms)
{
    releaseMs = juce::jmax (1.0f, ms);
    recomputeCoeffs();
}

void PeakLimiter::setLookaheadMs (float ms)
{
    lookaheadMs = juce::jlimit (0.1f, 20.0f, ms);

    const int newLA = juce::jmax (1, static_cast<int> (lookaheadMs * 0.001 * sampleRate));
    if (newLA != lookaheadSamples && delayBufferSize > 0)
    {
        lookaheadSamples = juce::jmin (newLA, delayBufferSize - 1);
        reset();
    }
    else
    {
        lookaheadSamples = newLA;
    }
}

void PeakLimiter::recomputeCoeffs()
{
    preGain    = juce::Decibels::decibelsToGain (-thresholdDB);
    ceilingLin = juce::Decibels::decibelsToGain (ceilingDB);

    const auto attSamples = juce::jmax (1.0, attackMs  * 0.001 * sampleRate);
    const auto relSamples = juce::jmax (1.0, releaseMs * 0.001 * sampleRate);

    attackCoef  = static_cast<float> (1.0 - std::exp (-1.0 / attSamples));
    releaseCoef = static_cast<float> (1.0 - std::exp (-1.0 / relSamples));
}

void PeakLimiter::process (juce::AudioBuffer<float>& buffer)
{
    const int numCh      = juce::jmin (numChannels, buffer.getNumChannels());
    const int numSamples = buffer.getNumSamples();

    if (delayBufferSize <= 0 || lookaheadSamples <= 0)
        return;

    const int mask = delayBufferSize - 1;
    float blockMaxGR = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float sampleMax = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
        {
            const float driven = buffer.getReadPointer (ch)[i] * preGain;
            delayBuffer.getWritePointer (ch)[writePos] = driven;
            sampleMax = juce::jmax (sampleMax, std::abs (driven));
        }
        absMaxBuffer[(size_t) writePos] = sampleMax;

        float windowMax = 0.0f;
        for (int k = 0; k < lookaheadSamples; ++k)
        {
            const int idx = (writePos - k + delayBufferSize) & mask;
            const float v = absMaxBuffer[(size_t) idx];
            if (v > windowMax) windowMax = v;
        }

        const float targetGain = (windowMax > ceilingLin)
                                 ? (ceilingLin / windowMax)
                                 : 1.0f;

        const float coef = (targetGain < envelopeGain) ? attackCoef : releaseCoef;
        envelopeGain += (targetGain - envelopeGain) * coef;

        const int readPos = (writePos - lookaheadSamples + delayBufferSize) & mask;
        for (int ch = 0; ch < numCh; ++ch)
            buffer.getWritePointer (ch)[i] = delayBuffer.getReadPointer (ch)[readPos] * envelopeGain;

        const float grDB = juce::Decibels::gainToDecibels (envelopeGain, -60.0f);
        if (-grDB > blockMaxGR) blockMaxGR = -grDB;

        writePos = (writePos + 1) & mask;
    }

    currentGRdB.store (blockMaxGR, std::memory_order_relaxed);
}
