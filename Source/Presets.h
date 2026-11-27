#pragma once
// Factory presets + GENERATE. Names describe the job only (no '#', no artist names).
#include "Params.h"
#include <map>
#include <vector>

namespace xvx
{
struct PresetData
{
    juce::String name;
    std::map<juce::String, float> v;
    std::array<int, kMaxSteps> vow {};
    std::array<bool, kMaxSteps> gate {};
};

/** Step pattern text: one letter per step. Upper case = step plays, lower case = rest (holds that vowel).
    Shorter patterns repeat to fill 16 steps. */
inline void setPattern (PresetData& p, const juce::String& pat)
{
    const auto L = vowelLetters();
    for (int i = 0; i < kMaxSteps; ++i)
    {
        const juce::juce_wchar c = pat.isEmpty() ? 'A' : pat[i % pat.length()];
        const int vi = juce::jmax (0, L.indexOf (juce::String::charToString (juce::CharacterFunctions::toUpperCase (c))));
        p.vow[(size_t) i] = vi;
        p.gate[(size_t) i] = juce::CharacterFunctions::isUpperCase (c);
    }
}

inline juce::String patternText (const std::array<int, kMaxSteps>& vow, const std::array<bool, kMaxSteps>& gate)
{
    const auto L = vowelLetters();
    juce::String s;
    for (int i = 0; i < kMaxSteps; ++i)
    {
        auto c = L[juce::jlimit (0, 4, vow[(size_t) i])];
        s << (gate[(size_t) i] ? c : c.toLowerCase());
    }
    return s;
}

inline PresetData initPreset()
{
    PresetData p;
    p.name = "Init (Aah)";
    p.v = { { ID::vowel, 0.0f }, { ID::size, 0.0f }, { ID::reso, 0.55f }, { ID::buzz, 0.35f }, { ID::breath, 0.1f },
            { ID::voices, 1.0f }, { ID::drift, 0.3f }, { ID::vibrato, 0.15f }, { ID::width, 0.6f },
            { ID::seqOn, 0.0f }, { ID::rate, 2.0f }, { ID::length, 8.0f }, { ID::glide, 0.3f },
            { ID::chop, 0.0f }, { ID::syllable, 0.5f }, { ID::consonant, 0.0f }, { ID::mix, 1.0f }, { ID::out, 0.0f } };
    setPattern (p, "AEIOAEIO");
    return p;
}

inline std::vector<PresetData> makeFactoryPresets()
{
    std::vector<PresetData> list;
    auto add = [&] (const char* name, const char* pat, std::initializer_list<std::pair<const char*, float>> kv)
    {
        auto p = initPreset();
        p.name = name;
        for (auto& [k, v] : kv) p.v[k] = v;
        setPattern (p, pat);
        list.push_back (p);
    };
    using namespace ID;
    add ("Init (Aah)", "AEIOAEIO", {});
    add ("Rage Vox Chops 1/16", "AAeAOaAEIaAOUaAE", { { seqOn, 1 }, { rate, 4 }, { length, 16 }, { chop, 0.9f }, { syllable, 0.35f }, { consonant, 0.5f },
                                                      { buzz, 0.6f }, { reso, 0.7f }, { voices, 2 }, { width, 0.7f }, { glide, 0.1f } });
    add ("Rage Ya-Ya Lead", "AAOAAAOE", { { seqOn, 1 }, { rate, 2 }, { length, 8 }, { consonant, 0.8f }, { chop, 0.6f }, { syllable, 0.55f },
                                          { buzz, 0.7f }, { reso, 0.65f }, { glide, 0.2f } });
    add ("Pluggnb Choir Aah", "A", { { voices, 5 }, { drift, 0.55f }, { vibrato, 0.3f }, { width, 0.9f }, { reso, 0.6f }, { breath, 0.2f }, { buzz, 0.4f } });
    add ("Pluggnb Ooh Pad", "O", { { voices, 4 }, { vowel, 3.7f }, { reso, 0.5f }, { breath, 0.25f }, { drift, 0.5f }, { vibrato, 0.25f }, { width, 0.8f }, { mix, 0.85f } });
    add ("Angel Stack", "I", { { voices, 6 }, { size, 0.35f }, { vowel, 2.2f }, { breath, 0.3f }, { drift, 0.6f }, { vibrato, 0.35f }, { reso, 0.7f }, { width, 1.0f } });
    add ("Talk Lead A-E-I-O", "AEIO", { { seqOn, 1 }, { rate, 1 }, { length, 4 }, { glide, 0.5f }, { buzz, 0.55f }, { reso, 0.7f } });
    add ("Whisper Ghost", "O", { { breath, 0.9f }, { buzz, 0.1f }, { voices, 3 }, { vowel, 3.0f }, { reso, 0.45f }, { mix, 0.8f }, { width, 0.8f } });
    add ("Giant Monk Choir", "O", { { size, -0.85f }, { voices, 5 }, { vowel, 3.0f }, { reso, 0.6f }, { buzz, 0.5f }, { drift, 0.4f }, { vibrato, 0.1f } });
    add ("Chipmunk Chops", "IEIAiEIA", { { size, 0.85f }, { seqOn, 1 }, { rate, 4 }, { length, 8 }, { chop, 0.85f }, { syllable, 0.3f }, { consonant, 0.3f } });
    add ("Wah Wah 1/8", "UA", { { seqOn, 1 }, { rate, 2 }, { length, 2 }, { glide, 0.45f }, { consonant, 0.3f }, { reso, 0.8f } });
    add ("Triplet Vox 1/8T", "AOEaIO", { { seqOn, 1 }, { rate, 3 }, { length, 6 }, { chop, 0.7f }, { syllable, 0.5f }, { consonant, 0.45f }, { voices, 2 } });
    add ("Robot Vowels 1/32", "AEIOUOIEAEIOUOIE", { { seqOn, 1 }, { rate, 6 }, { length, 16 }, { glide, 0.0f }, { reso, 0.9f }, { buzz, 0.8f }, { chop, 0.3f }, { syllable, 0.8f } });
    add ("Breath Pad", "E", { { breath, 0.6f }, { voices, 4 }, { vowel, 1.0f }, { drift, 0.7f }, { vibrato, 0.2f }, { width, 1.0f }, { reso, 0.4f }, { mix, 0.7f } });
    add ("808 Sing", "O", { { vowel, 3.0f }, { size, -0.5f }, { buzz, 0.9f }, { reso, 0.5f }, { mix, 0.55f } });
    add ("Stutter Syllables", "AaAaOoOAaAEeUuUA", { { seqOn, 1 }, { rate, 4 }, { length, 16 }, { chop, 1.0f }, { syllable, 0.2f }, { consonant, 0.6f }, { buzz, 0.5f } });
    add ("Soft Hum (Mmm)", "U", { { vowel, 4.0f }, { reso, 0.45f }, { breath, 0.15f }, { voices, 2 }, { size, -0.2f }, { mix, 0.75f } });
    add ("Pluggnb Yeah Chops", "EAEaOAEa", { { seqOn, 1 }, { rate, 2 }, { length, 8 }, { glide, 0.25f }, { chop, 0.65f }, { syllable, 0.7f },
                                            { consonant, 0.7f }, { voices, 3 }, { drift, 0.45f }, { width, 0.8f } });
    return list;
}

namespace gen
{
enum Style { sRageChops, sPluggnbChoir, sAngelPad, sTalkbox, sWhisper, sGlitch, kNumStyles };
inline juce::StringArray styleNames() { return { "Rage Chops", "Pluggnb Choir", "Angel Pad", "Talkbox", "Whisper", "Glitch" }; }

/** Rolls a random but musical setting in a style. wild 0 = safe, 1 = far out (wider ranges, odd lengths,
    more rests, random vowels). */
inline PresetData generate (int style, float wild, juce::Random& r)
{
    using namespace ID;
    auto p = initPreset();
    style = juce::jlimit (0, kNumStyles - 1, style);
    wild = juce::jlimit (0.0f, 1.0f, wild);
    auto U = [&] (float a, float b) { return a + (b - a) * r.nextFloat(); };
    // a value inside the style range, pulled toward a fully random value by wild
    auto R = [&] (float a, float b, float lo = 0.0f, float hi = 1.0f) { const float s = U (a, b); return juce::jlimit (lo, hi, s + wild * 0.7f * (U (lo, hi) - s)); };
    auto I = [&] (int a, int b) { return a + r.nextInt (b - a + 1); };
    auto pick = [&] (std::initializer_list<int> c) { return *(c.begin() + r.nextInt ((int) c.size())); };

    // pattern: a short vowel motif repeated, varied by wild
    auto motif = [&] (int len, float restProb, std::initializer_list<int> favour)
    {
        juce::String s;
        const int core = juce::jmax (1, juce::jmin (len, pick ({ 2, 4, 4, 8 })));
        juce::String m;
        for (int i = 0; i < core; ++i)
        {
            int v = *(favour.begin() + r.nextInt ((int) favour.size()));
            if (r.nextFloat() < wild * 0.6f) v = r.nextInt (5);
            auto c = vowelLetters()[v];
            const bool rest = i > 0 && r.nextFloat() < restProb + wild * 0.2f;
            m << (rest ? c.toLowerCase() : c);
        }
        for (int i = 0; i < kMaxSteps; ++i)
        {
            auto c = m.substring (i % core, i % core + 1);
            if (r.nextFloat() < wild * 0.25f) c = r.nextBool() ? c.toLowerCase() : c.toUpperCase();
            s << c;
        }
        if (! juce::CharacterFunctions::isUpperCase (s[0])) s = s.substring (0, 1).toUpperCase() + s.substring (1);
        return s;
    };
    auto oddLen = [&] (int def) { return r.nextFloat() < wild * 0.5f ? pick ({ 3, 5, 6, 7, 12 }) : def; };

    juce::String pat = "A";
    switch (style)
    {
        case sRageChops:
            p.v[seqOn] = 1; p.v[rate] = (float) pick ({ 4, 4, 2, 5 }); p.v[length] = (float) oddLen (pick ({ 8, 16 }));
            p.v[chop] = R (0.6f, 1.0f); p.v[syllable] = R (0.2f, 0.55f); p.v[consonant] = R (0.3f, 0.8f);
            p.v[buzz] = R (0.45f, 0.85f); p.v[reso] = R (0.55f, 0.85f); p.v[voices] = (float) I (1, 2 + (int) (wild * 3));
            p.v[glide] = R (0.0f, 0.25f); p.v[size] = R (-0.2f, 0.3f, -1, 1); p.v[breath] = R (0.0f, 0.2f);
            p.v[vibrato] = R (0.0f, 0.15f); p.v[drift] = R (0.1f, 0.4f); p.v[width] = R (0.5f, 0.9f);
            pat = motif ((int) p.v[length], 0.25f, { 0, 0, 1, 3, 2 });
            break;
        case sPluggnbChoir:
            p.v[voices] = (float) I (3, 6); p.v[drift] = R (0.35f, 0.7f); p.v[vibrato] = R (0.15f, 0.4f); p.v[width] = R (0.7f, 1.0f);
            p.v[vowel] = (float) pick ({ 0, 3, 4, 0 }) + R (0.0f, 0.3f); p.v[reso] = R (0.45f, 0.7f); p.v[breath] = R (0.1f, 0.35f);
            p.v[buzz] = R (0.2f, 0.5f); p.v[size] = R (-0.4f, 0.2f, -1, 1); p.v[mix] = R (0.7f, 1.0f);
            if (r.nextFloat() < 0.4f + wild * 0.4f)
            {
                p.v[seqOn] = 1; p.v[rate] = (float) pick ({ 0, 1 }); p.v[length] = (float) oddLen (pick ({ 2, 4 }));
                p.v[glide] = R (0.4f, 0.8f); p.v[vowel] = 0; pat = motif ((int) p.v[length], 0.0f, { 0, 3, 4 });
            }
            break;
        case sAngelPad:
            p.v[voices] = (float) I (4, 6); p.v[size] = R (0.2f, 0.6f, -1, 1); p.v[vowel] = R (1.5f, 2.5f, 0, 4); p.v[breath] = R (0.2f, 0.45f);
            p.v[drift] = R (0.5f, 0.8f); p.v[vibrato] = R (0.2f, 0.45f); p.v[reso] = R (0.6f, 0.85f); p.v[width] = R (0.85f, 1.0f);
            p.v[buzz] = R (0.15f, 0.4f); p.v[mix] = R (0.75f, 1.0f);
            break;
        case sTalkbox:
            p.v[seqOn] = 1; p.v[rate] = (float) pick ({ 1, 2, 2, 3 }); p.v[length] = (float) oddLen (pick ({ 4, 8 }));
            p.v[glide] = R (0.35f, 0.7f); p.v[buzz] = R (0.5f, 0.85f); p.v[reso] = R (0.6f, 0.85f); p.v[voices] = 1;
            p.v[consonant] = R (0.1f, 0.4f); p.v[chop] = R (0.0f, 0.3f); p.v[breath] = R (0.0f, 0.15f); p.v[size] = R (-0.2f, 0.2f, -1, 1);
            pat = motif ((int) p.v[length], 0.0f, { 0, 1, 2, 3, 4 });
            break;
        case sWhisper:
            p.v[breath] = R (0.65f, 0.95f); p.v[buzz] = R (0.0f, 0.2f); p.v[voices] = (float) I (1, 4); p.v[vowel] = R (0.0f, 4.0f, 0, 4);
            p.v[reso] = R (0.35f, 0.6f); p.v[mix] = R (0.6f, 0.9f); p.v[width] = R (0.6f, 1.0f); p.v[drift] = R (0.3f, 0.6f);
            if (r.nextFloat() < 0.5f) { p.v[seqOn] = 1; p.v[rate] = (float) pick ({ 1, 2 }); p.v[length] = 4; p.v[glide] = R (0.3f, 0.7f); pat = motif (4, 0.1f, { 0, 3, 4 }); }
            break;
        default: // Glitch
            p.v[seqOn] = 1; p.v[rate] = (float) pick ({ 5, 6, 4, 3 }); p.v[length] = (float) pick ({ 5, 7, 12, 16, 3 });
            p.v[chop] = R (0.5f, 1.0f); p.v[syllable] = R (0.05f, 0.5f); p.v[consonant] = R (0.4f, 1.0f); p.v[glide] = R (0.0f, 0.1f);
            p.v[buzz] = R (0.5f, 1.0f); p.v[reso] = R (0.7f, 1.0f); p.v[size] = R (-0.8f, 0.8f, -1, 1); p.v[voices] = (float) I (1, 3);
            pat = motif ((int) p.v[length], 0.35f, { 0, 1, 2, 3, 4 });
            break;
    }
    setPattern (p, pat);
    p.name = "Gen: " + styleNames()[style] + " " + juce::String (100 + r.nextInt (900));
    return p;
}
} // namespace gen
} // namespace xvx
