#pragma once

#include <JuceHeader.h>
#include <cmath>

// Lightweight double-precision Direct Form II Transposed Biquad
struct XovrBiquad
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    double z1[2] = { 0.0, 0.0 };
    double z2[2] = { 0.0, 0.0 };

    void reset() noexcept
    {
        z1[0] = z1[1] = 0.0;
        z2[0] = z2[1] = 0.0;
    }

    static double clampVal(double v, double lo, double hi) noexcept
    {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    void setLowPass(double sr, double freq, double q) noexcept
    {
        const double w0 = 2.0 * juce::MathConstants<double>::pi * clampVal(freq, 20.0, sr * 0.45) / sr;
        const double c = std::cos(w0);
        const double s = std::sin(w0);
        const double alpha = s / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = ((1.0 - c) * 0.5) / a0;
        b1 = (1.0 - c) / a0;
        b2 = b0;
        a1 = (-2.0 * c) / a0;
        a2 = (1.0 - alpha) / a0;
    }

    void setHighPass(double sr, double freq, double q) noexcept
    {
        const double w0 = 2.0 * juce::MathConstants<double>::pi * clampVal(freq, 10.0, sr * 0.45) / sr;
        const double c = std::cos(w0);
        const double s = std::sin(w0);
        const double alpha = s / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = ((1.0 + c) * 0.5) / a0;
        b1 = -(1.0 + c) / a0;
        b2 = b0;
        a1 = (-2.0 * c) / a0;
        a2 = (1.0 - alpha) / a0;
    }

    void setLowShelf(double sr, double freq, double gainDb, double slope = 0.9) noexcept
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * clampVal(freq, 20.0, sr * 0.45) / sr;
        const double c = std::cos(w0);
        const double s = std::sin(w0);
        const double alpha = (s * 0.5) * std::sqrt((A + 1.0 / A) * (1.0 / slope - 1.0) + 2.0);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
        const double a0 = (A + 1.0) + (A - 1.0) * c + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0) - (A - 1.0) * c + twoSqrtAAlpha)) / a0;
        b1 = (2.0 * A * ((A - 1.0) - (A + 1.0) * c)) / a0;
        b2 = (A * ((A + 1.0) - (A - 1.0) * c - twoSqrtAAlpha)) / a0;
        a1 = (-2.0 * ((A - 1.0) + (A + 1.0) * c)) / a0;
        a2 = ((A + 1.0) + (A - 1.0) * c - twoSqrtAAlpha) / a0;
    }

    void setHighShelf(double sr, double freq, double gainDb, double slope = 0.9) noexcept
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * clampVal(freq, 20.0, sr * 0.45) / sr;
        const double c = std::cos(w0);
        const double s = std::sin(w0);
        const double alpha = (s * 0.5) * std::sqrt((A + 1.0 / A) * (1.0 / slope - 1.0) + 2.0);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
        const double a0 = (A + 1.0) - (A - 1.0) * c + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0) + (A - 1.0) * c + twoSqrtAAlpha)) / a0;
        b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * c)) / a0;
        b2 = (A * ((A + 1.0) + (A - 1.0) * c - twoSqrtAAlpha)) / a0;
        a1 = (2.0 * ((A - 1.0) - (A + 1.0) * c)) / a0;
        a2 = ((A + 1.0) - (A - 1.0) * c - twoSqrtAAlpha) / a0;
    }

    void setPeaking(double sr, double freq, double gainDb, double q) noexcept
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * clampVal(freq, 20.0, sr * 0.45) / sr;
        const double c = std::cos(w0);
        const double s = std::sin(w0);
        const double alpha = s / (2.0 * clampVal(q, 0.25, 8.0));
        const double a0 = 1.0 + alpha / A;
        b0 = (1.0 + alpha * A) / a0;
        b1 = (-2.0 * c) / a0;
        b2 = (1.0 - alpha * A) / a0;
        a1 = (-2.0 * c) / a0;
        a2 = (1.0 - alpha / A) / a0;
    }

    inline double processSample(double x, int ch) noexcept
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        if (std::abs(z1[ch]) < 1.0e-24) z1[ch] = 0.0;
        if (std::abs(z2[ch]) < 1.0e-24) z2[ch] = 0.0;
        return y;
    }
};

class XOVRAudioProcessor final : public juce::AudioProcessor
{
public:
    XOVRAudioProcessor();
    ~XOVRAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 6; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Atomic parameter IDs
    static constexpr const char* ID_HPF       = "hpf";
    static constexpr const char* ID_LOW       = "low";
    static constexpr const char* ID_MID       = "mid";
    static constexpr const char* ID_MID_Q     = "midQ";
    static constexpr const char* ID_HIGH      = "high";
    static constexpr const char* ID_LPF       = "lpf";
    static constexpr const char* ID_XOVR_FREQ = "xovrFreq";
    static constexpr const char* ID_XOVR_BAL  = "xovrBal";
    static constexpr const char* ID_COMP      = "comp";
    static constexpr const char* ID_DRIVE     = "drive";
    static constexpr const char* ID_WIDTH     = "width";
    static constexpr const char* ID_OUTPUT    = "output";
    static constexpr const char* ID_BYPASS    = "bypass";
    static constexpr const char* ID_LIMIT     = "limit";

private:
    static constexpr double kButterworthQ = 0.7071067811865476;

    double currentSampleRate = 44100.0;
    int currentProgram = 0;

    // DSP Filters
    XovrBiquad hpf, lowShelf, midBell, highShelf, lpf;
    XovrBiquad xoverLp1, xoverLp2, xoverHp1, xoverHp2;

    // Compressor envelope state (ultra-lightweight peak detector)
    double compEnv = 0.0;
    double compAtkCoeff = 0.0;
    double compRelCoeff = 0.0;

    // Cached parameter values to avoid redundant trig updates per block
    float lastHpf = -1.f, lastLow = -99.f, lastMid = -99.f, lastMidQ = -1.f;
    float lastHigh = -99.f, lastLpf = -1.f, lastXovrF = -1.f, lastXovrB = -99.f;

    // Cached raw pointers (lock-free, zero lookup overhead in audio thread)
    std::atomic<float>* pHpf = nullptr;
    std::atomic<float>* pLow = nullptr;
    std::atomic<float>* pMid = nullptr;
    std::atomic<float>* pMidQ = nullptr;
    std::atomic<float>* pHigh = nullptr;
    std::atomic<float>* pLpf = nullptr;
    std::atomic<float>* pXovrF = nullptr;
    std::atomic<float>* pXovrB = nullptr;
    std::atomic<float>* pComp = nullptr;
    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pWidth = nullptr;
    std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pBypass = nullptr;
    std::atomic<float>* pLimit = nullptr;

    void setParam(const char* id, float value);
    static inline double softLimit(double x) noexcept;
    static inline double softSaturate(double x, double amount) noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XOVRAudioProcessor)
};
