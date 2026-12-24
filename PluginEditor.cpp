#include "PluginEditor.h"
#include "../Shared/XOVRTheme.h"
#include "../Shared/XOVRWaveformView.h"

class BackVerbBody : public juce::Component, private juce::Timer
{
public:
    explicit BackVerbBody (XOVRBackVerbProcessor& p)
        : proc (p), waveView (proc.capture, XOVRTheme::accentPurple)
    {
        auto setupKnob = [this] (juce::Slider& s, const juce::String& label) {
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 18);
            s.setName (label);
            addAndMakeVisible (s);
        };

        sourceBox.addItemList ({ "VOCAL", "INSTRUMENT" }, 1);
        lengthBox.addItemList ({ "1/2 BAR", "1 BAR", "2 BARS" }, 1);
        sourceAtt = std::make_unique<ComboAtt> (proc.apvts, "source", sourceBox);
        lengthAtt = std::make_unique<ComboAtt> (proc.apvts, "length", lengthBox);
        addAndMakeVisible (sourceBox);
        addAndMakeVisible (lengthBox);

        setupKnob (sizeKnob,  "SIZE");
        setupKnob (toneKnob,  "TONE");
        setupKnob (widthKnob, "WIDTH");
        setupKnob (tremKnob,  "TREMOLO");
        setupKnob (outKnob,   "OUTPUT");

        sizeAtt  = std::make_unique<SliderAtt> (proc.apvts, "size", sizeKnob);
        toneAtt  = std::make_unique<SliderAtt> (proc.apvts, "tone", toneKnob);
        widthAtt = std::make_unique<SliderAtt> (proc.apvts, "width", widthKnob);
        tremAtt  = std::make_unique<SliderAtt> (proc.apvts, "tremolo", tremKnob);
        outAtt   = std::make_unique<SliderAtt> (proc.apvts, "output", outKnob);

        lowCutBtn.setButtonText ("LOW CUT");
        lowCutAtt = std::make_unique<BtnAtt> (proc.apvts, "lowcut", lowCutBtn);
        addAndMakeVisible (lowCutBtn);

        captureBtn.onClick = [this] { proc.triggerCaptureToggle(); repaint(); };
        playBtn.onClick    = [this] { proc.startPlayRaw(); };
        previewBtn.onClick = [this] { proc.startPreviewWet(); };
        dragBtn.onClick    = [this] { exportAndDrag(); };

        addAndMakeVisible (captureBtn);
        addAndMakeVisible (playBtn);
        addAndMakeVisible (previewBtn);
        addAndMakeVisible (dragBtn);
        addAndMakeVisible (waveView);

        startTimerHz (24);
    }

    void timerCallback() override
    {
        waveView.repaint();
        repaint (460, 20, 200, 40);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (XOVRTheme::bgDark);
        g.setColour (XOVRTheme::panelPurple);
        g.fillRoundedRectangle (12.0f, 12.0f, getWidth() - 24.0f, getHeight() - 24.0f, 16.0f);

        g.setColour (XOVRTheme::accentPurple);
        g.setFont (juce::Font (juce::FontOptions (22.0f).withStyle ("Bold")));
        g.drawText ("BACKVERB", 28, 20, 240, 28, juce::Justification::left);

        g.setColour (XOVRTheme::textMuted);
        g.setFont (juce::Font (juce::FontOptions (10.5f)));
        g.drawText ("REVERSE REVERB. FASTER", 28, 46, 240, 16, juce::Justification::left);

        // BPM / TIME SIG
        const int bpmVal = static_cast<int> (std::round (proc.capture.detectedBpm.load()));
        g.setColour (XOVRTheme::cardPurple);
        g.fillRoundedRectangle (490.0f, 22.0f, 70.0f, 32.0f, 6.0f);
        g.fillRoundedRectangle (568.0f, 22.0f, 54.0f, 32.0f, 6.0f);
        g.setColour (XOVRTheme::textLight);
        g.setFont (juce::Font (juce::FontOptions (12.0f).withStyle ("Bold")));
        g.drawText (juce::String (bpmVal) + " BPM", 490, 22, 70, 32, juce::Justification::centred);
        g.drawText ("4/4", 568, 22, 54, 32, juce::Justification::centred);

        const juce::Slider* knobs[] { &sizeKnob, &toneKnob, &widthKnob, &tremKnob, &outKnob };
        g.setColour (XOVRTheme::textLight.withAlpha (0.85f));
        g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
        for (auto* k : knobs)
        {
            auto b = k->getBounds();
            g.drawText (k->getName(), b.getX(), b.getY() - 18, b.getWidth(), 16, juce::Justification::centred);
        }
        g.drawText ("LENGTH", lengthBox.getX(), lengthBox.getY() - 18, lengthBox.getWidth(), 16, juce::Justification::centred);
    }

    void resized() override
    {
        sourceBox.setBounds (28, 72, 160, 26);
        waveView.setBounds  (28, 108, getWidth() - 56, 122);

        const int btnY = 242;
        const int btnW = (getWidth() - 56 - 30) / 4;
        captureBtn.setBounds (28, btnY, btnW, 34);
        playBtn.setBounds    (28 + (btnW + 10), btnY, btnW, 34);
        previewBtn.setBounds (28 + (btnW + 10) * 2, btnY, btnW, 34);
        dragBtn.setBounds    (28 + (btnW + 10) * 3, btnY, btnW, 34);

        const int rowY = 308;
        lengthBox.setBounds (28,  rowY + 18, 92, 30);
        sizeKnob.setBounds  (132, rowY, 90, 92);
        toneKnob.setBounds  (230, rowY, 90, 92);
        widthKnob.setBounds (328, rowY, 90, 92);
        tremKnob.setBounds  (426, rowY, 90, 92);
        lowCutBtn.setBounds (526, rowY + 18, 94, 30);

        outKnob.setBounds ((getWidth() - 96) / 2, 412, 96, 94);
    }

private:
    XOVRBackVerbProcessor& proc;
    XOVRWaveformView waveView;
    juce::ComboBox sourceBox, lengthBox;
    juce::TextButton captureBtn { "CAPTURE" }, playBtn { "PLAY" }, previewBtn { "PREVIEW" }, dragBtn { "DRAG TO DAW" };
    juce::ToggleButton lowCutBtn;
    juce::Slider sizeKnob, toneKnob, widthKnob, tremKnob, outKnob;
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BtnAtt    = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAtt> sizeAtt, toneAtt, widthAtt, tremAtt, outAtt;
    std::unique_ptr<ComboAtt> sourceAtt, lengthAtt;
    std::unique_ptr<BtnAtt> lowCutAtt;

    void exportAndDrag()
    {
        if (! proc.capture.hasCapture.load()) return;
        proc.renderReverseReverb();

        auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                        .getChildFile ("BACKVERB_Export.wav");
        file.deleteFile();

        if (auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream()))
        {
            juce::WavAudioFormat wav;
            if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (
                    wav.createWriterFor (stream.get(), proc.getSampleRate(), 2, 24, {}, 0)))
            {
                stream.release();
                writer->writeFromAudioSampleBuffer (proc.capture.wetBuffer, 0,
                                                    proc.capture.wetBuffer.getNumSamples());
            }
        }
        performExternalDragDropOfFiles ({ file.getFullPathName() }, false);
    }
};

XOVRBackVerbEditor::XOVRBackVerbEditor (XOVRBackVerbProcessor& p) : AudioProcessorEditor (&p)
{
    setSize (650, 520);
    auto* body = new BackVerbBody (p);
    body->setBounds (getLocalBounds());
    addAndMakeVisible (body);
}

void XOVRBackVerbEditor::paint (juce::Graphics& g) { g.fillAll (XOVRTheme::bgDark); }
void XOVRBackVerbEditor::resized()
{
    if (getNumChildComponents() > 0)
        getChildComponent (0)->setBounds (getLocalBounds());
}
