#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "../Shared/XOVRBufferCapture.h"

class XOVRBackVerbProcessor : public juce::AudioProcessor
{
public:
    XOVRBackVerbProcessor();
    ~XOVRBackVerbProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "BACKVERB"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void triggerCaptureToggle();
    void renderReverseReverb();
    void startPlayRaw();
    void startPreviewWet();

    juce::AudioProcessorValueTreeState apvts;
    XOVRBufferCapture capture;

    int playCursor = 0;
    bool isPlayingWet = false;
    bool isPlayingRaw = false;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParams();

    juce::Reverb reverb;
    juce::dsp::IIR::Filter<float> lowCutFilter;
    double currentSampleRate = 44100.0;
    double tremoloPhase = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XOVRBackVerbProcessor)
};
