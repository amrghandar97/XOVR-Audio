#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// Ultra-lightweight flat LookAndFeel (Black x Silver x Red, zero shadows/animations)
class XovrLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    static inline const juce::Colour kBg       { 0xff0b0b0d };
    static inline const juce::Colour kPanel    { 0xff141417 };
    static inline const juce::Colour kPanelAlt { 0xff1a1b1f };
    static inline const juce::Colour kBorder   { 0xff2e3037 };
    static inline const juce::Colour kSilver   { 0xffd2d5da };
    static inline const juce::Colour kSilverM  { 0xff8a8f98 };
    static inline const juce::Colour kSilverD  { 0xff484b54 };
    static inline const juce::Colour kRed      { 0xffe11d2e };
    static inline const juce::Colour kRedDark  { 0xff82121c };
    static inline const juce::Colour kTrack    { 0xff2a2c34 };

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const float radius = static_cast<float>(juce::jmin(width, height)) * 0.5f - 6.0f;
        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const bool isBipolar = slider.getProperties().getWithDefault("bipolar", false);

        // Background track arc
        juce::Path track;
        track.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(kTrack);
        g.strokePath(track, juce::PathStrokeType(4.0f));

        // Active red arc
        juce::Path active;
        if (isBipolar)
        {
            const float mid = (rotaryStartAngle + rotaryEndAngle) * 0.5f;
            if (std::abs(angle - mid) > 0.01f)
            {
                active.addCentredArc(cx, cy, radius, radius, 0.0f,
                                     juce::jmin(mid, angle), juce::jmax(mid, angle), true);
                g.setColour(kRed);
                g.strokePath(active, juce::PathStrokeType(4.0f));
            }
        }
        else if (sliderPos > 0.005f)
        {
            active.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(kRed);
            g.strokePath(active, juce::PathStrokeType(4.0f));
        }

        // Flat dark knob body + thin silver rim
        const float bodyR = radius - 6.0f;
        g.setColour(kPanelAlt);
        g.fillEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour(slider.isMouseButtonDown() ? kRed : kSilverD);
        g.drawEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.3f);

        // Indicator line
        const float inner = bodyR * 0.35f;
        const float outer = bodyR - 3.0f;
        g.setColour(kSilver);
        g.drawLine(cx + std::sin(angle) * inner, cy - std::cos(angle) * inner,
                   cx + std::sin(angle) * outer, cy - std::cos(angle) * outer, 2.0f);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& btn,
                          bool, bool) override
    {
        const auto bounds = btn.getLocalBounds().toFloat().reduced(1.0f);
        const bool on = btn.getToggleState();
        const bool isBypass = btn.getComponentID() == "bypass";

        g.setColour(on ? (isBypass ? kRed : kRedDark) : kPanelAlt);
        g.fillRect(bounds);
        g.setColour(on ? kRed : kBorder);
        g.drawRect(bounds, 1.0f);
        g.setColour(kSilver);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText(btn.getButtonText(), bounds, juce::Justification::centred, false);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& btn,
                              const juce::Colour&, bool, bool down) override
    {
        const auto bounds = btn.getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(down ? kRedDark : kPanelAlt);
        g.fillRect(bounds);
        g.setColour(kBorder);
        g.drawRect(bounds, 1.0f);
    }
};

class XOVRAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit XOVRAudioProcessorEditor(XOVRAudioProcessor&);
    ~XOVRAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    XOVRAudioProcessor& processorRef;
    XovrLookAndFeel lnf;

    struct KnobSlot
    {
        juce::Slider slider;
        juce::Label title;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    static constexpr int kNumKnobs = 12;
    KnobSlot knobs[kNumKnobs];

    juce::ToggleButton btnBypass { "BYPASS" };
    juce::ToggleButton btnLimit  { "LIMIT" };
    juce::TextButton   btnReset  { "RESET" };
    juce::ComboBox     presetBox;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachBypass;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachLimit;

    void initKnob(int idx, const char* paramId, const char* labelText,
                  const char* suffix, bool bipolar, double defVal);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XOVRAudioProcessorEditor)
};
