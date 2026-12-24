#include "PluginProcessor.h"
#include "PluginEditor.h"

XOVRBackVerbProcessor::XOVRBackVerbProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParams())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout XOVRBackVerbProcessor::createParams()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("source", "Source", juce::StringArray { "VOCAL", "INSTRUMENT" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("length", "Length", juce::StringArray { "1/2 BAR", "1 BAR", "2 BARS" }, 1));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("size", "Size", 0.0f, 1.0f, 0.50f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("tone", "Tone", 0.0f, 1.0f, 0.50f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("width", "Width", 0.0f, 1.0f, 0.56f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("tremolo", "Tremolo", 0.0f, 1.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("lowcut", "Low Cut", true));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("output", "Output dB", -24.0f, 12.0f, -1.2f));
    return { p.begin(), p.end() };
}

void XOVRBackVerbProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (samplesPerBlock), 2 };
    lowCutFilter.prepare (spec);
    lowCutFilter.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 160.0f);

    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition(); pos.hasValue() && pos->getBpm().hasValue())
            bpm = *pos->getBpm();

    const int lenIdx = static_cast<int> (apvts.getRawParameterValue ("length")->load());
    const float bars = (lenIdx == 0 ? 0.5f : (lenIdx == 2 ? 2.0f : 1.0f));
    capture.prepare (sampleRate, 2, bars, bpm);
}

void XOVRBackVerbProcessor::triggerCaptureToggle()
{
    if (! capture.isCapturing.load())
    {
        double bpm = 120.0;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition(); pos.hasValue() && pos->getBpm().hasValue())
                bpm = *pos->getBpm();
        const int lenIdx = static_cast<int> (apvts.getRawParameterValue ("length")->load());
        const float bars = (lenIdx == 0 ? 0.5f : (lenIdx == 2 ? 2.0f : 1.0f));
        capture.prepare (currentSampleRate, 2, bars, bpm);
        capture.startCapture();
    }
    else
    {
        capture.stopCapture();
        renderReverseReverb();
    }
}

void XOVRBackVerbProcessor::renderReverseReverb()
{
    const int n = capture.rawBuffer.getNumSamples();
    const int chCount = capture.rawBuffer.getNumChannels();
    if (n <= 0) return;

    capture.wetBuffer.setSize (chCount, n, false, true, true);
    for (int ch = 0; ch < chCount; ++ch)
        capture.wetBuffer.copyFrom (ch, 0, capture.rawBuffer, ch, 0, n);

    // 1. عكس الصوت
    capture.wetBuffer.reverse (0, n);

    // 2. ضبط الريفيرب مع فرق بين وضع VOCAL و INSTRUMENT
    const int srcIdx  = static_cast<int> (apvts.getRawParameterValue ("source")->load());
    const float size  = apvts.getRawParameterValue ("size")->load();
    const float tone  = apvts.getRawParameterValue ("tone")->load();
    const float width = apvts.getRawParameterValue ("width")->load();

    juce::Reverb::Parameters rp;
    rp.roomSize = (srcIdx == 0 ? 0.25f : 0.35f) + size * 0.65f;
    rp.damping  = 1.0f - tone;
    rp.width    = width;
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;

    reverb.reset();
    reverb.setParameters (rp);
    reverb.processStereo (capture.wetBuffer.getWritePointer (0),
                          chCount > 1 ? capture.wetBuffer.getWritePointer (1) : capture.wetBuffer.getWritePointer (0),
                          n);

    // 3. عكس النتيجة النهائية
    capture.wetBuffer.reverse (0, n);

    // 4. Low Cut ديناميكي حسب المصدر
    if (apvts.getRawParameterValue ("lowcut")->load() > 0.5f)
    {
        const float cutoff = (srcIdx == 0) ? 180.0f : 110.0f;
        lowCutFilter.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, cutoff);
        juce::dsp::AudioBlock<float> block (capture.wetBuffer);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        lowCutFilter.reset();
        lowCutFilter.process (ctx);
    }

    const float outGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load());
    capture.wetBuffer.applyGain (outGain);
    capture.hasCapture.store (true);
}

void XOVRBackVerbProcessor::startPlayRaw()
{
    if (! capture.hasCapture.load()) return;
    playCursor = 0;
    isPlayingWet = false;
    isPlayingRaw = true;
}

void XOVRBackVerbProcessor::startPreviewWet()
{
    if (! capture.hasCapture.load()) return;
    renderReverseReverb();
    playCursor = 0;
    isPlayingRaw = false;
    isPlayingWet = true;
}

void XOVRBackVerbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition(); pos.hasValue() && pos->getBpm().hasValue())
            capture.detectedBpm.store (*pos->getBpm(), std::memory_order_relaxed);

    capture.pushBlock (buffer);

    if ((isPlayingWet || isPlayingRaw) && capture.hasCapture.load())
    {
        const auto& srcBuf = isPlayingWet ? capture.wetBuffer : capture.rawBuffer;
        const int total = srcBuf.getNumSamples();
        const int n = buffer.getNumSamples();
        const float tremDepth = apvts.getRawParameterValue ("tremolo")->load();
        const double tremRateHz = 6.0;

        for (int i = 0; i < n; ++i)
        {
            const float trem = isPlayingWet ? (1.0f - tremDepth * 0.5f * (1.0f + std::sin (tremoloPhase))) : 1.0f;
            tremoloPhase += juce::MathConstants<double>::twoPi * tremRateHz / currentSampleRate;

            if (playCursor < total)
            {
                for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                {
                    const int srcCh = juce::jmin (ch, srcBuf.getNumChannels() - 1);
                    buffer.setSample (ch, i, srcBuf.getSample (srcCh, playCursor) * trem);
                }
                ++playCursor;
            }
            else
            {
                isPlayingWet = false;
                isPlayingRaw = false;
                buffer.clear (i, 0, n - i);
                break;
            }
        }
    }
}

void XOVRBackVerbProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void XOVRBackVerbProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* XOVRBackVerbProcessor::createEditor() { return new XOVRBackVerbEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new XOVRBackVerbProcessor(); }
