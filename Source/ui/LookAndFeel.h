#pragma once
// Xoxicoa Vox look: warm ember black with orange (FF8A3D), peach (FFC2A1) and hot pink (FF5C8A),
// cream text. Flat panels, thin strokes.
// Also home of XfxKnob, the responsive rotary used everywhere.
#include <juce_gui_basics/juce_gui_basics.h>

namespace xvx::ui
{
namespace Colours
{
    const juce::Colour bg      { 0xff120a08 };   // warm black (ember)
    const juce::Colour panel   { 0xff1a100d };
    const juce::Colour panelOn { 0xff231612 };
    const juce::Colour well    { 0xff241814 };   // knob body, combo body
    const juce::Colour edge    { 0xff3a2820 };   // hairlines
    const juce::Colour edgeHi  { 0xff6a4636 };
    const juce::Colour track   { 0xff3a2a22 };   // knob track
    const juce::Colour dim     { 0xffa08a80 };   // secondary text
    const juce::Colour mid     { 0xffd9c2b6 };
    const juce::Colour text    { 0xfffff1e8 };   // cream
    const juce::Colour white   { 0xffffffff };
    const juce::Colour accent  { 0xffff8a3d };   // warm orange
    const juce::Colour accentDim { 0xff9c4a1c };
    const juce::Colour peach   { 0xffffc2a1 };   // peach highlight
    const juce::Colour pink    { 0xffff5c8a };   // hot pink second voice colour
    const juce::Colour onAccent { 0xff1a0d08 };  // text drawn on orange
}

inline juce::Font uiFont (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}

/** Rotary knob: velocity-sensitive vertical/horizontal drag, Shift = fine, Alt/Cmd-click or
    double-click = default, mouse wheel (Shift = fine), value bubble on hover and drag. */
class XfxKnob : public juce::Slider
{
public:
    XfxKnob() : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow)
    {
        setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        setScrollWheelEnabled (true);
        setMouseCursor (juce::MouseCursor::UpDownLeftRightResizeCursor);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { juce::Slider::mouseDown (e); return; }
        if ((e.mods.isAltDown() || e.mods.isCommandDown()) && isDoubleClickReturnEnabled())
        {
            setValue (getDoubleClickReturnValue(), juce::sendNotificationSync);
            return;
        }
        juce::Slider::mouseDown (e);   // starts the host gesture + popup bubble
        lastPos = e.position;
        lastTime = e.eventTime;
        dragProp = valueToProportionOfLength (getValue());
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return;
        const auto d = e.position - lastPos;
        const float px = d.x - d.y;                                    // up / right = increase
        const double dt = juce::jmax (1.0, (double) (e.eventTime - lastTime).inMilliseconds());
        const double speed = std::abs (px) / dt;                      // pixels per ms
        double perPixel = 1.0 / 220.0;                                 // 220 px = full sweep at slow speed
        perPixel *= juce::jlimit (1.0, 3.0, 0.75 + speed * 0.9);       // fast flicks cover more ground
        if (e.mods.isShiftDown()) perPixel = 1.0 / 1600.0;             // fine
        dragProp = juce::jlimit (0.0, 1.0, dragProp + px * perPixel);
        setValue (proportionOfLengthToValue (dragProp), juce::sendNotificationSync);
        lastPos = e.position;
        lastTime = e.eventTime;
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const float delta = (std::abs (w.deltaX) > std::abs (w.deltaY) ? -w.deltaX : w.deltaY) * (w.isReversed ? -1.0f : 1.0f);
        if (delta == 0.0f) return;
        const double step = e.mods.isShiftDown() ? 0.004 : 0.03;
        auto p = valueToProportionOfLength (getValue()) + (delta > 0 ? step : -step) * juce::jmin (3.0f, std::abs (delta) * 4.0f + 0.5f);
        setValue (proportionOfLengthToValue (juce::jlimit (0.0, 1.0, p)), juce::sendNotificationSync);
    }

    void mouseEnter (const juce::MouseEvent& e) override { juce::Slider::mouseEnter (e); repaint(); }
    void mouseExit (const juce::MouseEvent& e) override  { juce::Slider::mouseExit (e); repaint(); }

private:
    juce::Point<float> lastPos;
    juce::Time lastTime;
    double dragProp = 0.0;
};

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, Colours::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, Colours::edgeHi);
        setColour (juce::Label::textColourId, Colours::dim);
        setColour (juce::Label::textWhenEditingColourId, Colours::text);
        setColour (juce::Label::backgroundWhenEditingColourId, Colours::well);
        setColour (juce::Label::outlineWhenEditingColourId, Colours::edgeHi);
        setColour (juce::TextEditor::highlightColourId, Colours::edgeHi);
        setColour (juce::TextEditor::highlightedTextColourId, Colours::white);
        setColour (juce::CaretComponent::caretColourId, Colours::white);
        setColour (juce::ComboBox::backgroundColourId, Colours::well);
        setColour (juce::ComboBox::outlineColourId, Colours::edge);
        setColour (juce::ComboBox::textColourId, Colours::text);
        setColour (juce::ComboBox::arrowColourId, Colours::dim);
        setColour (juce::ComboBox::focusedOutlineColourId, Colours::edgeHi);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0e0e0e));
        setColour (juce::PopupMenu::textColourId, Colours::mid);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Colours::accent);
        setColour (juce::PopupMenu::highlightedTextColourId, Colours::white);
        setColour (juce::BubbleComponent::backgroundColourId, Colours::accent);
        setColour (juce::BubbleComponent::outlineColourId, Colours::accent);
        setColour (juce::TooltipWindow::backgroundColourId, Colours::text);
        setColour (juce::TooltipWindow::textColourId, Colours::bg);
        setColour (juce::TextButton::buttonColourId, Colours::well);
        setColour (juce::TextButton::buttonOnColourId, Colours::accent);
        setColour (juce::TextButton::textColourOffId, Colours::text);
        setColour (juce::TextButton::textColourOnId, Colours::white);
        setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff0e0e0e));
        setColour (juce::AlertWindow::textColourId, Colours::text);
        setColour (juce::AlertWindow::outlineColourId, Colours::edgeHi);
        setColour (juce::TextEditor::backgroundColourId, Colours::well);
        setColour (juce::TextEditor::textColourId, Colours::text);
        setColour (juce::TextEditor::outlineColourId, Colours::edgeHi);
        setColour (juce::TextEditor::focusedOutlineColourId, Colours::accent);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hover, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        if ((bool) b.getProperties()["primary"] || b.getToggleState())
        {
            g.setColour (down ? Colours::accentDim : (hover ? Colours::accent.brighter (0.25f) : Colours::accent));
            g.fillRoundedRectangle (r, 3.0f);
            return;
        }
        g.setColour (down ? Colours::edgeHi : Colours::well);
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (hover && b.isEnabled() ? Colours::edgeHi.brighter (0.4f) : Colours::edge);
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        const bool primary = (bool) b.getProperties()["primary"] || b.getToggleState();
        g.setColour (primary ? Colours::onAccent : Colours::text);
        g.setFont (getTextButtonFont (b, b.getHeight()));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, 1);
    }

    // horizontal bar slider (Wild): orange fill on a dark track
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                           juce::Slider::SliderStyle, juce::Slider& s) override
    {
        auto r = juce::Rectangle<float> ((float) x, (float) y + (float) h * 0.5f - 4.0f, (float) w, 8.0f);
        g.setColour (Colours::track);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (s.isEnabled() ? Colours::accent : Colours::dim);
        g.fillRoundedRectangle (r.withRight (juce::jmax (r.getX() + 8.0f, pos)), 4.0f);
        g.setColour (Colours::white);
        g.fillEllipse (pos - 6.0f, r.getCentreY() - 6.0f, 12.0f, 12.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return uiFont (juce::jmin (13.0f, (float) h * 0.5f), true); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
        const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto c = bounds.getCentre();
        const float thick = juce::jlimit (2.0f, 4.0f, r * 0.085f);
        const float arcR = r - thick * 0.5f;
        const float angle = startAngle + pos * (endAngle - startAngle);
        const bool on = s.isEnabled() && ! (bool) s.getProperties().getWithDefault ("moduleOff", false);
        const bool hot = s.isMouseOverOrDragging();

        // track + value arc (bipolar params fill from the centre)
        juce::Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0, startAngle, endAngle, true);
        g.setColour (Colours::track);
        g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

        const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
        const float from = bipolar ? startAngle + (float) s.valueToProportionOfLength (0.0) * (endAngle - startAngle) : startAngle;
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, arcR, arcR, 0, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (on ? Colours::accent : Colours::dim);
        g.strokePath (arc, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

        // body
        const float br = r - thick - juce::jmax (3.0f, r * 0.1f);
        g.setColour (Colours::well);
        g.fillEllipse (c.x - br, c.y - br, br * 2, br * 2);
        g.setColour (hot ? Colours::edgeHi : Colours::edge);
        g.drawEllipse (c.x - br, c.y - br, br * 2, br * 2, 1.0f);

        // pointer
        juce::Path ptr;
        const float pw = juce::jmax (1.6f, br * 0.09f);
        ptr.addRoundedRectangle (-pw * 0.5f, -br * 0.92f, pw, br * 0.5f, pw * 0.5f);
        g.setColour (on ? Colours::white : Colours::dim);
        g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = b.getToggleState();
        const float rad = r.getHeight() * 0.5f;
        g.setColour (on ? Colours::accent : Colours::bg);
        g.fillRoundedRectangle (r, rad);
        g.setColour (on ? Colours::accent : (hover ? Colours::edgeHi.brighter (0.3f) : Colours::edgeHi));
        g.drawRoundedRectangle (r, rad, 1.0f);
        g.setColour (on ? Colours::white : Colours::dim);
        g.setFont (uiFont (juce::jmin (11.5f, r.getHeight() * 0.5f), true));
        g.drawText (b.getButtonText().isNotEmpty() ? b.getButtonText() : juce::String (on ? "ON" : "OFF"),
                    r, juce::Justification::centred);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (Colours::well);
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (box.isMouseOver (true) || box.hasKeyboardFocus (true) ? Colours::edgeHi : Colours::edge);
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
        juce::Path arrow;
        const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
        arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour (Colours::dim);
        g.fillPath (arrow);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return uiFont (12.5f); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 1, box.getWidth() - 26, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    juce::Font getPopupMenuFont() override { return uiFont (13.0f); }

    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
        g.setColour (Colours::edgeHi);
        g.drawRect (0, 0, w, h, 1);
    }

    // Labels: text only, no boxes (an outline appears only while a value is being typed in)
    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        if (label.isBeingEdited()) { g.setColour (Colours::edgeHi); g.drawRect (label.getLocalBounds()); return; }
        g.setColour (label.findColour (juce::Label::textColourId).withMultipliedAlpha (label.isEnabled() ? 1.0f : 0.5f));
        g.setFont (getLabelFont (label));
        g.drawFittedText (label.getText(), getLabelBorderSize (label).subtractedFrom (label.getLocalBounds()),
                          label.getJustificationType(), 1, label.getMinimumHorizontalScale());
    }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (uiFont (12.0f));
        l->setColour (juce::Label::textColourId, Colours::text);
        l->setJustificationType (juce::Justification::centred);
        l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        return l;
    }

    // value bubble (hover + drag): orange chip, white text
    void drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& body) override
    {
        g.setColour (Colours::accent);
        g.fillRoundedRectangle (body, 3.0f);
    }
    juce::Font getSliderPopupFont (juce::Slider&) override { return uiFont (12.5f, true); }
    int getSliderPopupPlacement (juce::Slider&) override { return juce::BubbleComponent::above; }
    void setComponentEffectForBubbleComponent (juce::BubbleComponent& b) override { b.setComponentEffect (nullptr); }
};
} // namespace xvx::ui
