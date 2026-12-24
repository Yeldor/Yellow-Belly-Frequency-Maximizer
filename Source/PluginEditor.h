#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "SpectrumComponent.h"
#include "BrandBar.h"

class FreqMaxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FreqMaxLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    juce::Font getLabelFont (juce::Label&) override;
};

class FreqMaximizerEditor  : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    explicit FreqMaximizerEditor (FreqMaximizerProcessor&);
    ~FreqMaximizerEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct KnobBlock
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob (KnobBlock& k, const juce::String& paramID, const juce::String& displayName);

    FreqMaximizerProcessor& processor;
    FreqMaxLookAndFeel       laf;

    SpectrumComponent spectrum;

    KnobBlock thresholdKnob, ceilingKnob, attackKnob, releaseKnob, bandGainKnob, mixKnob;

    juce::ToggleButton bypassButton { "Bypass" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    juce::Label titleLabel { {}, "FREQUENCY MAXIMIZER" };
    juce::Label grLabel    { {}, "GR  0.0 dB" };

    brandkit::BrandBar brand;
    int faceHeight() const { return getHeight() - brandkit::BrandBar::height; }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FreqMaximizerEditor)
};
