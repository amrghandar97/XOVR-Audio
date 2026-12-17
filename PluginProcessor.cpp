#include "PluginProcessor.h"
#include "PluginEditor.h"

XOVRAudioProcessor::XOVRAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
    pHpf    = apvts.getRawParameterValue(ID_HPF);
    pLow    = apvts.getRawParameterValue(ID_LOW);
    pMid    = apvts.getRawParameterValue(ID_MID);
    pMidQ   = apvts.getRawParameterValue(ID_MID_Q);
    pHigh   = apvts.getRawParameterValue(ID_HIGH);
    pLpf    = apvts.getRawParameterValue(ID_LPF);
    pXovrF  = apvts.getRawParameterValue(ID_XOVR_FREQ);
    pXovrB  = apvts.getRawParameterValue(ID_XOVR_BAL);
    pComp   = apvts.getRawParameterValue(ID_COMP);
    pDrive  = apvts.getRawParameterValue(ID_DRIVE);
    pWidth  = apvts.getRawParameterValue(ID_WIDTH);
    pOutput = apvts.getRawParameterValue(ID_OUTPUT);
    pBypass = apvts.getRawParameterValue(ID_BYPASS);
    pLimit  = apvts.getRawParameterValue(ID_LIMIT);
}

juce::AudioProcessorValueTreeState::ParameterLayout XOVRAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_HPF, 1 }, "HPF",
        juce::NormalisableRange<float>(20.0f, 500.0f, 1.0f, 0.4f), 20.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_LOW, 1 }, "Low Shelf",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_MID, 1 }, "Mid Bell",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_MID_Q, 1 }, "Mid Q",
        juce::NormalisableRange<float>(0.4f, 4.0f, 0.05f, 0.5f), 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_HIGH, 1 }, "High Shelf",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_LPF, 1 }, "LPF",
        juce::NormalisableRange<float>(2000.0f, 20000.0f, 10.0f, 0.4f), 20000.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_XOVR_FREQ, 1 }, "XOVR Freq",
        juce::NormalisableRange<float>(200.0f, 4000.0f, 1.0f, 0.45f), 800.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_XOVR_BAL, 1 }, "Lo/Hi Bal",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_COMP, 1 }, "Comp",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_DRIVE, 1 }, "Drive",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_WIDTH, 1 }, "Width",
        juce::NormalisableRange<float>(0.0f, 200.0f, 1.0f), 100.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ID_OUTPUT, 1 }, "Output",
        juce::NormalisableRange<float>(-18.0f, 6.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ID_BYPASS, 1 }, "Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ID_LIMIT, 1 }, "Limiter", true));

    return { params.begin(), params.end() };
}

void XOVRAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate > 8000.0 ? sampleRate : 44100.0;

    hpf.reset();
    lowShelf.reset();
    midBell.reset();
    highShelf.reset();
    lpf.reset();
    xoverLp1.reset();
    xoverLp2.reset();
    xoverHp1.reset();
    xoverHp2.reset();

    compEnv = 0.0;
    compAtkCoeff = std::exp(-1.0 / (currentSampleRate * 0.008)); // 8 ms attack
    compRelCoeff = std::exp(-1.0 / (currentSampleRate * 0.120)); // 120 ms release

    // Force coefficient refresh on next block
    lastHpf = lastLpf = lastXovrF = lastMidQ = -1.f;
    lastLow = lastMid = lastHigh = lastXovrB = -99.f;
}

void XOVRAudioProcessor::releaseResources()
{
    hpf.reset();
    lowShelf.reset();
    midBell.reset();
    highShelf.reset();
    lpf.reset();
    xoverLp1.reset();
    xoverLp2.reset();
    xoverHp1.reset();
    xoverHp2.reset();
}

bool XOVRAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

inline double XOVRAudioProcessor::softLimit(double x) noexcept
{
    const double a = std::abs(x);
    if (a <= 0.78) return x;
    const double over = a - 0.78;
    const double lim = 0.78 + 0.20 * (over / (0.20 + over));
    return x >= 0.0 ? lim : -lim;
}

inline double XOVRAudioProcessor::softSaturate(double x, double amount) noexcept
{
    if (amount <= 0.001) return x;
    const double k = 1.0 + amount * 3.2;
    const double y = std::tanh(x * k) / std::tanh(k);
    return x + (y - x) * amount;
}

void XOVRAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = getTotalNumInputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = numChannels; ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, numSamples);

    if (pBypass->load() > 0.5f || numSamples == 0 || numChannels == 0)
        return;

    const float hpfF   = pHpf->load();
    const float lowDb  = pLow->load();
    const float midDb  = pMid->load();
    const float midQ   = pMidQ->load();
    const float highDb = pHigh->load();
    const float lpfF   = pLpf->load();
    const float xovrF  = pXovrF->load();
    const float xovrB  = pXovrB->load();
    const double compAmt  = pComp->load() * 0.01;
    const double driveAmt = pDrive->load() * 0.01;
    const double width    = pWidth->load() * 0.01;
    const double outGain  = std::pow(10.0, static_cast<double>(pOutput->load()) / 20.0);
    const bool useLimit   = pLimit->load() > 0.5f;

    // Update coefficients only when parameter actually changed (saves CPU on SQ1)
    if (hpfF != lastHpf) { hpf.setHighPass(currentSampleRate, hpfF, kButterworthQ); lastHpf = hpfF; }
    if (lowDb != lastLow) { lowShelf.setLowShelf(currentSampleRate, 95.0, lowDb); lastLow = lowDb; }
    if (midDb != lastMid || midQ != lastMidQ) { midBell.setPeaking(currentSampleRate, 1200.0, midDb, midQ); lastMid = midDb; lastMidQ = midQ; }
    if (highDb != lastHigh) { highShelf.setHighShelf(currentSampleRate, 8000.0, highDb); lastHigh = highDb; }
    if (lpfF != lastLpf) { lpf.setLowPass(currentSampleRate, lpfF, kButterworthQ); lastLpf = lpfF; }
    if (xovrF != lastXovrF)
    {
        xoverLp1.setLowPass(currentSampleRate, xovrF, kButterworthQ);
        xoverLp2.setLowPass(currentSampleRate, xovrF, kButterworthQ);
        xoverHp1.setHighPass(currentSampleRate, xovrF, kButterworthQ);
        xoverHp2.setHighPass(currentSampleRate, xovrF, kButterworthQ);
        lastXovrF = xovrF;
    }

    const bool doHpf   = hpfF > 21.5f;
    const bool doLow   = std::abs(lowDb) > 0.05f;
    const bool doMid   = std::abs(midDb) > 0.05f;
    const bool doHigh  = std::abs(highDb) > 0.05f;
    const bool doLpf   = lpfF < 19800.0f;
    const bool doXovr  = std::abs(xovrB) > 0.05f;
    const bool doComp  = compAmt > 0.005;
    const bool doDrive = driveAmt > 0.005;
    const bool doWidth = (numChannels >= 2) && (std::abs(width - 1.0) > 0.01);

    const double halfBal = xovrB * 0.5;
    const double loGain = std::pow(10.0, -halfBal / 20.0);
    const double hiGain = std::pow(10.0,  halfBal / 20.0);

    // One-knob compressor tuning (smooth musical threshold + ratio + makeup)
    const double compThresh = 1.0 - compAmt * 0.72; // down to ~0.28 linear (-11 dB)
    const double compSlope  = compAmt * 0.65;       // up to ~3:1 effective slope
    const double compMakeup = 1.0 + compAmt * 0.45;

    float* chL = buffer.getWritePointer(0);
    float* chR = numChannels >= 2 ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        double l = static_cast<double>(chL[i]);
        double r = chR ? static_cast<double>(chR[i]) : l;

        if (doHpf)  { l = hpf.processSample(l, 0); if (chR) r = hpf.processSample(r, 1); else r = l; }
        if (doLow)  { l = lowShelf.processSample(l, 0); if (chR) r = lowShelf.processSample(r, 1); else r = l; }
        if (doMid)  { l = midBell.processSample(l, 0); if (chR) r = midBell.processSample(r, 1); else r = l; }
        if (doHigh) { l = highShelf.processSample(l, 0); if (chR) r = highShelf.processSample(r, 1); else r = l; }
        if (doLpf)  { l = lpf.processSample(l, 0); if (chR) r = lpf.processSample(r, 1); else r = l; }

        if (doXovr)
        {
            const double loL = xoverLp2.processSample(xoverLp1.processSample(l, 0), 0);
            const double hiL = xoverHp2.processSample(xoverHp1.processSample(l, 0), 0);
            l = loL * loGain + hiL * hiGain;

            if (chR)
            {
                const double loR = xoverLp2.processSample(xoverLp1.processSample(r, 1), 1);
                const double hiR = xoverHp2.processSample(xoverHp1.processSample(r, 1), 1);
                r = loR * loGain + hiR * hiGain;
            }
            else
            {
                r = l;
            }
        }

        if (doDrive)
        {
            l = softSaturate(l, driveAmt);
            if (chR) r = softSaturate(r, driveAmt); else r = l;
        }

        if (doComp)
        {
            const double peak = std::max(std::abs(l), std::abs(r));
            const double coeff = peak > compEnv ? compAtkCoeff : compRelCoeff;
            compEnv = coeff * compEnv + (1.0 - coeff) * peak;

            double g = 1.0;
            if (compEnv > compThresh)
            {
                const double over = compEnv - compThresh;
                const double target = compThresh + over * (1.0 - compSlope);
                g = target / (compEnv + 1.0e-9);
            }
            g *= compMakeup;
            l *= g;
            r *= g;
        }

        if (doWidth)
        {
            const double mid = (l + r) * 0.5;
            const double side = (l - r) * 0.5 * width;
            l = mid + side;
            r = mid - side;
        }

        l *= outGain;
        r *= outGain;

        if (useLimit)
        {
            l = softLimit(l);
            r = softLimit(r);
        }

        chL[i] = static_cast<float>(l);
        if (chR) chR[i] = static_cast<float>(r);
    }
}

void XOVRAudioProcessor::setParam(const char* id, float value)
{
    if (auto* p = apvts.getParameter(id))
        p->setValueNotifyingHost(p->convertTo0to1(value));
}

const juce::String XOVRAudioProcessor::getProgramName(int index)
{
    switch (index)
    {
        case 0: return "FLAT";
        case 1: return "WARM";
        case 2: return "VOCAL";
        case 3: return "BASS";
        case 4: return "AIR";
        case 5: return "MASTER";
        default: return "FLAT";
    }
}

void XOVRAudioProcessor::setCurrentProgram(int index)
{
    currentProgram = juce::jlimit(0, 5, index);
    switch (currentProgram)
    {
        case 0: // FLAT
            setParam(ID_HPF, 20.f); setParam(ID_LOW, 0.f); setParam(ID_MID, 0.f); setParam(ID_MID_Q, 1.0f);
            setParam(ID_HIGH, 0.f); setParam(ID_LPF, 20000.f); setParam(ID_XOVR_FREQ, 800.f); setParam(ID_XOVR_BAL, 0.f);
            setParam(ID_COMP, 0.f); setParam(ID_DRIVE, 0.f); setParam(ID_WIDTH, 100.f); setParam(ID_OUTPUT, 0.f);
            break;
        case 1: // WARM
            setParam(ID_HPF, 30.f); setParam(ID_LOW, 3.0f); setParam(ID_MID, -1.0f); setParam(ID_MID_Q, 0.9f);
            setParam(ID_HIGH, -1.5f); setParam(ID_LPF, 16500.f); setParam(ID_XOVR_FREQ, 650.f); setParam(ID_XOVR_BAL, -2.0f);
            setParam(ID_COMP, 20.f); setParam(ID_DRIVE, 25.f); setParam(ID_WIDTH, 105.f); setParam(ID_OUTPUT, -1.0f);
            break;
        case 2: // VOCAL
            setParam(ID_HPF, 90.f); setParam(ID_LOW, -2.0f); setParam(ID_MID, 3.5f); setParam(ID_MID_Q, 1.4f);
            setParam(ID_HIGH, 2.0f); setParam(ID_LPF, 18000.f); setParam(ID_XOVR_FREQ, 1200.f); setParam(ID_XOVR_BAL, 2.5f);
            setParam(ID_COMP, 40.f); setParam(ID_DRIVE, 15.f); setParam(ID_WIDTH, 92.f); setParam(ID_OUTPUT, -1.0f);
            break;
        case 3: // BASS
            setParam(ID_HPF, 28.f); setParam(ID_LOW, 5.5f); setParam(ID_MID, -1.5f); setParam(ID_MID_Q, 1.0f);
            setParam(ID_HIGH, 1.0f); setParam(ID_LPF, 19000.f); setParam(ID_XOVR_FREQ, 350.f); setParam(ID_XOVR_BAL, -4.0f);
            setParam(ID_COMP, 35.f); setParam(ID_DRIVE, 20.f); setParam(ID_WIDTH, 108.f); setParam(ID_OUTPUT, -2.5f);
            break;
        case 4: // AIR
            setParam(ID_HPF, 35.f); setParam(ID_LOW, 0.5f); setParam(ID_MID, 0.5f); setParam(ID_MID_Q, 1.2f);
            setParam(ID_HIGH, 4.5f); setParam(ID_LPF, 20000.f); setParam(ID_XOVR_FREQ, 2400.f); setParam(ID_XOVR_BAL, 3.0f);
            setParam(ID_COMP, 15.f); setParam(ID_DRIVE, 10.f); setParam(ID_WIDTH, 125.f); setParam(ID_OUTPUT, -1.5f);
            break;
        case 5: // MASTER
            setParam(ID_HPF, 26.f); setParam(ID_LOW, 1.5f); setParam(ID_MID, 0.5f); setParam(ID_MID_Q, 0.8f);
            setParam(ID_HIGH, 1.5f); setParam(ID_LPF, 19500.f); setParam(ID_XOVR_FREQ, 900.f); setParam(ID_XOVR_BAL, 0.5f);
            setParam(ID_COMP, 28.f); setParam(ID_DRIVE, 12.f); setParam(ID_WIDTH, 112.f); setParam(ID_OUTPUT, -0.5f);
            break;
    }
}

void XOVRAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void XOVRAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* XOVRAudioProcessor::createEditor()
{
    return new XOVRAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new XOVRAudioProcessor();
}
