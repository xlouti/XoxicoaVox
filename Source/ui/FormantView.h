#pragma once
// The live vowel display: the formant response of the lead singer (filled), ghost curves for the other choir
// singers, the formant peaks, a big vowel letter that pulses with the chop, and an A-E-I-O-U ribbon.
// Drag on it: left / right = Vowel, up / down = Size.
#include "LookAndFeel.h"
#include "../PluginProcessor.h"

namespace xvx::ui
{
class FormantView : public juce::Component
{
public:
    explicit FormantView (XoxicoaVoxProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::CrosshairCursor); setOpaque (true); }

    struct State
    {
        float vowel = -1, env = -1, tract = -1, closure = -1, level = -1, f1 = -1, q1 = -1, voices = -1, size = -9;
        bool operator!= (const State& o) const
        {
            auto d = [] (float a, float b) { return std::abs (a - b) > 0.002f; };
            return d (vowel, o.vowel) || d (env, o.env) || d (tract, o.tract) || d (closure, o.closure) || d (level, o.level)
                || d (f1, o.f1) || d (q1, o.q1) || d (voices, o.voices) || d (size, o.size);
        }
    };
    State read() const
    {
        State s;
        s.vowel = proc.dispVowel.load(); s.env = proc.dispEnv.load(); s.tract = proc.dispTract.load(); s.closure = proc.dispClosure.load();
        s.level = std::round (proc.dispLevel.load() * 50.0f) / 50.0f; s.f1 = proc.dispF[1].load(); s.q1 = proc.dispQ[0].load();
        float vs = 0; for (auto& v : proc.dispVoice) vs += v.load(); s.voices = vs; s.size = proc.getParam (ID::size);
        return s;
    }
    /** returns true when something changed (and repaints) */
    bool refresh() { const auto s = read(); if (s != shown) { shown = s; repaint(); return true; } return false; }

    static float xToF (float x, float w) { return 70.0f * std::pow (9000.0f / 70.0f, x / w); }
    static float fToX (float f, float w) { return w * std::log (f / 70.0f) / std::log (9000.0f / 70.0f); }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.fillAll (Colours::bg);
        juce::ColourGradient bgG (Colours::panelOn, b.getCentreX(), b.getBottom(), Colours::bg, b.getCentreX(), b.getY(), false);
        g.setGradientFill (bgG); g.fillRoundedRectangle (b, 6.0f);
        auto plot = b.reduced (12.0f, 10.0f).withTrimmedBottom (40.0f).withTrimmedTop (4.0f);
        const float W = plot.getWidth(), H = plot.getHeight();

        // grid
        g.setFont (uiFont (9.5f));
        for (float f : { 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f })
        {
            const float x = plot.getX() + fToX (f, W);
            g.setColour (Colours::edge.withAlpha (0.7f)); g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
            g.setColour (Colours::dim.withAlpha (0.7f));
            g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) x + 3, (int) plot.getBottom() - 13, 30, 12, juce::Justification::left);
        }
        for (int i = 1; i < 4; ++i) { g.setColour (Colours::edge.withAlpha (0.4f)); g.drawHorizontalLine ((int) (plot.getY() + H * (float) i / 4.0f), plot.getX(), plot.getRight()); }

        // current formant set of the lead singer
        std::array<float, 5> F, G, Q;
        for (int k = 0; k < 5; ++k) { F[(size_t) k] = proc.dispF[(size_t) k].load(); G[(size_t) k] = proc.dispG[(size_t) k].load(); Q[(size_t) k] = proc.dispQ[(size_t) k].load(); }
        auto mag = [&] (float f, float scale)
        {
            float m = 0;
            for (int k = 0; k < 5; ++k)
            {
                const float fk = F[(size_t) k] * scale, q = Q[(size_t) k];
                const float r = f / fk - fk / f;
                m += G[(size_t) k] / std::sqrt (1.0f + q * q * r * r);
            }
            return m;
        };
        auto yFor = [&] (float m) { const float db = juce::Decibels::gainToDecibels (m, -48.0f); return plot.getY() + H * juce::jlimit (0.0f, 1.0f, (6.0f - db) / 48.0f); };

        // ghost singers
        static const float tractBase[kMaxVoices] = { 1.0f, 0.9f, 1.1f, 0.84f, 1.17f, 0.95f };
        for (int v = kMaxVoices - 1; v >= 1; --v)
        {
            const float gv = proc.dispVoice[(size_t) v].load();
            if (gv < 0.02f) continue;
            juce::Path ghost;
            for (int i = 0; i <= 120; ++i)
            {
                const float x = W * (float) i / 120.0f;
                const float y = yFor (mag (xToF (x, W), tractBase[v]));
                if (i == 0) ghost.startNewSubPath (plot.getX() + x, y); else ghost.lineTo (plot.getX() + x, y);
            }
            g.setColour ((v % 2 ? Colours::pink : Colours::peach).withAlpha (0.35f * gv));
            g.strokePath (ghost, juce::PathStrokeType (1.2f));
        }

        // lead curve, filled
        const float env = shown.env < 0 ? 1.0f : shown.env;
        juce::Path curve, fill;
        for (int i = 0; i <= 200; ++i)
        {
            const float x = W * (float) i / 200.0f;
            const float y = yFor (mag (xToF (x, W), 1.0f));
            if (i == 0) { curve.startNewSubPath (plot.getX() + x, y); fill.startNewSubPath (plot.getX(), plot.getBottom()); fill.lineTo (plot.getX(), y); }
            else curve.lineTo (plot.getX() + x, y);
            fill.lineTo (plot.getX() + x, y);
        }
        fill.lineTo (plot.getRight(), plot.getBottom()); fill.closeSubPath();
        juce::ColourGradient fg (Colours::accent.withAlpha (0.20f + 0.35f * env), plot.getX(), plot.getY(),
                                 Colours::pink.withAlpha (0.10f + 0.20f * env), plot.getRight(), plot.getBottom(), false);
        g.setGradientFill (fg); g.fillPath (fill);
        g.setColour (Colours::accent.withAlpha (0.25f)); g.strokePath (curve, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved));
        g.setColour (Colours::peach); g.strokePath (curve, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));

        // formant peaks
        for (int k = 0; k < 3; ++k)
        {
            const float x = plot.getX() + fToX (F[(size_t) k], W);
            if (x < plot.getX() || x > plot.getRight()) continue;
            const float y = yFor (mag (F[(size_t) k], 1.0f));
            g.setColour (Colours::white); g.fillEllipse (x - 3.5f, y - 3.5f, 7.0f, 7.0f);
            g.setColour (Colours::mid); g.setFont (uiFont (10.0f, true));
            g.drawText ("F" + juce::String (k + 1) + " " + juce::String (juce::roundToInt (F[(size_t) k])), (int) x - 30, (int) y - 18, 60, 12, juce::Justification::centred);
        }

        // big vowel letter
        const float vw = shown.vowel < 0 ? 0.0f : shown.vowel;
        const int vi = (int) std::round (vw) % 5;
        const float pulse = 0.55f + 0.45f * env;
        g.setColour (Colours::accent.withAlpha (pulse));
        g.setFont (uiFont (64.0f + 10.0f * env, true));
        g.drawText (vowelLetters()[vi], (int) plot.getRight() - 120, (int) plot.getY() - 2, 110, 76, juce::Justification::centredRight);
        g.setFont (uiFont (11.0f, true)); g.setColour (Colours::mid);
        juce::String sub = vowelText (std::fmod (vw, 5.0f) > 4.0f ? 4.0f : vw);
        if (std::fmod (vw, 5.0f) > 4.0f) sub = "U>A " + juce::String (juce::roundToInt ((vw - 4.0f) * 100.0f)) + "%";
        const float sz = proc.getParam (ID::size);
        const int nv = (int) std::lround (proc.getParam (ID::voices));
        g.drawText (sub + "   |   " + (std::abs (sz) < 0.03f ? juce::String ("normal size") : sz < 0 ? "giant " + juce::String (juce::roundToInt (-sz * 100)) + "%" : "small " + juce::String (juce::roundToInt (sz * 100)) + "%")
                    + "   |   " + (nv == 1 ? juce::String ("solo") : juce::String (nv) + " singers"),
                    (int) plot.getX(), (int) plot.getY() + 2, 360, 14, juce::Justification::left);
        g.setColour (Colours::dim); g.setFont (uiFont (9.5f));
        g.drawText ("drag here: left / right = vowel, up / down = size", (int) plot.getX(), (int) plot.getY() + 17, 360, 12, juce::Justification::left);

        // vowel ribbon
        auto rib = b.reduced (12.0f, 0).removeFromBottom (36.0f).reduced (0, 6.0f);
        g.setColour (Colours::well); g.fillRoundedRectangle (rib, rib.getHeight() * 0.5f);
        const float step = rib.getWidth() / 5.0f;
        const float mx = rib.getX() + step * 0.5f + step * std::fmod (vw, 5.0f);
        auto drawMarker = [&] (float x)
        {
            juce::ColourGradient mg (Colours::accent.withAlpha (0.9f), x, rib.getCentreY(), Colours::accent.withAlpha (0.0f), x + step * 0.6f, rib.getCentreY(), true);
            g.setGradientFill (mg); g.fillRoundedRectangle (rib.withX (x - step * 0.6f).withWidth (step * 1.2f).getIntersection (rib), rib.getHeight() * 0.5f);
        };
        drawMarker (mx);
        if (mx > rib.getRight() - step * 0.5f) drawMarker (mx - rib.getWidth());   // U>A wrap
        for (int i = 0; i < 5; ++i)
        {
            float d = std::abs (std::fmod (vw, 5.0f) - (float) i); d = juce::jmin (d, 5.0f - d);
            const float near = juce::jlimit (0.0f, 1.0f, 1.0f - d);
            g.setColour (Colours::dim.interpolatedWith (Colours::white, near));
            g.setFont (uiFont (15.0f + 5.0f * near, true));
            g.drawText (vowelLetters()[i], (int) (rib.getX() + step * (float) i), (int) rib.getY(), (int) step, (int) rib.getHeight(), juce::Justification::centred);
        }
        // level / chop light
        const float lv = juce::jlimit (0.0f, 1.0f, shown.level);
        g.setColour (Colours::pink.withAlpha (0.25f + 0.75f * lv * env));
        g.fillEllipse (b.getRight() - 22.0f, b.getY() + 10.0f, 8.0f, 8.0f);
        g.setColour (Colours::edge); g.drawRoundedRectangle (b.reduced (0.5f), 6.0f, 1.0f);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        for (auto* id : { ID::vowel, ID::size }) if (auto* p = proc.apvts.getParameter (id)) p->beginChangeGesture();
        dragging = true; mouseDrag (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const float w = (float) getWidth() - 24.0f, h = (float) getHeight() - 60.0f;
        const float v = juce::jlimit (0.0f, 4.0f, ((float) e.x - 12.0f) / w * 5.0f - 0.5f);
        const float s = juce::jlimit (-1.0f, 1.0f, 1.0f - 2.0f * ((float) e.y - 14.0f) / h);
        if (auto* p = proc.apvts.getParameter (ID::vowel)) p->setValueNotifyingHost (p->convertTo0to1 (v));
        if (auto* p = proc.apvts.getParameter (ID::size)) p->setValueNotifyingHost (p->convertTo0to1 (s));
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (! dragging) return;
        dragging = false;
        for (auto* id : { ID::vowel, ID::size }) if (auto* p = proc.apvts.getParameter (id)) p->endChangeGesture();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        proc.setParam (ID::vowel, 0.0f); proc.setParam (ID::size, 0.0f);
    }

private:
    XoxicoaVoxProcessor& proc;
    State shown;
    bool dragging = false;
};
} // namespace xvx::ui
