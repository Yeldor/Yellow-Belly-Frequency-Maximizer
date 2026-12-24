#include "PluginEditor.h"

FreqMaxLookAndFeel::FreqMaxLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId,    juce::Colour (0xffffd089));
    setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2a323d));
    setColour (juce::Slider::thumbColourId,               juce::Colour (0xffffeac2));
    setColour (juce::Slider::textBoxTextColourId,         juce::Colour (0xffe6edf3));
    setColour (juce::Slider::textBoxOutlineColourId,      juce::Colour (0x00000000));
    setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colour (0x00000000));
    setColour (juce::Label::textColourId,                 juce::Colour (0xffd2d8e0));
    setColour (juce::ToggleButton::textColourId,          juce::Colour (0xffd2d8e0));
    setColour (juce::ToggleButton::tickColourId,          juce::Colour (0xffffd089));
    setColour (juce::ToggleButton::tickDisabledColourId,  juce::Colour (0xff3a4250));
}

void FreqMaxLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                           float sliderPosProportional,
                                           float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre  = bounds.getCentre();
    const float angle  = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const float track  = radius * 0.18f;
    const float r      = radius - track * 0.5f;

    juce::Path bg;
    bg.addCentredArc (centre.x, centre.y, r, r, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (slider.findColour (juce::Slider::rotarySliderOutlineColourId));
    g.strokePath (bg, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path fg;
    fg.addCentredArc (centre.x, centre.y, r, r, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
    g.strokePath (fg, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float knobR = radius * 0.62f;
    juce::ColourGradient knobGrad (juce::Colour (0xff2c3340), centre.x, centre.y - knobR,
                                   juce::Colour (0xff181d25), centre.x, centre.y + knobR, false);
    g.setGradientFill (knobGrad);
    g.fillEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

    g.setColour (juce::Colour (0x33ffffff));
    g.drawEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f);

    juce::Path indicator;
    const float indLen = knobR * 0.85f;
    indicator.addRectangle (-1.5f, -indLen, 3.0f, indLen * 0.7f);
    g.setColour (slider.findColour (juce::Slider::thumbColourId));
    g.fillPath (indicator, juce::AffineTransform::rotation (angle).translated (centre));
}

juce::Font FreqMaxLookAndFeel::getLabelFont (juce::Label& l)
{
    return juce::Font (juce::FontOptions (l.getFont().getHeight()));
}

FreqMaximizerEditor::FreqMaximizerEditor (FreqMaximizerProcessor& p)
    : AudioProcessorEditor (&p), processor (p), spectrum (p)
{
    setLookAndFeel (&laf);

    addAndMakeVisible (spectrum);

    titleLabel.setFont (juce::Font (juce::FontOptions (16.0f).withStyle ("Bold")));
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xffe6edf3));
    titleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (titleLabel);

    grLabel.setFont (juce::Font (juce::FontOptions (12.0f)));
    grLabel.setColour (juce::Label::textColourId, juce::Colour (0xffff9a6e));
    grLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (grLabel);

    setupKnob (thresholdKnob, FreqMaximizerProcessor::paramThresholdId(), "THRESHOLD");
    setupKnob (ceilingKnob,   FreqMaximizerProcessor::paramCeilingId(),   "CEILING");
    setupKnob (attackKnob,    FreqMaximizerProcessor::paramAttackId(),    "ATTACK");
    setupKnob (releaseKnob,   FreqMaximizerProcessor::paramReleaseId(),   "RELEASE");
    setupKnob (bandGainKnob,  FreqMaximizerProcessor::paramOutGainId(),   "BAND GAIN");
    setupKnob (mixKnob,       FreqMaximizerProcessor::paramMixId(),       "MIX");

    bypassButton.setClickingTogglesState (true);
    addAndMakeVisible (bypassButton);
    bypassAttachment.reset (new juce::AudioProcessorValueTreeState::ButtonAttachment (
        processor.apvts, FreqMaximizerProcessor::paramBypassId(), bypassButton));

    addAndMakeVisible (brand);

    setResizable (true, true);
    setResizeLimits (720, 420 + brandkit::BrandBar::height, 1600, 1100 + brandkit::BrandBar::height);
    setSize (900, 540 + brandkit::BrandBar::height);

    startTimerHz (15);
}

FreqMaximizerEditor::~FreqMaximizerEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void FreqMaximizerEditor::setupKnob (KnobBlock& k, const juce::String& paramID, const juce::String& displayName)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
    k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffd2d8e0));
    addAndMakeVisible (k.slider);

    k.label.setText (displayName, juce::dontSendNotification);
    k.label.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
    k.label.setColour (juce::Label::textColourId, juce::Colour (0xff8590a0));
    k.label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (k.label);

    k.attachment.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        processor.apvts, paramID, k.slider));
}

void FreqMaximizerEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient bg (juce::Colour (0xff0a0e12), 0.0f, 0.0f,
                             juce::Colour (0xff121821), 0.0f, (float) faceHeight(), false);
    g.setGradientFill (bg);
    g.fillAll();

    const auto headerH = 38;
    const auto controlsTop = faceHeight() - 150;

    juce::Rectangle<int> header (0, 0, getWidth(), headerH);
    g.setColour (juce::Colour (0xff0e131a));
    g.fillRect (header);
    g.setColour (juce::Colour (0xff1c2129));
    g.drawHorizontalLine (headerH - 1, 0.0f, (float) getWidth());

    juce::Rectangle<int> controls (0, controlsTop, getWidth(), faceHeight() - controlsTop);
    g.setColour (juce::Colour (0xff0e131a));
    g.fillRect (controls);
    g.setColour (juce::Colour (0xff1c2129));
    g.drawHorizontalLine (controlsTop, 0.0f, (float) getWidth());
}

void FreqMaximizerEditor::resized()
{
    auto bounds = getLocalBounds();
    brand.setBounds (bounds.removeFromBottom (brandkit::BrandBar::height));
    auto header = bounds.removeFromTop (38).reduced (12, 4);
    titleLabel.setBounds (header.removeFromLeft (260));
    bypassButton.setBounds (header.removeFromRight (90));
    grLabel.setBounds (header.removeFromRight (110));

    auto controlArea = bounds.removeFromBottom (150);
    spectrum.setBounds (bounds);

    auto knobs = controlArea.reduced (12, 8);
    const int n = 6;
    const int gap = 6;
    const int w = (knobs.getWidth() - gap * (n - 1)) / n;

    auto place = [&] (KnobBlock& k)
    {
        auto col = knobs.removeFromLeft (w);
        knobs.removeFromLeft (gap);
        k.label.setBounds (col.removeFromTop (16));
        k.slider.setBounds (col.reduced (4, 0));
    };

    place (thresholdKnob);
    place (ceilingKnob);
    place (attackKnob);
    place (releaseKnob);
    place (bandGainKnob);
    place (mixKnob);
}

void FreqMaximizerEditor::timerCallback()
{
    const float gr = processor.getCurrentGainReductionDB();
    grLabel.setText ("GR  " + juce::String (gr, 2) + " dB", juce::dontSendNotification);
}
