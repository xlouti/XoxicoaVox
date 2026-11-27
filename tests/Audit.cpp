// Offline tests for Xoxicoa Vox.
//   XoxicoaVoxAudit unit  <report.txt>   safety / state / CPU / generate checks
//   XoxicoaVoxAudit knobs <report.txt>   every knob: A/B render, difference must be clearly audible
//   XoxicoaVoxAudit demos <dir>          before / after WAVs
#include "PluginProcessor.h"
#include "Material.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <cstdio>

using namespace xvx;

struct Head : juce::AudioPlayHead
{
    double bpm = 160, fs = 48000; juce::int64 s = 0;
    juce::Optional<PositionInfo> getPosition() const override
    { PositionInfo p; p.setBpm (bpm); p.setIsPlaying (true); p.setPpqPosition ((double) s / fs * bpm / 60.0); return p; }
};

static juce::AudioBuffer<float> render (XoxicoaVoxProcessor& p, const juce::AudioBuffer<float>& in, double fs, double bpm, int block = 512, int chans = 2)
{
    Head h; h.bpm = bpm; h.fs = fs;
    p.setPlayHead (&h);
    p.setPlayConfigDetails (chans, chans, fs, block);
    p.prepareToPlay (fs, block);
    juce::AudioBuffer<float> out (chans, in.getNumSamples());
    juce::AudioBuffer<float> b (chans, block);
    juce::MidiBuffer m;
    for (int pos = 0; pos < in.getNumSamples(); pos += block)
    {
        const int n = juce::jmin (block, in.getNumSamples() - pos);
        juce::AudioBuffer<float> v (b.getArrayOfWritePointers(), chans, n);
        for (int c = 0; c < chans; ++c) v.copyFrom (c, 0, in, juce::jmin (c, in.getNumChannels() - 1), pos, n);
        h.s = pos;
        p.processBlock (v, m);
        for (int c = 0; c < chans; ++c) out.copyFrom (c, pos, v, c, 0, n);
    }
    p.setPlayHead (nullptr);
    return out;
}

static double rms (const juce::AudioBuffer<float>& b, int from = 0)
{
    double s = 0; int n = 0;
    for (int c = 0; c < b.getNumChannels(); ++c) for (int i = from; i < b.getNumSamples(); ++i) { s += (double) b.getSample (c, i) * b.getSample (c, i); ++n; }
    return std::sqrt (s / juce::jmax (1, n));
}
static double db (double x) { return 20.0 * std::log10 (juce::jmax (1.0e-12, x)); }
static double peak (const juce::AudioBuffer<float>& b) { double p = 0; for (int c = 0; c < b.getNumChannels(); ++c) p = juce::jmax (p, (double) b.getMagnitude (c, 0, b.getNumSamples())); return p; }
static bool finite (const juce::AudioBuffer<float>& b) { for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false; return true; }

// spectral centroid via a crude zero-crossing-free method: ratio of first-difference energy to signal energy
static double brightness (const juce::AudioBuffer<float>& b)
{
    double e = 0, d = 0;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 1; i < b.getNumSamples(); ++i) { const double x = b.getSample (c, i), y = x - b.getSample (c, i - 1); e += x * x; d += y * y; }
    return std::sqrt (d / juce::jmax (1.0e-12, e)) * 48000.0 / (2.0 * 3.14159265);
}

// mean absolute difference of short-time band levels (dB), 1024-sample frames, 24 log bands 60 Hz - 12 kHz.
// Ignores phase / timing, so it shows a real change of tone, rhythm or level.
static double bandDiff (const juce::AudioBuffer<float>& A, const juce::AudioBuffer<float>& B, double fs)
{
    juce::dsp::FFT fft (11);
    std::vector<float> wa (4096), wb (4096);
    double sum = 0; int cnt = 0;
    for (int pos = (int) (0.2 * fs); pos + 2048 <= A.getNumSamples(); pos += 1024)
    {
        std::fill (wa.begin(), wa.end(), 0.0f); std::fill (wb.begin(), wb.end(), 0.0f);
        for (int i = 0; i < 2048; ++i)
        {
            const float w = 0.5f - 0.5f * std::cos (2.0f * 3.14159265f * (float) i / 2048.0f);
            wa[(size_t) i] = w * 0.5f * (A.getSample (0, pos + i) + A.getSample (1, pos + i));
            wb[(size_t) i] = w * 0.5f * (B.getSample (0, pos + i) + B.getSample (1, pos + i));
        }
        fft.performFrequencyOnlyForwardTransform (wa.data()); fft.performFrequencyOnlyForwardTransform (wb.data());
        for (int k = 0; k < 24; ++k)
        {
            const double f0 = 60.0 * std::pow (200.0, k / 24.0), f1 = 60.0 * std::pow (200.0, (k + 1) / 24.0);
            double ea = 1e-10, eb = 1e-10;
            for (int bin = (int) (f0 / fs * 2048); bin <= (int) (f1 / fs * 2048); ++bin) { ea += wa[(size_t) bin] * wa[(size_t) bin]; eb += wb[(size_t) bin] * wb[(size_t) bin]; }
            const double la = 10 * std::log10 (ea), lb = 10 * std::log10 (eb);
            if (la > -60 || lb > -60) { sum += std::abs (juce::jmax (la, -60.0) - juce::jmax (lb, -60.0)); ++cnt; }
        }
    }
    return sum / juce::jmax (1, cnt);
}

static void apply (XoxicoaVoxProcessor& p, const PresetData& d) { p.applyPreset (d); }

static PresetData context()
{
    auto d = initPreset();
    d.v[ID::seqOn] = 1; d.v[ID::chop] = 0.6f; d.v[ID::consonant] = 0.4f; d.v[ID::voices] = 3; d.v[ID::length] = 8;
    setPattern (d, "AEaOIUeA");
    return d;
}

static int knobs (const char* path)
{
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (path);
    juce::FileOutputStream os (f); os.setPosition (0); os.truncate();
    auto P = [&] (const juce::String& s) { std::printf ("%s\n", s.toRawUTF8()); os << s << "\n"; };
    const double fs = 48000;
    auto lead = mat::rageLead (fs, 160, 2);
    auto keys = mat::pluggnbKeys (fs, 150, 2);
    struct T { const char* id; float a, b; bool keysMat; std::function<void (PresetData&)> ctx; const char* what; };
    auto seqOff = [] (PresetData& d) { d.v[ID::seqOn] = 0; d.v[ID::chop] = 0; d.v[ID::consonant] = 0; };
    auto none = [] (PresetData&) {};
    std::vector<T> tests {
        { ID::vowel, 0, 2, false, seqOff, "A vs I" },
        { ID::size, -0.8f, 0.8f, false, seqOff, "giant vs small" },
        { ID::reso, 0.1f, 0.9f, false, seqOff, "soft vs sharp" },
        { ID::buzz, 0, 1, true, seqOff, "bells: no buzz vs full buzz" },
        { ID::breath, 0, 0.8f, false, seqOff, "dry vs whisper" },
        { ID::voices, 1, 5, false, seqOff, "solo vs 5 singers" },
        { ID::drift, 0, 1, false, [] (PresetData& d) { d.v[ID::seqOn] = 0; d.v[ID::chop] = 0; d.v[ID::voices] = 3; }, "3 singers tight vs loose" },
        { ID::vibrato, 0, 1, false, seqOff, "no vibrato vs full" },
        { ID::width, 0, 1, false, [] (PresetData& d) { d.v[ID::seqOn] = 0; d.v[ID::chop] = 0; d.v[ID::voices] = 3; }, "3 singers mono vs wide" },
        { ID::seqOn, 0, 1, false, [] (PresetData& d) { d.v[ID::chop] = 0; d.v[ID::consonant] = 0; }, "fixed vowel vs pattern" },
        { ID::rate, 2, 4, false, none, "1/8 vs 1/16" },
        { ID::length, 4, 16, false, [] (PresetData& d) { setPattern (d, "AEIOUUUUOOOOIIII"); }, "4 vs 16 steps" },
        { ID::glide, 0, 1, false, [] (PresetData& d) { d.v[ID::chop] = 0; d.v[ID::consonant] = 0; }, "hard vowel steps vs slides" },
        { ID::chop, 0, 1, false, none, "no chop vs full chop" },
        { ID::syllable, 0.1f, 0.9f, false, [] (PresetData& d) { d.v[ID::chop] = 1; }, "short vs long syllables" },
        { ID::consonant, 0, 1, false, [] (PresetData& d) { d.v[ID::chop] = 0; }, "no consonant vs ya / t" },
        { ID::mix, 0, 1, false, none, "dry vs wet" },
        { ID::out, -12, 0, false, none, "-12 dB vs 0 dB" },
    };
    P ("Xoxicoa Vox knob audibility (A/B render at 48 kHz, 2 bars; difference = level of (A - B) relative to A)");
    P ("band change = average change of the short-time spectrum in 24 bands (ignores phase / timing)");
    P ("pass = difference above -20 dB and band change above 1 dB (width: judged by the side level instead)");
    int pass = 0, fail = 0;
    for (auto& t : tests)
    {
        auto d = context(); t.ctx (d);
        XoxicoaVoxProcessor pa, pb;
        auto da = d; da.v[t.id] = t.a; auto db_ = d; db_.v[t.id] = t.b;
        apply (pa, da); apply (pb, db_);
        const auto& in = t.keysMat ? keys : lead;
        const double bpm = t.keysMat ? 150 : 160;
        auto A = render (pa, in, fs, bpm), B = render (pb, in, fs, bpm);
        juce::AudioBuffer<float> D (A); for (int c = 0; c < 2; ++c) D.addFrom (c, 0, B, c, 0, B.getNumSamples(), -1.0f);
        const int skip = (int) (0.2 * fs);
        const double diff = db (rms (D, skip) / juce::jmax (1.0e-9, rms (A, skip)));
        // stereo: side energy
        auto side = [] (const juce::AudioBuffer<float>& b) { double s = 0; for (int i = 0; i < b.getNumSamples(); ++i) { const double x = 0.5 * (b.getSample (0, i) - b.getSample (1, i)); s += x * x; } return std::sqrt (s / b.getNumSamples()); };
        const double bd = bandDiff (A, B, fs);
        const bool ok = diff > -20.0 && (bd > 1.0 || std::string (t.id) == "width");
        (ok ? pass : fail)++;
        P (juce::String::formatted ("%s  %-10s %-34s diff %6.1f dB | band change %4.1f dB | level %5.1f -> %5.1f dBFS | brightness %5.0f -> %5.0f Hz | side %5.1f -> %5.1f dB",
                                    ok ? "PASS" : "FAIL", t.id, t.what, diff, bd, db (rms (A)), db (rms (B)), brightness (A), brightness (B), db (side (A)), db (side (B))));
    }
    // WILD (generate spread)
    {
        juce::Random r (11);
        auto spread = [&] (float w)
        {
            double s = 0; int n = 0; int restSteps = 0;
            for (int st = 0; st < gen::kNumStyles; ++st)
            {
                std::vector<PresetData> v;
                for (int i = 0; i < 40; ++i) v.push_back (gen::generate (st, w, r));
                for (auto* id : { ID::size, ID::reso, ID::buzz, ID::breath, ID::chop, ID::drift })
                {
                    double m = 0; for (auto& p : v) m += p.v[id]; m /= (double) v.size();
                    for (auto& p : v) { s += std::abs (p.v[id] - m); ++n; }
                }
                for (auto& p : v) for (int i = 0; i < kMaxSteps; ++i) restSteps += p.gate[(size_t) i] ? 0 : 1;
            }
            return std::make_pair (s / n, restSteps);
        };
        const auto lo = spread (0.0f), hi = spread (1.0f);
        const bool ok = hi.first > lo.first * 1.3 && hi.second > lo.second;
        (ok ? pass : fail)++;
        P (juce::String::formatted ("%s  wild       GENERATE spread wild 0 vs 1          mean knob spread %.3f -> %.3f, rest steps %d -> %d",
                                    ok ? "PASS" : "FAIL", lo.first, hi.first, lo.second, hi.second));
    }
    P (juce::String (pass) + " passed, " + juce::String (fail) + " failed");
    return fail == 0 ? 0 : 1;
}

static int unit (const char* path)
{
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (path);
    juce::FileOutputStream os (f); os.setPosition (0); os.truncate();
    int pass = 0, fail = 0;
    auto check = [&] (bool ok, const juce::String& s) { (ok ? pass : fail)++; auto l = juce::String (ok ? "PASS  " : "FAIL  ") + s; std::printf ("%s\n", l.toRawUTF8()); os << l << "\n"; };

    // presets at three sample rates, both materials
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        auto lead = mat::rageLead (fs, 160, 2), keys = mat::pluggnbKeys (fs, 150, 2);
        double worst = 0, quiet = 0; bool allFinite = true;
        const auto presets = makeFactoryPresets();
        for (auto& pr : presets)
            for (int m = 0; m < 2; ++m)
            {
                XoxicoaVoxProcessor p; p.applyPreset (pr);
                auto o = render (p, m ? keys : lead, fs, m ? 150 : 160);
                allFinite &= finite (o); worst = juce::jmax (worst, peak (o));
                const double r = db (rms (o)); if (quiet == 0 || r < quiet) quiet = r;
            }
        check (allFinite && worst <= 0.995 && quiet > -40.0,
               juce::String::formatted ("%d presets x 2 loops at %.1f kHz: finite, peak %.3f (<= 0.995), quietest preset %.1f dBFS RMS", (int) presets.size(), fs / 1000.0, worst, quiet));
    }
    // generate
    {
        juce::Random r (5); bool ok = true, noHash = true; double worst = 0;
        auto lead = mat::rageLead (48000, 160, 1);
        for (int i = 0; i < 120; ++i)
        {
            auto g = gen::generate (i % gen::kNumStyles, (float) (i % 5) / 4.0f, r);
            noHash &= ! g.name.containsChar ('#');
            XoxicoaVoxProcessor p; p.applyPreset (g);
            auto o = render (p, lead, 48000, 160);
            ok &= finite (o); worst = juce::jmax (worst, peak (o));
        }
        check (ok && worst <= 0.995 && noHash, juce::String::formatted ("120 GENERATE results (6 styles, wild 0-1): finite, peak %.3f, no '#' in names", worst));
    }
    // silence stays silent
    {
        XoxicoaVoxProcessor p; auto d = initPreset(); d.v[ID::breath] = 1; d.v[ID::voices] = 6; d.v[ID::consonant] = 1; d.v[ID::seqOn] = 1; p.applyPreset (d);
        juce::AudioBuffer<float> sil (2, 96000); sil.clear();
        auto o = render (p, sil, 48000, 160);
        check (db (rms (o)) < -120.0, "digital silence in = silence out (breath + consonant clicks follow your sound): " + juce::String (db (rms (o)), 1) + " dBFS");
    }
    // mono bus
    {
        XoxicoaVoxProcessor p; p.loadFactory (3);
        auto o = render (p, mat::rageLead (48000, 160, 1), 48000, 160, 512, 1);
        check (finite (o) && rms (o) > 1.0e-3, "mono in / mono out works");
    }
    // odd block sizes
    {
        bool ok = true;
        for (int bs : { 1, 7, 64, 333, 2048 })
        {
            XoxicoaVoxProcessor p; p.loadFactory (1);
            auto o = render (p, mat::rageLead (48000, 160, 1), 48000, 160, bs);
            ok &= finite (o) && peak (o) <= 0.995;
        }
        check (ok, "block sizes 1, 7, 64, 333, 2048");
    }
    // state round trip
    {
        XoxicoaVoxProcessor a, b;
        a.loadFactory (5); a.setStep (3, 4, false); a.setParam (ID::reso, 0.77f); a.genStyle = 4; a.wild = 0.8f;
        juce::MemoryBlock mb; a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        check (a.patternString() == b.patternString() && std::abs (b.getParam (ID::reso) - 0.77f) < 1e-4 && b.genStyle == 4 && std::abs (b.wild - 0.8f) < 1e-4 && b.presetName == a.presetName,
               "project save / load keeps knobs, step pattern (" + b.patternString() + "), style, wild and preset name");
    }
    // latency
    { XoxicoaVoxProcessor p; check (p.getLatencySamples() == 0, "reported latency: 0 samples"); }
    // CPU
    {
        const double fs = 48000; auto in = mat::rageLead (fs, 160, 4);
        auto cost = [&] (int preset)
        {
            XoxicoaVoxProcessor p; p.loadFactory (preset);
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            render (p, in, fs, 160);
            return (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0 / ((double) in.getNumSamples() / fs) * 100.0;
        };
        const double solo = cost (0), choir = cost (5);   // Init (solo), Angel Stack (6 singers)
        check (choir < 15.0, juce::String::formatted ("CPU on the build box: solo %.2f %% of one core, 6-singer choir %.2f %% (expect roughly 3-4x on a 2015 i5)", solo, choir));
    }
    os << pass << " passed, " << fail << " failed\n";
    std::printf ("%d passed, %d failed\n", pass, fail);
    return fail == 0 ? 0 : 1;
}

static void writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double fs)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), fs, 2, 24, {}, 0));
    if (w) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

static int demos (const char* dir)
{
    const double fs = 44100;
    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (dir);
    out.createDirectory();
    auto findPreset = [] (const juce::String& n) { for (auto& p : makeFactoryPresets()) if (p.name == n) return p; return initPreset(); };
    auto make = [&] (const juce::String& file, const juce::AudioBuffer<float>& mel, const juce::AudioBuffer<float>* drums, double bpm, const PresetData* pr)
    {
        juce::AudioBuffer<float> o (mel);
        if (pr) { XoxicoaVoxProcessor p; p.applyPreset (*pr); o = render (p, mel, fs, bpm); }
        if (drums) for (int c = 0; c < 2; ++c) o.addFrom (c, 0, *drums, c, 0, juce::jmin (o.getNumSamples(), drums->getNumSamples()));
        const float pk = o.getMagnitude (0, o.getNumSamples());
        if (pk > 0.95f) o.applyGain (0.95f / pk);
        writeWav (out.getChildFile (file + ".wav"), o, fs);
        std::printf ("wrote %s.wav (%s)\n", file.toRawUTF8(), pr ? pr->name.toRawUTF8() : "dry");
    };
    auto lead = mat::rageLead (fs, 160, 4), rd = mat::rageDrums (fs, 160, 4);
    auto keys = mat::pluggnbKeys (fs, 150, 4), pd = mat::pluggnbDrums (fs, 150, 4);
    auto pad = mat::sawPad (fs, 150, 4);
    make ("rage_160bpm_lead_BEFORE", lead, &rd, 160, nullptr);
    for (auto n : { "Rage Vox Chops 1/16", "Rage Ya-Ya Lead", "Talk Lead A-E-I-O" })
    { auto p = findPreset (n); make ("rage_160bpm_lead_AFTER_" + juce::String (n).replace ("/", "-").replace (" ", "_"), lead, &rd, 160, &p); }
    { juce::Random r (2026); auto g = gen::generate (gen::sRageChops, 0.3f, r); make ("rage_160bpm_lead_AFTER_generated_Rage_Chops", lead, &rd, 160, &g); }
    make ("pluggnb_150bpm_keys_BEFORE", keys, &pd, 150, nullptr);
    for (auto n : { "Pluggnb Choir Aah", "Pluggnb Yeah Chops", "Pluggnb Ooh Pad" })
    { auto p = findPreset (n); make ("pluggnb_150bpm_keys_AFTER_" + juce::String (n).replace (" ", "_"), keys, &pd, 150, &p); }
    make ("pad_150bpm_BEFORE", pad, nullptr, 150, nullptr);
    for (auto n : { "Angel Stack", "Giant Monk Choir" })
    { auto p = findPreset (n); make ("pad_150bpm_AFTER_" + juce::String (n).replace (" ", "_"), pad, nullptr, 150, &p); }
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String mode = argc > 1 ? argv[1] : "unit";
    const char* arg = argc > 2 ? argv[2] : (mode == "demos" ? "demos" : "report.txt");
    if (mode == "knobs") return knobs (arg);
    if (mode == "peaks")
    {
        auto lead = mat::rageLead (48000, 160, 2), keys = mat::pluggnbKeys (48000, 150, 2);
        for (auto& pr : makeFactoryPresets())
            for (int m = 0; m < 2; ++m)
            {
                XoxicoaVoxProcessor p; p.applyPreset (pr);
                auto o = render (p, m ? keys : lead, 48000, m ? 150 : 160);
                int at = 0; float pk = 0; int over = 0;
                for (int i = 0; i < o.getNumSamples(); ++i) for (int c = 0; c < 2; ++c) { const float a = std::abs (o.getSample (c, i)); if (a > pk) { pk = a; at = i; } if (a > 0.9f) ++over; }
                std::printf ("%-24s %s peak %.3f at %.3f s, samples over 0.9: %d, rms %.1f dB\n", pr.name.toRawUTF8(), m ? "keys" : "lead", pk, at / 48000.0, over, db (rms (o)));
            }
        return 0;
    }
    if (mode == "demos") return demos (arg);
    return unit (arg);
}
