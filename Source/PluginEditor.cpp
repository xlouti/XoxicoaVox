#include "PluginEditor.h"

using namespace xvx;
using namespace xvx::ui;

XoxicoaVoxEditor::XoxicoaVoxEditor (XoxicoaVoxProcessor& p)
    : juce::AudioProcessorEditor (p), proc (p), view (p), grid (p)
{
    setLookAndFeel (&lnf);
    setOpaque (true);
    addAndMakeVisible (view);
    addAndMakeVisible (grid);

    makeKnob (vowel, ID::vowel, "VOWEL", "A - E - I - O - U and every blend in between. With VOWEL SEQ on, it shifts the whole pattern");
    makeKnob (size, ID::size, "SIZE", "Vocal tract size: left = giant / deep man, right = small / chipmunk");
    makeKnob (reso, ID::reso, "RESONANCE", "How sharp the vowel peaks are: low = soft and smooth, high = singing, whistly");
    makeKnob (buzz, ID::buzz, "BUZZ", "Throat buzz: adds harmonics so even soft sounds (bells, 808s, keys) can 'say' the vowel");
    makeKnob (breath, ID::breath, "BREATH", "Whisper / air noise shaped by the vowel and following your sound's level");
    makeKnob (mix, ID::mix, "MIX", "Dry / wet");
    makeKnob (voices, ID::voices, "VOICES", "Solo, or a choir of up to 6 singers, each with its own mouth size, timing and pan");
    makeKnob (drift, ID::drift, "DRIFT", "How loosely the singers follow each other: pitch wander, mouth wander and timing spread");
    makeKnob (vibrato, ID::vibrato, "VIBRATO", "Singer vibrato (about 5 Hz, up to ~30 cents)");
    makeKnob (width, ID::width, "WIDTH", "Stereo spread of the singers (and the left / right mouth offset)");
    makeKnob (out, ID::out, "OUTPUT", "Output level");
    makeKnob (chop, ID::chop, "CHOP", "Vocal-chop gate on the step grid: rests go silent, each step becomes a syllable");
    makeKnob (syllable, ID::syllable, "SYLLABLE", "Length of each chop: short 'ta' to long 'aah'");
    makeKnob (consonant, ID::consonant, "CONSONANT", "A 'ya / wa' mouth opening plus a 't' click at the start of every played step");
    makeKnob (length, ID::length, "STEPS", "Pattern length, 1 to 16 steps");
    makeKnob (glide, ID::glide, "GLIDE", "How smoothly the mouth moves from vowel to vowel (talkbox slides at the top)");

    for (auto* b : { &prevBtn, &nextBtn, &presetBtn, &generateBtn, &rotL, &rotR }) addAndMakeVisible (*b);
    generateBtn.getProperties().set ("primary", true);
    generateBtn.setTooltip ("Roll a new random-but-musical setting and vowel pattern in the chosen style");
    prevBtn.onClick = [this] { proc.loadFactory ((proc.currentPreset + proc.getNumPrograms() - 1) % proc.getNumPrograms()); };
    nextBtn.onClick = [this] { proc.loadFactory ((proc.currentPreset + 1) % proc.getNumPrograms()); };
    presetBtn.onClick = [this] { showPresetMenu(); };
    generateBtn.onClick = [this] { proc.generate(); view.refresh(); grid.repaint(); };
    rotL.onClick = [this] { rotatePattern (-1); };
    rotR.onClick = [this] { rotatePattern (1); };
    rotL.setTooltip ("Shift the pattern one step left"); rotR.setTooltip ("Shift the pattern one step right");

    styleBox.addItemList (gen::styleNames(), 1);
    styleBox.setSelectedId (proc.genStyle + 1, juce::dontSendNotification);
    styleBox.onChange = [this] { proc.genStyle = styleBox.getSelectedId() - 1; };
    styleBox.setTooltip ("GENERATE style");
    addAndMakeVisible (styleBox);
    wildSlider.setRange (0.0, 1.0);
    wildSlider.setValue (proc.wild, juce::dontSendNotification);
    wildSlider.onValueChange = [this] { proc.wild = (float) wildSlider.getValue(); };
    wildSlider.setTooltip ("WILD: how far GENERATE strays (odd lengths, more rests, random vowels, extreme sizes)");
    addAndMakeVisible (wildSlider);

    seqBtn.setTooltip ("Turn the vowel sequencer on: the mouth follows the pattern below in time with FL");
    addAndMakeVisible (seqBtn);
    seqA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ID::seqOn, seqBtn);
    rateBox.addItemList (rateNames(), 1);
    rateBox.setTooltip ("Step length (for the vowel pattern, chops and consonants)");
    addAndMakeVisible (rateBox);
    rateA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, ID::rate, rateBox);

    setSize (kW, kH);
    startTimerHz (30);
}

XoxicoaVoxEditor::~XoxicoaVoxEditor() { stopTimer(); setLookAndFeel (nullptr); }

void XoxicoaVoxEditor::makeKnob (Knob& k, const char* id, const juce::String& label, const juce::String& tip)
{
    k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 92, 15);
    k.s.setTooltip (tip);
    k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.s);
    if (auto* prm = proc.apvts.getParameter (id)) k.s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    k.l.setText (label, juce::dontSendNotification);
    k.l.setJustificationType (juce::Justification::centred);
    k.l.setFont (uiFont (11.0f, true));
    k.l.setColour (juce::Label::textColourId, Colours::mid);
    addAndMakeVisible (k.s); addAndMakeVisible (k.l);
}

void XoxicoaVoxEditor::placeKnob (Knob& k, juce::Rectangle<int> r)
{
    k.l.setBounds (r.removeFromTop (14));
    k.s.setBounds (r);
}

void XoxicoaVoxEditor::showPresetMenu()
{
    juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); ++i) m.addItem (i + 1, proc.getProgramName (i), true, i == proc.currentPreset && ! proc.presetName.startsWith ("Gen:"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetBtn), [this] (int r) { if (r > 0) proc.loadFactory (r - 1); });
}

void XoxicoaVoxEditor::rotatePattern (int dir)
{
    const int len = (int) std::lround (proc.getParam (ID::length));
    std::array<int, kMaxSteps> v {}; std::array<bool, kMaxSteps> g {};
    for (int i = 0; i < len; ++i) { v[(size_t) i] = proc.stepVowel (i); g[(size_t) i] = proc.stepGate (i); }
    for (int i = 0; i < len; ++i)
    {
        const int src = ((i - dir) % len + len) % len;
        proc.setStep (i, v[(size_t) src], g[(size_t) src]);
    }
    grid.repaint();
}

void XoxicoaVoxEditor::resized()
{
    // top bar
    prevBtn.setBounds (214, 10, 26, 26);
    presetBtn.setBounds (244, 10, 226, 26);
    nextBtn.setBounds (474, 10, 26, 26);
    styleBox.setBounds (556, 10, 118, 26);
    wildSlider.setBounds (712, 12, 50, 22);
    generateBtn.setBounds (768, 8, 120, 30);

    // row A: display + voice knobs
    view.setBounds (12, 48, 548, 254);
    const int rx = 572, cw = 104, kh = 100;
    placeKnob (vowel,  { rx,          66, cw, kh });
    placeKnob (size,   { rx + cw,     66, cw, kh });
    placeKnob (reso,   { rx + 2 * cw, 66, cw, kh });
    placeKnob (buzz,   { rx,          194, cw, kh });
    placeKnob (breath, { rx + cw,     194, cw, kh });
    placeKnob (mix,    { rx + 2 * cw, 194, cw, kh });

    // row B: choir + syllables
    const int by = 330, bw = 104, bh = 92;
    placeKnob (voices,  { 22,           by, bw, bh });
    placeKnob (drift,   { 22 + bw,      by, bw, bh });
    placeKnob (vibrato, { 22 + 2 * bw,  by, bw, bh });
    placeKnob (width,   { 22 + 3 * bw,  by, bw, bh });
    placeKnob (out,     { 22 + 4 * bw + 8, by, 100, bh });
    placeKnob (chop,      { rx,          by, cw, bh });
    placeKnob (syllable,  { rx + cw,     by, cw, bh });
    placeKnob (consonant, { rx + 2 * cw, by, cw, bh });

    // row C: sequencer
    seqBtn.setBounds (22, 452, 112, 24);
    rateBox.setBounds (22, 482, 112, 24);
    rotL.setBounds (22, 514, 54, 24);
    rotR.setBounds (80, 514, 54, 24);
    grid.setBounds (146, 446, 540, 88);
    placeKnob (length, { 698, 452, 94, 94 });
    placeKnob (glide,  { 792, 452, 94, 94 });
}

static void sectionTitle (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t)
{
    g.setFont (uiFont (11.0f, true)); g.setColour (Colours::accent);
    g.drawText (t, r, juce::Justification::centredLeft);
}

void XoxicoaVoxEditor::paint (juce::Graphics& g)
{
    g.fillAll (Colours::bg);
    // logo
    g.setFont (uiFont (21.0f, true)); g.setColour (Colours::text);
    g.drawText ("XOXICOA", 14, 8, 100, 30, juce::Justification::centredLeft);
    g.setColour (Colours::accent);
    g.drawText ("VOX", 124, 8, 60, 30, juce::Justification::centredLeft);
    g.setFont (uiFont (10.5f, true)); g.setColour (Colours::dim);
    g.drawText ("STYLE", 506, 10, 46, 26, juce::Justification::centredRight);
    g.drawText ("WILD", 676, 10, 34, 26, juce::Justification::centredRight);

    auto panel = [&] (juce::Rectangle<int> a)
    {
        g.setColour (Colours::panel); g.fillRoundedRectangle (a.toFloat(), 5.0f);
        g.setColour (Colours::edge); g.drawRoundedRectangle (a.toFloat().reduced (0.5f), 5.0f, 1.0f);
    };
    panel ({ 566, 48, 322, 254 });
    panel ({ 12, 308, 548, 126 });
    panel ({ 566, 308, 322, 126 });
    panel ({ 12, 440, 876, 112 });
    sectionTitle (g, { 578, 50, 200, 16 }, "VOWEL");
    sectionTitle (g, { 578, 176, 200, 16 }, "THROAT + MIX");
    sectionTitle (g, { 24, 312, 300, 16 }, "CHOIR");
    sectionTitle (g, { 578, 312, 300, 16 }, "SYLLABLES (on the step grid)");
    g.setColour (Colours::edge); g.drawVerticalLine (22 + 4 * 104 + 3, 330.0f, 420.0f);

    // sequencer status
    g.setFont (uiFont (9.5f)); g.setColour (Colours::dim);
    g.drawText (proc.hostPlaying.load() ? "synced to FL" : "free clock (150 BPM until FL plays)", 164, 537, 300, 12, juce::Justification::left);
}

void XoxicoaVoxEditor::timerCallback()
{
    const juce::String vl = proc.getParam (ID::seqOn) > 0.5f ? "VOWEL SHIFT" : "VOWEL";
    if (vowel.l.getText() != vl) vowel.l.setText (vl, juce::dontSendNotification);
    view.refresh();
    if (grid.refresh()) repaint (146, 535, 340, 16);
    if (proc.presetName != shownName) { shownName = proc.presetName; presetBtn.setButtonText (shownName); }
    if (styleBox.getSelectedId() != proc.genStyle + 1) styleBox.setSelectedId (proc.genStyle + 1, juce::dontSendNotification);
    if (std::abs (wildSlider.getValue() - proc.wild) > 1.0e-4) wildSlider.setValue (proc.wild, juce::dontSendNotification);
}
