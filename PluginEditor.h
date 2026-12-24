#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class XOVRBackVerbEditor : public juce::AudioProcessorEditor
{
public:
    explicit XOVRBackVerbEditor (XOVRBackVerbProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
};
