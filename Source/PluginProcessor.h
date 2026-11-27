#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "Presets.h"
#include "dsp/VoxEngine.h"
#include <array>
#include <atomic>

class XoxicoaVoxProcessor : public juce::AudioProcessor
{
public:
    XoxicoaVoxProcessor();
    ~XoxicoaVoxProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Xoxicoa Vox"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override { return (int) factory.size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int i) override { loadFactory (i); }
    const juce::String getProgramName (int i) override { return juce::isPositiveAndBelow (i, (int) factory.size()) ? factory[(size_t) i].name : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadFactory (int index);
    void applyPreset (const xvx::PresetData& p);
    void generate();
    void setParam (const juce::String& id, float realValue);
    float getParam (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }

    // step pattern (UI thread writes, audio thread reads)
    void setStep (int i, int vowel, bool gate);
    int stepVowel (int i) const { return stepVow[(size_t) i].load(); }
    bool stepGate (int i) const { return stepOn[(size_t) i].load(); }
    juce::String patternString() const;

    int genStyle = xvx::gen::sRageChops;   // saved with the project
    float wild = 0.3f;                      // saved with the project
    juce::String presetName { "Init (Aah)" };
    juce::Random genRng;
    std::atomic<int> patternVersion { 0 };

    // display feed (audio thread -> editor)
    std::atomic<float> dispVowel { 0 }, dispEnv { 1 }, dispTract { 1 }, dispClosure { 0 }, dispLevel { 0 };
    std::atomic<int> dispStep { 0 };
    std::array<std::atomic<float>, 5> dispF {}, dispG {}, dispQ {};
    std::array<std::atomic<float>, xvx::kMaxVoices> dispVoice {};
    std::atomic<bool> hostPlaying { false };

    juce::AudioProcessorValueTreeState apvts;
    int currentPreset = 0;

private:
    std::vector<xvx::PresetData> factory;
    std::array<std::atomic<int>, xvx::kMaxSteps> stepVow {};
    std::array<std::atomic<bool>, xvx::kMaxSteps> stepOn {};
    std::atomic<float> *pVowel, *pSize, *pReso, *pBuzz, *pBreath, *pVoices, *pDrift, *pVib, *pWidth,
                       *pSeq, *pRate, *pLen, *pGlide, *pChop, *pSyl, *pCons, *pMix, *pOut;
    xvx::dsp::Engine engine;
    double fs = 48000.0, freeBeats = 0.0;
    float mixS = 1, outS = 1; bool firstBlock = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XoxicoaVoxProcessor)
};
