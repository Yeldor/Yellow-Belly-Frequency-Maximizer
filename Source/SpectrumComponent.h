#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class SpectrumComponent  : public juce::Component,
                           private juce::Timer
{
public:
    explicit SpectrumComponent (FreqMaximizerProcessor& p);
    ~SpectrumComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp   (const juce::MouseEvent&) override;

private:
    enum class Handle { None, Low, High, Band };

    void timerCallback() override;

    float xFromHz (float hz) const noexcept;
    float hzFromX (float x)  const noexcept;
    float yFromDb (float db) const noexcept;

    void buildSpectrumPath (juce::Path& path,
                            const float* mags,
                            int numBins,
                            double sampleRate,
                            float baselineY) const;

    Handle hitTestHandle (juce::Point<float> p) const;

    void setLowCutFromX  (float x);
    void setHighCutFromX (float x);

    FreqMaximizerProcessor& processor;

    Handle draggingHandle = Handle::None;
    Handle hoverHandle    = Handle::None;
    float  dragStartLow   = 0.0f;
    float  dragStartHigh  = 0.0f;
    float  dragStartX     = 0.0f;

    static constexpr float minHz = 20.0f;
    static constexpr float maxHz = 22000.0f;
    static constexpr float minDb = -80.0f;
    static constexpr float maxDb = 6.0f;
    static constexpr float handleHitWidth = 14.0f;

    juce::Rectangle<float> plotBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumComponent)
};
