#pragma once
// Melody material for the Vox tests and demos (synthesised, no samples).
#include "Signals.h"

namespace mat
{
using namespace sig;

// Rage lead: detuned saw lead, B minor, quarter / eighth notes, 160 BPM.
inline juce::AudioBuffer<float> rageLead (double fs, double bpm = 160.0, int bars = 4)
{
    const double beat = 60.0 / bpm;
    juce::AudioBuffer<float> b (2, (int) (bars * 4 * beat * fs) + 1); b.clear();
    struct N { double at, len; int note; };
    const N a[] = { { 0, 0.95, 71 }, { 1, 0.45, 74 }, { 1.5, 0.45, 78 }, { 2, 0.95, 76 }, { 3, 0.45, 74 }, { 3.5, 0.45, 73 } };
    const N c[] = { { 0, 0.95, 71 }, { 1, 0.45, 74 }, { 1.5, 0.45, 78 }, { 2, 1.45, 81 }, { 3.5, 0.45, 78 } };
    for (int bar = 0; bar < bars; ++bar)
    {
        const double t0 = bar * 4 * beat;
        if (bar % 2 == 0) for (auto& n : a) addSawLead (b, fs, t0 + n.at * beat, n.len * beat, n.note, 1.0f);
        else              for (auto& n : c) addSawLead (b, fs, t0 + n.at * beat, n.len * beat, n.note, 1.0f);
    }
    normalise (b, 0.5f);
    return b;
}

// Rage drums (stay dry in the demos): 808 + hats.
inline juce::AudioBuffer<float> rageDrums (double fs, double bpm = 160.0, int bars = 4)
{
    const double beat = 60.0 / bpm;
    juce::AudioBuffer<float> b (2, (int) (bars * 4 * beat * fs) + 1); b.clear();
    std::mt19937 rng (7);
    struct H { double at, len; int note; float vel; };
    const H pat[] = { { 0.0, 0.75, 35, 1.0f }, { 1.5, 0.5, 35, 0.9f }, { 2.0, 0.75, 38, 1.0f }, { 3.0, 0.5, 42, 0.85f }, { 3.5, 0.5, 45, 0.8f } };
    for (int bar = 0; bar < bars; ++bar)
    {
        const double t0 = bar * 4 * beat;
        for (auto& h : pat) add808 (b, fs, t0 + h.at * beat, h.len * beat, h.note, h.vel);
        for (int i = 0; i < 8; ++i) addHat (b, fs, t0 + i * 0.5 * beat, i % 2 ? 0.6f : 1.0f, rng);
        if (bar % 2 == 1) for (int i = 0; i < 6; ++i) addHat (b, fs, t0 + (3.0 + i / 6.0) * beat, 0.5f, rng, 0.015);
    }
    normalise (b, 0.45f);
    return b;
}

// Pluggnb keys: soft bell chords + bell melody, 150 BPM, E major-ish.
inline juce::AudioBuffer<float> pluggnbKeys (double fs, double bpm = 150.0, int bars = 4)
{
    const double beat = 60.0 / bpm;
    juce::AudioBuffer<float> b (2, (int) (bars * 4 * beat * fs) + 1); b.clear();
    const int chords[4][4] = { { 64, 68, 71, 75 }, { 61, 64, 68, 71 }, { 57, 61, 64, 68 }, { 59, 63, 66, 68 } };
    const int mel[8] = { 83, 80, 78, 80, 76, 78, 75, 71 };
    for (int bar = 0; bar < bars; ++bar)
    {
        const double t0 = bar * 4 * beat;
        for (int k = 0; k < 2; ++k)
            for (int v = 0; v < 4; ++v)
                addBell (b, fs, t0 + k * 2 * beat + v * 0.012, 1.9 * beat, chords[bar % 4][v], 0.55f, -0.6f + 0.4f * (float) v);
        for (int i = 0; i < 8; ++i)
            if (i != 3 && i != 7) addBell (b, fs, t0 + i * 0.5 * beat, 0.45 * beat, mel[i] + (bar % 2 ? -2 : 0), 0.7f, i % 2 ? 0.5f : -0.3f);
    }
    normalise (b, 0.5f);
    return b;
}

inline juce::AudioBuffer<float> pluggnbDrums (double fs, double bpm = 150.0, int bars = 4)
{
    const double beat = 60.0 / bpm;
    juce::AudioBuffer<float> b (2, (int) (bars * 4 * beat * fs) + 1); b.clear();
    std::mt19937 rng (3);
    const int bass[4] = { 40, 37, 33, 35 };
    for (int bar = 0; bar < bars; ++bar)
    {
        const double t0 = bar * 4 * beat;
        add808 (b, fs, t0, 1.4 * beat, bass[bar % 4], 0.7f, 1.2f);
        add808 (b, fs, t0 + 2.5 * beat, 1.0 * beat, bass[bar % 4], 0.6f, 1.2f);
        for (int i = 0; i < 8; ++i) addHat (b, fs, t0 + i * 0.5 * beat, 0.45f, rng);
    }
    normalise (b, 0.4f);
    return b;
}

// Sustained saw chord pad (for choir demos): one chord per bar, B minor.
inline juce::AudioBuffer<float> sawPad (double fs, double bpm = 150.0, int bars = 4)
{
    const double beat = 60.0 / bpm;
    juce::AudioBuffer<float> b (2, (int) (bars * 4 * beat * fs) + 1); b.clear();
    const int chords[4][3] = { { 59, 62, 66 }, { 55, 59, 62 }, { 62, 66, 69 }, { 57, 61, 64 } };
    for (int bar = 0; bar < bars; ++bar)
        for (int v = 0; v < 3; ++v)
        {
            // three short overlapping notes per bar so the saw lead's decay does not die out
            for (int k = 0; k < 2; ++k) addSawLead (b, fs, (bar * 4 + k * 2) * beat, 2.0 * beat, chords[bar % 4][v], 0.8f);
        }
    normalise (b, 0.5f);
    return b;
}
} // namespace mat
