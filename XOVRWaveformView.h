#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "XOVRBufferCapture.h"

class XOVRWaveformView : public juce::Component
{
public:
    explicit XOVRWaveformView (XOVRBufferCapture& cap, juce::Colour waveColour)
        : capture (cap), colour (waveColour) {}

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff07070d));
        g.fillRoundedRectangle (bounds, 10.0f);

        g.setColour (colour.withAlpha (0.35f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 10.0f, 1.0f);

        if (capture.isCapturing.load())
        {
            g.setColour (juce::Colours::red.withAlpha (0.85f));
            g.setFont (juce::Font (juce::FontOptions (13.0f).withStyle ("Bold")));
            g.drawText ("CAPTURING AUDIO... Click CAPTURE again to stop",
                        getLocalBounds(), juce::Justification::centred);
            return;
        }

        const auto& buf = capture.hasCapture.load() ? capture.wetBuffer : capture.rawBuffer;
        const int numSamples = buf.getNumSamples();
        if (numSamples <= 1)
        {
            g.setColour (juce::Colours::white.withAlpha (0.45f));
            g.drawText ("Press CAPTURE, play audio, then press CAPTURE again",
                        getLocalBounds(), juce::Justification::centred);
            return;
        }

        const int width = juce::jmax (1, getWidth() - 16);
        const float midY = bounds.getCentreY();
        const float amp = bounds.getHeight() * 0.42f;

        juce::Path wave;
        wave.startNewSubPath (8.0f, midY);

        const int step = juce::jmax (1, numSamples / width);
        for (int x = 0; x < width; ++x)
        {
            const int start = juce::jmin (numSamples - 1, x * step);
            const int end   = juce::jmin (numSamples, start + step);
            float peak = 0.0f;
            for (int i = start; i < end; ++i)
                peak = juce::jmax (peak, std::abs (buf.getSample (0, i)));

            wave.lineTo (8.0f + static_cast<float> (x), midY - peak * amp);
        }

        for (int x = width - 1; x >= 0; --x)
        {
            const int start = juce::jmin (numSamples - 1, x * step);
            const int end   = juce::jmin (numSamples, start + step);
            float peak = 0.0f;
            for (int i = start; i < end; ++i)
                peak = juce::jmax (peak, std::abs (buf.getSample (0, i)));

            wave.lineTo (8.0f + static_cast<float> (x), midY + peak * amp);
        }
        wave.closeSubPath();

        g.setColour (colour.withAlpha (0.85f));
        g.fillPath (wave);
    }

private:
    XOVRBufferCapture& capture;
    juce::Colour colour;
};
