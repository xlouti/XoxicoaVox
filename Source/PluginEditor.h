#pragma once
#include "PluginProcessor.h"
#include "ui/LookAndFeel.h"
#include "ui/FormantView.h"
#include "ui/StepGrid.h"

class XoxicoaVoxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int kW = 900, kH = 560;
    explicit XoxicoaVoxEditor (XoxicoaVoxProcessor&);
    ~XoxicoaVoxEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    // test hooks
    xvx::ui::FormantView& getView() { return view; }
    xvx::ui::StepGrid& getGrid() { return grid; }
    void clickGenerate() { if (generateBtn.onClick) generateBtn.onClick(); }
    void setGenStyle (int s) { styleBox.setSelectedId (s + 1, juce::sendNotificationSync); }
    void setWild (float w) { wildSlider.setValue (w, juce::sendNotificationSync); }
    void tick() { timerCallback(); }

private:
    void timerCallback() override;
    struct Knob
    {
        xvx::ui::XfxKnob s; juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a;
    };
    void makeKnob (Knob& k, const char* id, const juce::String& label, const juce::String& tip);
    void placeKnob (Knob& k, juce::Rectangle<int> r);
    void showPresetMenu();
    void rotatePattern (int dir);

    XoxicoaVoxProcessor& proc;
    xvx::ui::LookAndFeel lnf;
    xvx::ui::FormantView view;
    xvx::ui::StepGrid grid;
    Knob vowel, size, reso, buzz, breath, mix, voices, drift, vibrato, width, out, chop, syllable, consonant, length, glide;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, presetBtn, generateBtn { "GENERATE" }, rotL { "<<" }, rotR { ">>" };
    juce::ToggleButton seqBtn { "VOWEL SEQ" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> seqA;
    juce::ComboBox styleBox, rateBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rateA;
    juce::Slider wildSlider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::TooltipWindow tips { this, 600 };
    juce::String shownName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XoxicoaVoxEditor)
};
