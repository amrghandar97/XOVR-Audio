#include "PluginEditor.h"

XOVRAudioProcessorEditor::XOVRAudioProcessorEditor(XOVRAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setLookAndFeel(&lnf);
    setSize(760, 392);
    setResizable(false, false);

    // Row 1: TONE & FILTERS (6 knobs)
    initKnob(0, XOVRAudioProcessor::ID_HPF,       "HPF",        " Hz", false, 20.0);
    initKnob(1, XOVRAudioProcessor::ID_LOW,       "LOW SHELF",  " dB", true,  0.0);
    initKnob(2, XOVRAudioProcessor::ID_MID,       "MID BELL",   " dB", true,  0.0);
    initKnob(3, XOVRAudioProcessor::ID_MID_Q,     "MID Q",      "",    false, 1.0);
    initKnob(4, XOVRAudioProcessor::ID_HIGH,      "HIGH SHELF", " dB", true,  0.0);
    initKnob(5, XOVRAudioProcessor::ID_LPF,       "LPF",        " Hz", false, 20000.0);

    // Row 2: CROSSOVER & DYNAMICS (6 knobs)
    initKnob(6,  XOVRAudioProcessor::ID_XOVR_FREQ, "XOVR FREQ",  " Hz", false, 800.0);
    initKnob(7,  XOVRAudioProcessor::ID_XOVR_BAL,  "LO/HI BAL",  " dB", true,  0.0);
    initKnob(8,  XOVRAudioProcessor::ID_COMP,      "COMP",       " %",  false, 0.0);
    initKnob(9,  XOVRAudioProcessor::ID_DRIVE,     "DRIVE",      " %",  false, 0.0);
    initKnob(10, XOVRAudioProcessor::ID_WIDTH,     "WIDTH",      " %",  true,  100.0);
    initKnob(11, XOVRAudioProcessor::ID_OUTPUT,    "OUTPUT",     " dB", true,  0.0);

    // Top controls
    btnBypass.setComponentID("bypass");
    addAndMakeVisible(btnBypass);
    attachBypass = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processorRef.apvts, XOVRAudioProcessor::ID_BYPASS, btnBypass);

    btnLimit.setComponentID("limit");
    addAndMakeVisible(btnLimit);
    attachLimit = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processorRef.apvts, XOVRAudioProcessor::ID_LIMIT, btnLimit);

    btnReset.onClick = [this] { processorRef.setCurrentProgram(0); presetBox.setSelectedId(1, juce::dontSendNotification); };
    addAndMakeVisible(btnReset);

    for (int i = 0; i < processorRef.getNumPrograms(); ++i)
        presetBox.addItem(processorRef.getProgramName(i), i + 1);
    presetBox.setSelectedId(processorRef.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setColour(juce::ComboBox::backgroundColourId, XovrLookAndFeel::kPanelAlt);
    presetBox.setColour(juce::ComboBox::outlineColourId, XovrLookAndFeel::kBorder);
    presetBox.setColour(juce::ComboBox::textColourId, XovrLookAndFeel::kSilver);
    presetBox.setColour(juce::ComboBox::arrowColourId, XovrLookAndFeel::kRed);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) processorRef.setCurrentProgram(idx);
    };
    addAndMakeVisible(presetBox);
}

XOVRAudioProcessorEditor::~XOVRAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void XOVRAudioProcessorEditor::initKnob(int idx, const char* paramId, const char* labelText,
                                        const char* suffix, bool bipolar, double defVal)
{
    auto& k = knobs[idx];
    k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 78, 16);
    k.slider.setColour(juce::Slider::textBoxTextColourId, XovrLookAndFeel::kSilver);
    k.slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    k.slider.setTextValueSuffix(suffix);
    k.slider.setDoubleClickReturnValue(true, defVal);
    k.slider.getProperties().set("bipolar", bipolar);
    addAndMakeVisible(k.slider);

    k.title.setText(labelText, juce::dontSendNotification);
    k.title.setJustificationType(juce::Justification::centred);
    k.title.setColour(juce::Label::textColourId, XovrLookAndFeel::kSilverM);
    k.title.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    addAndMakeVisible(k.title);

    k.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, paramId, k.slider);
}

void XOVRAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(XovrLookAndFeel::kBg);

    // Header bar
    g.setColour(XovrLookAndFeel::kPanel);
    g.fillRect(0, 0, getWidth(), 48);
    g.setColour(XovrLookAndFeel::kRed);
    g.fillRect(0, 0, 5, 48);
    g.setColour(XovrLookAndFeel::kBorder);
    g.drawLine(0.0f, 48.0f, static_cast<float>(getWidth()), 48.0f, 1.0f);

    // Brand text
    g.setColour(XovrLookAndFeel::kSilver);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("XOVR", 16, 10, 68, 28, juce::Justification::centredLeft, false);

    g.setColour(XovrLookAndFeel::kRed);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText("AUDIO", 82, 13, 60, 24, juce::Justification::centredLeft, false);

    g.setColour(XovrLookAndFeel::kSilverD);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("VST3  •  ARM64 LITE", 142, 15, 130, 20, juce::Justification::centredLeft, false);

    // Row 1 panel
    g.setColour(XovrLookAndFeel::kPanel);
    g.fillRect(14, 60, 732, 152);
    g.setColour(XovrLookAndFeel::kBorder);
    g.drawRect(14, 60, 732, 152, 1);
    g.setColour(XovrLookAndFeel::kSilverD);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("TONE & FILTERS", 24, 66, 200, 14, juce::Justification::centredLeft, false);

    // Row 2 panel
    g.setColour(XovrLookAndFeel::kPanel);
    g.fillRect(14, 224, 732, 152);
    g.setColour(XovrLookAndFeel::kBorder);
    g.drawRect(14, 224, 732, 152, 1);
    g.setColour(XovrLookAndFeel::kSilverD);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("CROSSOVER & DYNAMICS", 24, 230, 240, 14, juce::Justification::centredLeft, false);
}

void XOVRAudioProcessorEditor::resized()
{
    presetBox.setBounds(430, 12, 92, 24);
    btnBypass.setBounds(530, 12, 68, 24);
    btnLimit.setBounds(606, 12, 64, 24);
    btnReset.setBounds(678, 12, 68, 24);

    constexpr int cols = 6;
    constexpr int cellW = 118;
    constexpr int startX = 26;

    for (int i = 0; i < kNumKnobs; ++i)
    {
        const int row = i / cols;
        const int col = i % cols;
        const int x = startX + col * cellW;
        const int y = (row == 0 ? 84 : 248);

        knobs[i].title.setBounds(x, y, cellW - 8, 16);
        knobs[i].slider.setBounds(x + 8, y + 16, cellW - 24, 102);
    }
}
