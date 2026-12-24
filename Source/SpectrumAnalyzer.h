#pragma once

#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <array>

class SpectrumAnalyzer
{
public:
    static constexpr int fftOrder = 11;
    static constexpr int fftSize  = 1 << fftOrder;
    static constexpr int numBins  = fftSize / 2;
    static constexpr int ringSize = fftSize * 2;

    SpectrumAnalyzer();

    void prepare (double sampleRateIn);
    void reset();

    void pushBlock (const juce::AudioBuffer<float>& buffer);
    void process();

    const float* getMagnitudesDB() const noexcept { return magnitudesDB.data(); }
    int    getNumBins()    const noexcept { return numBins; }
    double getSampleRate() const noexcept { return sampleRate; }

private:
    double sampleRate = 44100.0;

    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> window;

    std::array<float, ringSize> ringBuffer {};
    std::atomic<int> ringWritePos { 0 };

    std::array<float, fftSize * 2> fftScratch {};
    std::array<float, numBins>     magnitudesDB {};
};
