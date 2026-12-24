#include "SpectrumAnalyzer.h"

SpectrumAnalyzer::SpectrumAnalyzer()
    : fft (fftOrder),
      window (fftSize, juce::dsp::WindowingFunction<float>::hann)
{
    std::fill (magnitudesDB.begin(), magnitudesDB.end(), -100.0f);
}

void SpectrumAnalyzer::prepare (double sampleRateIn)
{
    sampleRate = sampleRateIn;
    reset();
}

void SpectrumAnalyzer::reset()
{
    ringBuffer.fill (0.0f);
    fftScratch.fill (0.0f);
    std::fill (magnitudesDB.begin(), magnitudesDB.end(), -100.0f);
    ringWritePos.store (0, std::memory_order_relaxed);
}

void SpectrumAnalyzer::pushBlock (const juce::AudioBuffer<float>& buffer)
{
    const int numCh = buffer.getNumChannels();
    const int n     = buffer.getNumSamples();
    if (numCh <= 0 || n <= 0) return;

    int wp = ringWritePos.load (std::memory_order_relaxed);
    constexpr int mask = ringSize - 1;
    static_assert ((ringSize & (ringSize - 1)) == 0, "ringSize must be power of two");

    for (int i = 0; i < n; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
            mono += buffer.getSample (ch, i);
        mono /= static_cast<float> (numCh);

        ringBuffer[(size_t) (wp & mask)] = mono;
        ++wp;
    }

    ringWritePos.store (wp, std::memory_order_release);
}

void SpectrumAnalyzer::process()
{
    const int wp = ringWritePos.load (std::memory_order_acquire);
    constexpr int mask = ringSize - 1;

    for (int i = 0; i < fftSize; ++i)
    {
        const int idx = (wp - fftSize + i) & mask;
        fftScratch[(size_t) i] = ringBuffer[(size_t) idx];
    }
    std::fill (fftScratch.begin() + fftSize, fftScratch.end(), 0.0f);

    window.multiplyWithWindowingTable (fftScratch.data(), fftSize);
    fft.performFrequencyOnlyForwardTransform (fftScratch.data(), true);

    constexpr float smoothing  = 0.7f;
    constexpr float normFactor = 2.0f / fftSize;
    constexpr float windowComp = 2.0f;

    for (int b = 0; b < numBins; ++b)
    {
        const float mag = fftScratch[(size_t) b] * normFactor * windowComp;
        const float db  = juce::Decibels::gainToDecibels (mag, -100.0f);
        magnitudesDB[(size_t) b] = magnitudesDB[(size_t) b] * smoothing + db * (1.0f - smoothing);
    }
}
