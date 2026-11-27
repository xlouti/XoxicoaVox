#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

using namespace xvx;

XoxicoaVoxProcessor::XoxicoaVoxProcessor()
    : juce::AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                             .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "XoxicoaVox", createLayout())
{
    auto P = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pVowel = P (ID::vowel); pSize = P (ID::size); pReso = P (ID::reso); pBuzz = P (ID::buzz); pBreath = P (ID::breath);
    pVoices = P (ID::voices); pDrift = P (ID::drift); pVib = P (ID::vibrato); pWidth = P (ID::width);
    pSeq = P (ID::seqOn); pRate = P (ID::rate); pLen = P (ID::length); pGlide = P (ID::glide);
    pChop = P (ID::chop); pSyl = P (ID::syllable); pCons = P (ID::consonant); pMix = P (ID::mix); pOut = P (ID::out);
    for (auto& a : dispVoice) a.store (0.0f);
    factory = makeFactoryPresets();
    genRng.setSeedRandomly();
    loadFactory (0);
}

bool XoxicoaVoxProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void XoxicoaVoxProcessor::setParam (const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
}

void XoxicoaVoxProcessor::setStep (int i, int vowel, bool gate)
{
    if (! juce::isPositiveAndBelow (i, kMaxSteps)) return;
    stepVow[(size_t) i].store (juce::jlimit (0, 4, vowel));
    stepOn[(size_t) i].store (gate);
    ++patternVersion;
}

juce::String XoxicoaVoxProcessor::patternString() const
{
    std::array<int, kMaxSteps> v {}; std::array<bool, kMaxSteps> g {};
    for (int i = 0; i < kMaxSteps; ++i) { v[(size_t) i] = stepVow[(size_t) i].load(); g[(size_t) i] = stepOn[(size_t) i].load(); }
    return patternText (v, g);
}

void XoxicoaVoxProcessor::applyPreset (const PresetData& p)
{
    for (auto& [id, v] : p.v) setParam (id, v);
    for (int i = 0; i < kMaxSteps; ++i) setStep (i, p.vow[(size_t) i], p.gate[(size_t) i]);
    presetName = p.name;
    updateHostDisplay();
}

void XoxicoaVoxProcessor::loadFactory (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) factory.size())) return;
    currentPreset = index;
    applyPreset (factory[(size_t) index]);
}

void XoxicoaVoxProcessor::generate()
{
    applyPreset (gen::generate (genStyle, wild, genRng));
}

void XoxicoaVoxProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    engine.prepare (fs);
    freeBeats = 0; firstBlock = true;
}

void XoxicoaVoxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int N = buffer.getNumSamples();
    const int nch = juce::jmin (2, buffer.getNumChannels());
    if (N == 0 || nch == 0) return;
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, N);

    double bpm = 150.0, ppq = 0.0; bool playing = false, havePpq = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) if (*b > 20.0 && *b < 999.0) bpm = *b;
            playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) { ppq = *q; havePpq = true; }
        }
    const bool sync = havePpq && playing;
    hostPlaying.store (sync);
    const double beatInc = bpm / 60.0 / fs;
    const double beat0 = sync ? ppq : freeBeats;
    freeBeats = beat0 + N * beatInc;

    dsp::Params p;
    p.vowel = pVowel->load(); p.size = pSize->load(); p.reso = pReso->load(); p.buzz = pBuzz->load(); p.breath = pBreath->load();
    p.voices = (int) std::lround (pVoices->load()); p.drift = pDrift->load(); p.vibrato = pVib->load(); p.width = pWidth->load();
    p.seqOn = pSeq->load() > 0.5f; p.rate = (int) pRate->load(); p.length = (int) std::lround (pLen->load()); p.glide = pGlide->load();
    p.chop = pChop->load(); p.syllable = pSyl->load(); p.consonant = pCons->load();
    for (int i = 0; i < kMaxSteps; ++i) { p.stepVowel[(size_t) i] = stepVow[(size_t) i].load(); p.stepGate[(size_t) i] = stepOn[(size_t) i].load(); }

    // mix / output are ramped across the block in sub-blocks of 32
    const float mixT = pMix->load(), outT = juce::Decibels::decibelsToGain (pOut->load());
    if (firstBlock) { mixS = mixT; outS = outT; firstBlock = false; }
    float* L = buffer.getWritePointer (0);
    float* R = nch > 1 ? buffer.getWritePointer (1) : nullptr;
    float peak = 0;
    for (int s0 = 0; s0 < N; s0 += 32)
    {
        const int n = juce::jmin (32, N - s0);
        const float k = 1.0f - std::pow (1.0f - 0.002f, (float) n);
        mixS += k * (mixT - mixS); outS += k * (outT - outS);
        p.mix = mixS; p.outGain = outS;
        engine.process (L + s0, R ? R + s0 : nullptr, n, p, beat0 + s0 * beatInc, beatInc);
    }
    for (int c = 0; c < nch; ++c) peak = juce::jmax (peak, buffer.getMagnitude (c, 0, N));

    dispVowel.store (engine.dispVowel); dispEnv.store (engine.dispEnv); dispStep.store (engine.dispStep);
    dispTract.store (engine.dispTract); dispClosure.store (engine.dispClosure);
    for (int k = 0; k < 5; ++k) { dispF[(size_t) k].store (engine.dispSet.f[(size_t) k]); dispG[(size_t) k].store (engine.dispSet.g[(size_t) k]); dispQ[(size_t) k].store (engine.dispSet.q[(size_t) k]); }
    for (int v = 0; v < kMaxVoices; ++v) dispVoice[(size_t) v].store (engine.dispVoiceGain[(size_t) v]);
    dispLevel.store (juce::jmax (peak, dispLevel.load() * 0.85f));
}

void XoxicoaVoxProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("preset", currentPreset, nullptr);
    st.setProperty ("presetName", presetName, nullptr);
    st.setProperty ("genStyle", genStyle, nullptr);
    st.setProperty ("wild", wild, nullptr);
    st.setProperty ("pattern", patternString(), nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void XoxicoaVoxProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto st = juce::ValueTree::fromXml (*xml);
            currentPreset = (int) st.getProperty ("preset", 0);
            presetName = st.getProperty ("presetName", getProgramName (currentPreset)).toString();
            genStyle = juce::jlimit (0, gen::kNumStyles - 1, (int) st.getProperty ("genStyle", genStyle));
            wild = juce::jlimit (0.0f, 1.0f, (float) st.getProperty ("wild", wild));
            const auto pat = st.getProperty ("pattern", "").toString();
            if (pat.length() >= kMaxSteps)
            {
                PresetData tmp; setPattern (tmp, pat);
                for (int i = 0; i < kMaxSteps; ++i) setStep (i, tmp.vow[(size_t) i], tmp.gate[(size_t) i]);
            }
            for (auto* k : { "presetName", "genStyle", "wild", "pattern" }) st.removeProperty (k, nullptr);
            apvts.replaceState (st);
        }
}

juce::AudioProcessorEditor* XoxicoaVoxProcessor::createEditor() { return new XoxicoaVoxEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new XoxicoaVoxProcessor(); }
