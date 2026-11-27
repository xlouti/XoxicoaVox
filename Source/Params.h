#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>

// Every host parameter of Xoxicoa Vox. The step pattern (vowel + on/off per step) lives in the
// saved state, not in host parameters.
namespace xvx
{
namespace ID
{
    inline constexpr const char* vowel     = "vowel";      // 0..4  A E I O U (morphs in between)
    inline constexpr const char* size      = "size";       // -1..1 vocal tract: giant .. chipmunk
    inline constexpr const char* reso      = "reso";       // 0..1  formant sharpness
    inline constexpr const char* buzz      = "buzz";       // 0..1  throat buzz (harmonics fed to the vowels)
    inline constexpr const char* breath    = "breath";     // 0..1  whisper / air noise shaped by the vowel
    inline constexpr const char* voices    = "voices";     // 1..6  choir singers
    inline constexpr const char* drift     = "drift";      // 0..1  pitch + mouth wander between singers
    inline constexpr const char* vibrato   = "vibrato";    // 0..1  singer vibrato
    inline constexpr const char* width     = "width";      // 0..1  stereo spread
    inline constexpr const char* seqOn     = "seqOn";      // bool  vowel sequencer on
    inline constexpr const char* rate      = "rate";       // step length
    inline constexpr const char* length    = "length";     // 1..16 steps
    inline constexpr const char* glide     = "glide";      // 0..1  vowel glide time
    inline constexpr const char* chop      = "chop";       // 0..1  vocal-chop gate depth
    inline constexpr const char* syllable  = "syllable";   // 0..1  chop length: short "ta" .. long "aah"
    inline constexpr const char* consonant = "consonant";  // 0..1  "ya / wa" onset + "t" click on each step
    inline constexpr const char* mix       = "mix";
    inline constexpr const char* out       = "out";
}

inline constexpr int kMaxSteps = 16;
inline constexpr int kMaxVoices = 6;
inline constexpr int kNumVowels = 5;

inline juce::StringArray vowelLetters() { return { "A", "E", "I", "O", "U" }; }
inline juce::StringArray rateNames()    { return { "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }; }
inline double rateBeats (int i)         { static const double b[] = { 2.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 }; return b[juce::jlimit (0, 6, i)]; }

inline juce::String vowelText (float v)
{
    const auto L = vowelLetters();
    const int i = juce::jlimit (0, 4, (int) std::floor (v));
    const float f = v - (float) i;
    if (f < 0.04f || i >= 4) return L[i];
    if (f > 0.96f) return L[juce::jmin (4, i + 1)];
    return L[i] + ">" + L[i + 1] + " " + juce::String (juce::roundToInt (f * 100.0f)) + "%";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; };
    auto addF = [&] (const char* id, const char* name, float mn, float mx, float def, std::function<String (float, int)> fmt)
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (mn, mx), def,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction (fmt)));
    };
    addF (ID::vowel, "Vowel", 0.0f, 4.0f, 0.0f, [] (float v, int) { return vowelText (v); });
    addF (ID::size, "Size", -1.0f, 1.0f, 0.0f, [] (float v, int)
          {
              if (std::abs (v) < 0.03f) return String ("Normal");
              return (v < 0 ? String ("Giant ") : String ("Small ")) + String (roundToInt (std::abs (v) * 100.0f)) + "%";
          });
    addF (ID::reso, "Resonance", 0.0f, 1.0f, 0.55f, pct);
    addF (ID::buzz, "Buzz", 0.0f, 1.0f, 0.35f, pct);
    addF (ID::breath, "Breath", 0.0f, 1.0f, 0.1f, pct);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { ID::voices, 1 }, "Choir Voices", 1, kMaxVoices, 1,
                                                AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v == 1 ? String ("Solo") : String (v) + " singers"; })));
    addF (ID::drift, "Drift", 0.0f, 1.0f, 0.3f, pct);
    addF (ID::vibrato, "Vibrato", 0.0f, 1.0f, 0.15f, pct);
    addF (ID::width, "Width", 0.0f, 1.0f, 0.6f, pct);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ID::seqOn, 1 }, "Vowel Seq", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::rate, 1 }, "Step Rate", rateNames(), 2));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { ID::length, 1 }, "Steps", 1, kMaxSteps, 8,
                                                AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return String (v) + " steps"; })));
    addF (ID::glide, "Glide", 0.0f, 1.0f, 0.3f, pct);
    addF (ID::chop, "Chop", 0.0f, 1.0f, 0.0f, pct);
    addF (ID::syllable, "Syllable", 0.0f, 1.0f, 0.5f, [] (float v, int)
          { return v < 0.33f ? "Short " + String (roundToInt (v * 100.0f)) + "%" : v < 0.66f ? "Mid " + String (roundToInt (v * 100.0f)) + "%" : "Long " + String (roundToInt (v * 100.0f)) + "%"; });
    addF (ID::consonant, "Consonant", 0.0f, 1.0f, 0.0f, pct);
    addF (ID::mix, "Mix", 0.0f, 1.0f, 1.0f, pct);
    addF (ID::out, "Output", -24.0f, 12.0f, 0.0f, [] (float v, int) { return String (v, 1) + " dB"; });
    return l;
}
} // namespace xvx
