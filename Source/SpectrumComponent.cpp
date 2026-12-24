#include "SpectrumComponent.h"

SpectrumComponent::SpectrumComponent (FreqMaximizerProcessor& p)
    : processor (p)
{
    setOpaque (true);
    setMouseCursor (juce::MouseCursor::NormalCursor);
    startTimerHz (30);
}

SpectrumComponent::~SpectrumComponent()
{
    stopTimer();
}

void SpectrumComponent::resized()
{
    plotBounds = getLocalBounds().toFloat().reduced (8.0f, 8.0f);
}

void SpectrumComponent::timerCallback()
{
    processor.getSpectrumAnalyzerInput().process();
    processor.getSpectrumAnalyzerOutput().process();
    repaint();
}

float SpectrumComponent::xFromHz (float hz) const noexcept
{
    const float clamped = juce::jlimit (minHz, maxHz, hz);
    const float n = (std::log (clamped) - std::log (minHz)) / (std::log (maxHz) - std::log (minHz));
    return plotBounds.getX() + n * plotBounds.getWidth();
}

float SpectrumComponent::hzFromX (float x) const noexcept
{
    const float n = juce::jlimit (0.0f, 1.0f, (x - plotBounds.getX()) / plotBounds.getWidth());
    return std::exp (std::log (minHz) + n * (std::log (maxHz) - std::log (minHz)));
}

float SpectrumComponent::yFromDb (float db) const noexcept
{
    const float clamped = juce::jlimit (minDb, maxDb, db);
    const float n = (clamped - minDb) / (maxDb - minDb);
    return plotBounds.getBottom() - n * plotBounds.getHeight();
}

void SpectrumComponent::buildSpectrumPath (juce::Path& path,
                                           const float* mags,
                                           int numBins,
                                           double sampleRate,
                                           float baselineY) const
{
    path.clear();
    if (numBins <= 0 || sampleRate <= 0.0)
        return;

    const float xLeft  = plotBounds.getX();
    const float xRight = plotBounds.getRight();
    const float binHz  = static_cast<float> (sampleRate) / (2.0f * (numBins - 1));

    path.startNewSubPath (xLeft, baselineY);

    const int pixelStep = 1;
    for (float x = xLeft; x <= xRight; x += pixelStep)
    {
        const float hz   = hzFromX (x);
        const float bin  = hz / binHz;
        const int   ib   = juce::jlimit (1, numBins - 2, static_cast<int> (bin));
        const float frac = bin - static_cast<float> (ib);

        float db = mags[ib] * (1.0f - frac) + mags[ib + 1] * frac;
        path.lineTo (x, yFromDb (db));
    }

    path.lineTo (xRight, baselineY);
    path.closeSubPath();
}

void SpectrumComponent::paint (juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat();
    juce::ColourGradient bg (juce::Colour (0xff0c1014), full.getX(), full.getY(),
                             juce::Colour (0xff14181f), full.getX(), full.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRect (full);

    const auto pb = plotBounds;
    g.setColour (juce::Colour (0xff1c2129));
    g.fillRoundedRectangle (pb, 6.0f);

    g.setColour (juce::Colour (0xff232a35));
    for (int db = -72; db <= 0; db += 12)
    {
        const float y = yFromDb ((float) db);
        g.drawHorizontalLine ((int) y, pb.getX(), pb.getRight());
    }

    g.setColour (juce::Colour (0x33ffffff));
    g.setFont (10.0f);
    const float gridHz[] = { 30.0f, 50.0f, 100.0f, 200.0f, 500.0f,
                             1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f };
    for (float hz : gridHz)
    {
        const float x = xFromHz (hz);
        g.setColour (juce::Colour (0xff1f2630));
        g.drawVerticalLine ((int) x, pb.getY(), pb.getBottom());

        juce::String label;
        if (hz >= 1000.0f) label = juce::String (hz / 1000.0f, hz >= 10000.0f ? 0 : 0) + "k";
        else               label = juce::String ((int) hz);

        g.setColour (juce::Colour (0x55ffffff));
        g.drawText (label, juce::Rectangle<float> (x - 18.0f, pb.getBottom() - 14.0f, 36.0f, 12.0f),
                    juce::Justification::centred, false);
    }

    const float lowHz  = processor.apvts.getRawParameterValue (FreqMaximizerProcessor::paramLowCutId() )->load();
    const float highHz = processor.apvts.getRawParameterValue (FreqMaximizerProcessor::paramHighCutId())->load();
    const float ceilDb = processor.apvts.getRawParameterValue (FreqMaximizerProcessor::paramCeilingId())->load();
    const float threshDb = processor.apvts.getRawParameterValue (FreqMaximizerProcessor::paramThresholdId())->load();

    const float xLow  = xFromHz (lowHz);
    const float xHigh = xFromHz (juce::jmax (highHz, lowHz + 1.0f));

    {
        juce::Rectangle<float> bandRect (xLow, pb.getY(), xHigh - xLow, pb.getHeight());
        juce::ColourGradient bandGrad (juce::Colour (0x55ff7a3a), bandRect.getCentreX(), bandRect.getY(),
                                       juce::Colour (0x22ff7a3a), bandRect.getCentreX(), bandRect.getBottom(), false);
        g.setGradientFill (bandGrad);
        g.fillRect (bandRect);
    }

    auto& inSpec  = processor.getSpectrumAnalyzerInput();
    auto& outSpec = processor.getSpectrumAnalyzerOutput();

    juce::Path inPath;
    buildSpectrumPath (inPath, inSpec.getMagnitudesDB(), inSpec.getNumBins(),
                       inSpec.getSampleRate(), pb.getBottom());

    juce::Path outPath;
    buildSpectrumPath (outPath, outSpec.getMagnitudesDB(), outSpec.getNumBins(),
                       outSpec.getSampleRate(), pb.getBottom());

    {
        g.saveState();
        g.reduceClipRegion (pb.toNearestInt());

        juce::ColourGradient inGrad (juce::Colour (0x6048b0d8), 0.0f, pb.getY(),
                                     juce::Colour (0x1048b0d8), 0.0f, pb.getBottom(), false);
        g.setGradientFill (inGrad);
        g.fillPath (inPath);
        g.setColour (juce::Colour (0xcc7cd3ee));
        g.strokePath (inPath, juce::PathStrokeType (1.2f));

        juce::ColourGradient outGrad (juce::Colour (0x80ffb066), 0.0f, pb.getY(),
                                      juce::Colour (0x10ffb066), 0.0f, pb.getBottom(), false);
        g.setGradientFill (outGrad);
        g.fillPath (outPath);
        g.setColour (juce::Colour (0xffffd089));
        g.strokePath (outPath, juce::PathStrokeType (1.4f));

        g.restoreState();
    }

    {
        const float yCeil = yFromDb (ceilDb);
        const float yThr  = yFromDb (threshDb);

        g.setColour (juce::Colour (0x66ff5050));
        const float dash[] = { 4.0f, 4.0f };
        juce::Line<float> ceilLine (pb.getX(), yCeil, pb.getRight(), yCeil);
        g.drawDashedLine (ceilLine, dash, 2, 1.0f);

        g.setColour (juce::Colour (0x44ffaa50));
        juce::Line<float> threshLine (pb.getX(), yThr, pb.getRight(), yThr);
        g.drawDashedLine (threshLine, dash, 2, 1.0f);
    }

    auto drawHandle = [&] (float x, bool active)
    {
        const float w = active ? 4.0f : 2.0f;
        const auto col = active ? juce::Colour (0xffffd089) : juce::Colour (0xffe48a4a);
        g.setColour (col.withAlpha (0.9f));
        g.fillRect (juce::Rectangle<float> (x - w * 0.5f, pb.getY(), w, pb.getHeight()));

        g.setColour (col);
        g.fillEllipse (x - 5.0f, pb.getY() + 4.0f, 10.0f, 10.0f);
        g.fillEllipse (x - 5.0f, pb.getBottom() - 14.0f, 10.0f, 10.0f);
    };

    drawHandle (xLow,  draggingHandle == Handle::Low  || hoverHandle == Handle::Low);
    drawHandle (xHigh, draggingHandle == Handle::High || hoverHandle == Handle::High);

    {
        const float gr = processor.getCurrentGainReductionDB();
        if (gr > 0.05f)
        {
            const float w = juce::jmax (1.0f, xHigh - xLow);
            const float h = juce::jmin (gr * (pb.getHeight() / 60.0f), pb.getHeight() - 4.0f);
            juce::Rectangle<float> grRect (xLow, pb.getY() + 2.0f, w, h);
            g.setColour (juce::Colour (0x66ff4444));
            g.fillRect (grRect);
        }
    }

    g.setColour (juce::Colour (0x22ffffff));
    g.drawRoundedRectangle (pb, 6.0f, 1.0f);
}

SpectrumComponent::Handle SpectrumComponent::hitTestHandle (juce::Point<float> p) const
{
    if (! plotBounds.contains (p))
        return Handle::None;

    const float lowHz  = processor.apvts.getRawParameterValue (FreqMaximizerProcessor::paramLowCutId() )->load();
    const float highHz = processor.apvts.getRawParameterValue (FreqMaximizerProcessor::paramHighCutId())->load();
    const float xLow   = xFromHz (lowHz);
    const float xHigh  = xFromHz (juce::jmax (highHz, lowHz + 1.0f));

    if (std::abs (p.x - xLow) <= handleHitWidth)
        return Handle::Low;
    if (std::abs (p.x - xHigh) <= handleHitWidth)
        return Handle::High;
    if (p.x > xLow && p.x < xHigh)
        return Handle::Band;

    return Handle::None;
}

void SpectrumComponent::mouseMove (const juce::MouseEvent& e)
{
    const auto h = hitTestHandle (e.position);
    if (h != hoverHandle)
    {
        hoverHandle = h;
        switch (h)
        {
            case Handle::Low:
            case Handle::High: setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); break;
            case Handle::Band: setMouseCursor (juce::MouseCursor::DraggingHandCursor); break;
            default:           setMouseCursor (juce::MouseCursor::NormalCursor); break;
        }
        repaint();
    }
}

void SpectrumComponent::mouseExit (const juce::MouseEvent&)
{
    hoverHandle = Handle::None;
    setMouseCursor (juce::MouseCursor::NormalCursor);
    repaint();
}

void SpectrumComponent::mouseDown (const juce::MouseEvent& e)
{
    draggingHandle = hitTestHandle (e.position);
    dragStartLow   = processor.apvts.getRawParameterValue (FreqMaximizerProcessor::paramLowCutId() )->load();
    dragStartHigh  = processor.apvts.getRawParameterValue (FreqMaximizerProcessor::paramHighCutId())->load();
    dragStartX     = e.position.x;
    repaint();
}

void SpectrumComponent::setLowCutFromX (float x)
{
    const float hz = juce::jlimit (20.0f, 4000.0f, hzFromX (x));
    if (auto* p = processor.apvts.getParameter (FreqMaximizerProcessor::paramLowCutId()))
    {
        const auto norm = p->convertTo0to1 (hz);
        p->beginChangeGesture();
        p->setValueNotifyingHost (norm);
        p->endChangeGesture();
    }
}

void SpectrumComponent::setHighCutFromX (float x)
{
    const float hz = juce::jlimit (50.0f, 20000.0f, hzFromX (x));
    if (auto* p = processor.apvts.getParameter (FreqMaximizerProcessor::paramHighCutId()))
    {
        const auto norm = p->convertTo0to1 (hz);
        p->beginChangeGesture();
        p->setValueNotifyingHost (norm);
        p->endChangeGesture();
    }
}

void SpectrumComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (draggingHandle == Handle::Low)
    {
        setLowCutFromX (e.position.x);
    }
    else if (draggingHandle == Handle::High)
    {
        setHighCutFromX (e.position.x);
    }
    else if (draggingHandle == Handle::Band)
    {
        const float dx = e.position.x - dragStartX;
        const float xLowStart  = xFromHz (dragStartLow);
        const float xHighStart = xFromHz (dragStartHigh);
        setLowCutFromX  (xLowStart  + dx);
        setHighCutFromX (xHighStart + dx);
    }
}

void SpectrumComponent::mouseUp (const juce::MouseEvent&)
{
    draggingHandle = Handle::None;
    repaint();
}
