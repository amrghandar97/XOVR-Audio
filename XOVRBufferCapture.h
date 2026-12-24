#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

struct XOVRBufferCapture
{
    juce::AudioBuffer<float> rawBuffer;
    juce::AudioBuffer<float> wetBuffer;
    std::atomic<bool> isCapturing { false };
    std::atomic<bool> hasCapture { false };
    std::atomic<double> detectedBpm { 120.0 };
    int writePos = 0;
    int maxSamples = 48000 * 8;

    void prepare (double sampleRate, int channels, float bars, double bpm)
    {
        const double safeBpm = (bpm > 40.0 && bpm < 300.0) ? bpm : 120.0;
        detectedBpm.store (safeBpm, std::memory_order_relaxed);
        const double seconds = (bars * 4.0) * (60.0 / safeBpm);
        maxSamples = juce::jlimit (4096, static_cast<int> (sampleRate * 16.0),
                                   static_cast<int> (seconds * sampleRate));
        rawBuffer.setSize (juce::jmax (1, channels), maxSamples, false, true, true);
        wetBuffer.setSize (juce::jmax (1, channels), maxSamples, false, true, true);
        writePos = 0;
    }

    void startCapture()
    {
        writePos = 0;
        rawBuffer.clear();
        isCapturing.store (true, std::memory_order_release);
    }

    void stopCapture()
    {
        isCapturing.store (false, std::memory_order_release);
        if (writePos > 0)
        {
            rawBuffer.setSize (rawBuffer.getNumChannels(), writePos, true, false, true);
            hasCapture.store (true, std::memory_order_release);
        }
    }

    void pushBlock (const juce::AudioBuffer<float>& input)
    {
        if (! isCapturing.load (std::memory_order_acquire))
            return;

        const int numCh = juce::jmin (rawBuffer.getNumChannels(), input.getNumChannels());
        const int numSamples = input.getNumSamples();

        for (int i = 0; i < numSamples; ++i)
        {
            if (writePos >= maxSamples)
            {
                stopCapture();
                break;
            }
            for (int ch = 0; ch < numCh; ++ch)
                rawBuffer.setSample (ch, writePos, input.getSample (ch, i));
            ++writePos;
        }
    }
};
