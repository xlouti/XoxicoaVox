#pragma once
// The vowel sequencer: 16 steps x 5 vowels. Click a cell to set that step's vowel; click the lit cell again
// (or right-click) to make the step a rest. Drag to paint. Steps past Length are dimmed. The playhead follows FL.
#include "LookAndFeel.h"
#include "../PluginProcessor.h"

namespace xvx::ui
{
class StepGrid : public juce::Component
{
public:
    explicit StepGrid (XoxicoaVoxProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

    juce::Rectangle<float> cell (int step, int vowel) const
    {
        const float cw = (float) (getWidth() - kLabelW) / (float) kMaxSteps, ch = (float) (getHeight() - kHeadH) / 5.0f;
        return { (float) kLabelW + cw * (float) step, (float) kHeadH + ch * (float) vowel, cw, ch };
    }
    juce::Point<int> cellAt (juce::Point<int> pt) const
    {
        const float cw = (float) (getWidth() - kLabelW) / (float) kMaxSteps, ch = (float) (getHeight() - kHeadH) / 5.0f;
        return { juce::jlimit (0, kMaxSteps - 1, (int) ((float) (pt.x - kLabelW) / cw)), juce::jlimit (0, 4, (int) ((float) (pt.y - kHeadH) / ch)) };
    }

    bool refresh()
    {
        const int st = proc.dispStep.load(), ver = proc.patternVersion.load();
        const int len = (int) std::lround (proc.getParam (ID::length));
        const bool on = proc.getParam (ID::seqOn) > 0.5f;
        if (st != shownStep || ver != shownVer || len != shownLen || on != shownOn) { shownStep = st; shownVer = ver; shownLen = len; shownOn = on; repaint(); return true; }
        return false;
    }

    void paint (juce::Graphics& g) override
    {
        const int len = (int) std::lround (proc.getParam (ID::length));
        const bool on = proc.getParam (ID::seqOn) > 0.5f;
        const int play = proc.dispStep.load();
        g.setFont (uiFont (11.0f, true));
        for (int v = 0; v < 5; ++v)
        {
            g.setColour (Colours::dim);
            g.drawText (vowelLetters()[v], 0, (int) cell (0, v).getY(), kLabelW - 4, (int) cell (0, v).getHeight(), juce::Justification::centred);
        }
        for (int s = 0; s < kMaxSteps; ++s)
        {
            const bool inLen = s < len;
            auto head = cell (s, 0).withY (0).withHeight ((float) kHeadH - 3).reduced (2.0f, 1.0f);
            g.setColour (s == play && inLen ? Colours::accent : (s % 4 == 0 ? Colours::edgeHi : Colours::edge));
            g.fillRoundedRectangle (head, 2.0f);
            for (int v = 0; v < 5; ++v)
            {
                auto c = cell (s, v).reduced (1.5f);
                g.setColour ((s / 4) % 2 ? Colours::well : Colours::panelOn);
                g.fillRoundedRectangle (c, 2.5f);
            }
            const int sv = proc.stepVowel (s);
            const bool gate = proc.stepGate (s);
            auto c = cell (s, sv).reduced (2.0f);
            auto col = (on ? Colours::accent : Colours::peach.withAlpha (0.65f));
            if (! inLen) col = col.withAlpha (0.25f);
            if (gate) { g.setColour (col); g.fillRoundedRectangle (c, 3.0f); }
            else { g.setColour (col.withMultipliedAlpha (0.8f)); g.drawRoundedRectangle (c.reduced (1.0f), 3.0f, 1.3f); }
            if (s == play && inLen)
            {
                g.setColour (Colours::white.withAlpha (0.10f));
                g.fillRect (cell (s, 0).withHeight (cell (0, 0).getHeight() * 5.0f));
            }
            if (! inLen) { g.setColour (Colours::bg.withAlpha (0.55f)); g.fillRect (cell (s, 0).withHeight (cell (0, 0).getHeight() * 5.0f)); }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto c = cellAt (e.getPosition());
        lastPainted = c.x;
        if (e.mods.isPopupMenu()) { proc.setStep (c.x, proc.stepVowel (c.x), ! proc.stepGate (c.x)); mode = 0; }
        else if (proc.stepVowel (c.x) == c.y) { const bool g = ! proc.stepGate (c.x); proc.setStep (c.x, c.y, g); mode = g ? 1 : 2; }
        else { proc.setStep (c.x, c.y, true); mode = 1; }
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (mode == 0) return;
        const auto c = cellAt (e.getPosition());
        if (c.x == lastPainted && proc.stepVowel (c.x) == c.y) return;
        lastPainted = c.x;
        proc.setStep (c.x, c.y, mode == 1);
        repaint();
    }

    static constexpr int kLabelW = 18, kHeadH = 8;

private:
    XoxicoaVoxProcessor& proc;
    int shownStep = -1, shownVer = -1, shownLen = -1; bool shownOn = false;
    int mode = 0, lastPainted = -1;
};
} // namespace xvx::ui
