#pragma once
// Xoxicoa Vox engine: any sound -> vowel-shaped vocal / choir texture.
//   excitation (input + throat buzz + breath noise + consonant clicks)
//   -> up to 6 "singers" (each: short humanising delay with drift + vibrato, its own vocal-tract size,
//      a stereo pair of 5-formant band-pass banks)
//   -> loudness match -> syllable chop gate on the tempo grid -> mix / output.
// All IIR + short delays: zero plugin latency. Everything is preallocated in prepare().
#include <juce_audio_basics/juce_audio_basics.h>
#include "../Params.h"
#include <array>
#include <cmath>
#include <vector>

namespace xvx::dsp
{
constexpr float kPi = 3.14159265358979f;

struct Formant { float f, gDb, bw; };

// Classic sung-vowel formants (alto-ish), A E I O U, F1..F5.
inline const Formant (&vowelTable())[kNumVowels][5]
{
    static const Formant t[kNumVowels][5] = {
        { { 800, 0, 80 }, { 1150,  -4,  90 }, { 2800, -20, 120 }, { 3500, -36, 130 }, { 4950, -60, 140 } },   // A
        { { 400, 0, 60 }, { 1600, -24,  80 }, { 2700, -30, 120 }, { 3300, -35, 150 }, { 4950, -60, 200 } },   // E
        { { 350, 0, 50 }, { 1700, -20, 100 }, { 2700, -30, 120 }, { 3700, -36, 150 }, { 4950, -60, 200 } },   // I
        { { 450, 0, 70 }, {  800,  -9,  80 }, { 2830, -16, 100 }, { 3500, -28, 130 }, { 4950, -55, 135 } },   // O
        { { 325, 0, 50 }, {  700, -12,  60 }, { 2530, -30, 170 }, { 3500, -40, 180 }, { 4950, -64, 200 } },   // U
    };
    return t;
}

struct FormantSet { std::array<float, 5> f {}, g {}, q {}; };

/** pos: vowel position on the A-E-I-O-U(-A) circle, tract: vocal tract scale (>1 = smaller / brighter),
    closure: 0..1 consonant closure ("m / w" onset), bwMul: bandwidth multiplier (resonance). */
inline FormantSet vowelSet (float pos, float tract, float closure, float bwMul, double fs)
{
    FormantSet s;
    pos = std::fmod (pos, 5.0f); if (pos < 0) pos += 5.0f;
    const int i0 = juce::jlimit (0, 4, (int) pos), i1 = (i0 + 1) % 5;
    const float t = pos - (float) i0;
    const auto& T = vowelTable();
    for (int k = 0; k < 5; ++k)
    {
        const auto& a = T[i0][k]; const auto& b = T[i1][k];
        float f = std::exp (std::log (a.f) + t * (std::log (b.f) - std::log (a.f)));
        float gDb = (a.gDb + t * (b.gDb - a.gDb)) * 0.5f + (k >= 2 ? 5.0f : 0.0f);   // lift the upper formants (presence)
        float bw = a.bw + t * (b.bw - a.bw);
        const float cl = k == 0 ? 0.55f : k == 1 ? 0.42f : 0.18f;
        f *= (1.0f - cl * closure) * tract;
        if (k >= 1) gDb -= 14.0f * closure;
        bw *= std::sqrt (tract) * bwMul * (1.0f + closure);
        f = juce::jlimit (60.0f, (float) (0.45 * fs), f);
        s.f[(size_t) k] = f;
        s.g[(size_t) k] = juce::Decibels::decibelsToGain (gDb);
        s.q[(size_t) k] = juce::jlimit (0.7f, 40.0f, f / juce::jmax (10.0f, bw));
    }
    return s;
}

/** TPT state-variable band-pass, unity peak gain. */
struct Svf
{
    float a1 = 0, a2 = 0, a3 = 0, k = 1, ic1 = 0, ic2 = 0;
    void set (float f, float q, double fs)
    {
        const float g = std::tan (kPi * juce::jmin (f, (float) (0.49 * fs)) / (float) fs);
        k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    inline float bp (float x)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        return k * v1;
    }
    void reset() { ic1 = ic2 = 0; }
};

struct Bank
{
    std::array<Svf, 5> s; std::array<float, 5> g {};
    void set (const FormantSet& fs5, double fs) { for (int k = 0; k < 5; ++k) { s[(size_t) k].set (fs5.f[(size_t) k], fs5.q[(size_t) k], fs); g[(size_t) k] = fs5.g[(size_t) k]; } }
    inline float process (float x) { float y = 0; for (int k = 0; k < 5; ++k) y += g[(size_t) k] * s[(size_t) k].bp (x); return y; }
    void reset() { for (auto& f : s) f.reset(); }
};

struct Params
{
    float vowel = 0, size = 0, reso = 0.55f, buzz = 0.35f, breath = 0.1f;
    int voices = 1;
    float drift = 0.3f, vibrato = 0.15f, width = 0.6f;
    bool seqOn = false; int rate = 2, length = 8;
    float glide = 0.3f, chop = 0, syllable = 0.5f, consonant = 0, mix = 1, outGain = 1;
    std::array<int, kMaxSteps> stepVowel {};
    std::array<bool, kMaxSteps> stepGate {};
};

class Engine
{
public:
    static constexpr int kCtl = 16;   // formant coefficients are recomputed every 16 samples

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        int n = 1; while (n < (int) (0.07 * fs)) n <<= 1;
        ring.assign ((size_t) n, 0.0f); mask = n - 1; w = 0;
        reset();
    }

    void reset()
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        for (int v = 0; v < kMaxVoices; ++v)
        {
            auto& V = voice[(size_t) v];
            V.L.reset(); V.R.reset();
            V.gain = v == 0 ? 1.0f : 0.0f;
            V.vibPh = 0.17f * (float) v; V.drift = 0; V.driftT = 0; V.driftClock = 0;
            V.pan = 0;
        }
        limEnv = 0; envIn = 0; inMS = wetMS = 1e-6f; agc = 1; dc = dcPrev = 0; nzLp = 0;
        vowelS = -1; envS = 1; consT = 10; lastStep = -1; ctl = 0; first = true;
    }

    // display taps
    float dispVowel = 0, dispEnv = 1, dispTract = 1, dispClosure = 0;
    int dispStep = 0;
    FormantSet dispSet;
    std::array<float, kMaxVoices> dispVoiceGain {};

    void process (float* L, float* R, int n, const Params& p, double beat0, double beatInc)
    {
        const double stepBeats = rateBeats (p.rate);
        const int len = juce::jlimit (1, kMaxSteps, p.length);
        const float stepSec = (float) (stepBeats / juce::jmax (1.0e-9, beatInc) / fs);
        const float tauV = p.seqOn ? 0.001f + p.glide * p.glide * 0.9f * stepSec : 0.002f + p.glide * p.glide * 0.4f;
        const float aV = 1.0f - std::exp (-1.0f / (tauV * (float) fs));
        const float aEnv = 1.0f - std::exp (-1.0f / (0.0012f * (float) fs));
        const float aInAtt = 1.0f - std::exp (-1.0f / (0.003f * (float) fs));
        const float aInRel = 1.0f - std::exp (-1.0f / (0.12f * (float) fs));
        const float aMS = 1.0f - std::exp (-1.0f / (0.25f * (float) fs));
        const float aAgcDn = 1.0f - std::exp (-1.0f / (0.03f * (float) fs));   // loudness match: fast down, slow up
        const float aAgcUp = 1.0f - std::exp (-1.0f / (0.35f * (float) fs));
        const float aLimRel = 1.0f - std::exp (-1.0f / (0.08f * (float) fs));
        const float tractG = std::pow (2.0f, p.size * 0.55f);
        const float bwMul = 2.4f * std::pow (0.12f, p.reso);
        const float holdFrac = 0.16f + 0.78f * p.syllable;
        const float buzzD = 1.0f + 7.0f * p.buzz;
        const float invV = 1.0f / std::sqrt ((float) juce::jlimit (1, kMaxVoices, p.voices));
        const float aDrift = p.drift * 1.6f, aVib = p.vibrato * 0.55f;   // ms
        static const float offsetMs[kMaxVoices] = { 0.0f, 6.0f, 11.0f, 16.5f, 21.0f, 26.5f };
        static const float tractBase[kMaxVoices] = { 1.0f, 0.9f, 1.1f, 0.84f, 1.17f, 0.95f };
        const int nv = juce::jlimit (1, kMaxVoices, p.voices);

        for (int i = 0; i < n; ++i)
        {
            // ---- grid
            const double beat = beat0 + (double) i * beatInc;
            const double sp = beat / stepBeats;
            const juce::int64 stepAbs = (juce::int64) std::floor (sp);
            const float frac = (float) (sp - (double) stepAbs);
            int st = (int) (stepAbs % len); if (st < 0) st += len;
            const bool gate = p.stepGate[(size_t) st];
            if (stepAbs != lastStep)
            {
                lastStep = stepAbs;
                if (gate) consT = 0.0f;
            }
            // ---- vowel target + glide
            float target = p.vowel;
            if (p.seqOn && gate) { seqTarget = std::fmod ((float) p.stepVowel[(size_t) st] + p.vowel, 5.0f); }
            if (p.seqOn) target = seqTarget;
            if (vowelS < 0 || first) vowelS = target;
            float d = target - vowelS;
            if (p.seqOn) { if (d > 2.5f) d -= 5.0f; else if (d < -2.5f) d += 5.0f; }
            vowelS += aV * d;
            if (vowelS >= 5.0f) vowelS -= 5.0f; else if (vowelS < 0.0f) vowelS += 5.0f;

            // ---- syllable envelope (chop gate)
            float eT = 0.0f;
            if (gate)
            {
                const float att = juce::jmax (0.02f, 0.0015f / juce::jmax (1.0e-4f, stepSec));
                const float rel = 0.08f;
                eT = frac < att ? frac / att : frac < holdFrac ? 1.0f : juce::jmax (0.0f, 1.0f - (frac - holdFrac) / rel);
            }
            envS += aEnv * (eT - envS);
            const float chopGain = 1.0f - p.chop * (1.0f - envS);

            // ---- consonant
            consT += 1.0f / (float) fs;
            const float closure = p.consonant * std::exp (-consT / 0.035f);
            const float burst = p.consonant * std::exp (-consT / 0.005f);

            // ---- excitation
            const float inL = L[i], inR = R ? R[i] : L[i];
            const float x = 0.5f * (inL + inR);
            const float ax = std::abs (x);
            envIn += (ax > envIn ? aInAtt : aInRel) * (ax - envIn);
            const float norm = 1.0f / juce::jmax (envIn, 1.0e-4f);
            const float xn = juce::jlimit (-4.0f, 4.0f, x * norm);
            const float sat = std::tanh (buzzD * 0.7f * xn);
            float e = (1.0f - p.buzz) * xn + p.buzz * (sat + 0.6f * std::abs (sat));
            // dc block (the rectified part)
            const float eDc = e - dcPrev + 0.9995f * dc; dcPrev = e; dc = eDc; e = eDc;
            const float wn = rng.nextFloat() * 2.0f - 1.0f;
            nzLp += 0.25f * (wn - nzLp);
            const float hiNz = wn - nzLp;
            e = e * (1.0f - 0.65f * p.breath) + 1.4f * p.breath * wn + 2.5f * burst * hiNz;
            const float exc = e * envIn;
            ring[(size_t) w] = exc;

            // ---- control rate: coefficients
            if (ctl == 0)
            {
                for (int v = 0; v < kMaxVoices; ++v)
                {
                    auto& V = voice[(size_t) v];
                    const float gT = v < nv ? 1.0f : 0.0f;
                    if (V.gain < 1.0e-4f && gT == 0.0f) { if (V.gain != 0.0f) { V.gain = 0; V.L.reset(); V.R.reset(); } continue; }
                    // slow random wander
                    V.driftClock -= (float) kCtl / (float) fs;
                    if (V.driftClock <= 0) { V.driftT = rng.nextFloat() * 2.0f - 1.0f; V.driftClock = 0.45f + 0.8f * rng.nextFloat(); }
                    V.drift += (1.0f - std::exp (-(float) kCtl / (0.35f * (float) fs))) * (V.driftT - V.drift);
                    const float posT = nv == 1 ? 0.0f : -1.0f + 2.0f * (float) juce::jmin (v, nv - 1) / (float) (nv - 1);
                    V.pan += 0.05f * (posT - V.pan);
                    const float tr = tractG * tractBase[v] * (1.0f + 0.06f * p.drift * V.drift);
                    const float sw = 0.035f * p.width;
                    const float vp = vowelS + 0.12f * p.drift * V.drift * (v > 0 ? 1.0f : 0.5f);
                    const auto sL = vowelSet (vp, tr * (1.0f - sw), closure, bwMul, fs);
                    const auto sR = vowelSet (vp, tr * (1.0f + sw), closure, bwMul, fs);
                    V.L.set (sL, fs); V.R.set (sR, fs);
                    if (v == 0) { dispSet = vowelSet (vp, tr, closure, bwMul, fs); }
                }
                dispTract = tractG; dispClosure = closure;
            }
            if (++ctl >= kCtl) ctl = 0;

            // ---- singers
            float yL = 0, yR = 0;
            for (int v = 0; v < kMaxVoices; ++v)
            {
                auto& V = voice[(size_t) v];
                const float gT = v < nv ? 1.0f : 0.0f;
                V.gain += 0.0006f * (gT - V.gain);
                if (V.gain < 1.0e-4f && gT == 0.0f) continue;
                V.vibPh += (5.0f + 0.37f * (float) v) / (float) fs;
                if (V.vibPh >= 1.0f) V.vibPh -= 1.0f;
                const float dMs = offsetMs[v] * (0.35f + 0.65f * p.drift) + aDrift * (1.0f + V.drift) + aVib * (1.0f + std::sin (2.0f * kPi * V.vibPh));
                const float ds = dMs * 0.001f * (float) fs;
                const int di = (int) ds; const float fr = ds - (float) di;
                const float a = ring[(size_t) ((w - di) & mask)], b = ring[(size_t) ((w - di - 1) & mask)];
                const float s = a + fr * (b - a);
                const float l = V.L.process (s), r = V.R.process (s);
                const float pa = (V.pan * p.width + 1.0f) * 0.25f * kPi;
                const float gl = std::cos (pa) * 1.41421356f, gr = std::sin (pa) * 1.41421356f;
                yL += V.gain * l * gl; yR += V.gain * r * gr;
            }
            yL *= invV; yR *= invV;
            w = (w + 1) & mask;

            // ---- loudness match (wet sits at the input's level) + chop
            const float ym = 0.5f * (yL + yR);
            inMS += aMS * (x * x - inMS); wetMS += aMS * (ym * ym - wetMS);
            if (inMS > 1.0e-8f) { const float gT = juce::jlimit (0.5f, 10.0f, std::sqrt (inMS / juce::jmax (1.0e-12f, wetMS))); agc += (gT < agc ? aAgcDn : aAgcUp) * (gT - agc); }
            // wet peak limiter (resonant vowels have a high crest factor): instant attack, 80 ms release, ceiling -2 dBFS
            const float wp = agc * juce::jmax (std::abs (yL), std::abs (yR));
            limEnv = wp > limEnv ? wp : limEnv + aLimRel * (wp - limEnv);
            const float lim = limEnv > 0.8f ? 0.8f / limEnv : 1.0f;
            const float wg = agc * lim * chopGain;
            float oL = inL * (1.0f - p.mix) + yL * wg * p.mix;
            float oR = inR * (1.0f - p.mix) + yR * wg * p.mix;
            oL *= p.outGain; oR *= p.outGain;
            L[i] = safe (oL);
            if (R) R[i] = safe (oR);
            first = false;
            dispStep = st;
        }
        dispVowel = vowelS; dispEnv = envS;
        for (int v = 0; v < kMaxVoices; ++v) dispVoiceGain[(size_t) v] = voice[(size_t) v].gain;
    }

private:
    static float safe (float y)
    {
        if (! std::isfinite (y)) return 0.0f;
        const float ay = std::abs (y);
        if (ay > 0.9f) y = std::copysign (0.9f + 0.1f * std::tanh ((ay - 0.9f) * 10.0f), y);
        return y;
    }
    struct Voice { Bank L, R; float gain = 0, vibPh = 0, drift = 0, driftT = 0, driftClock = 0, pan = 0; };
    std::array<Voice, kMaxVoices> voice;
    std::vector<float> ring; int mask = 0, w = 0;
    double fs = 48000.0;
    float limEnv = 0, envIn = 0, inMS = 1e-6f, wetMS = 1e-6f, agc = 1, dc = 0, dcPrev = 0, nzLp = 0;
    float vowelS = -1, seqTarget = 0, envS = 1, consT = 10;
    juce::int64 lastStep = -1;
    int ctl = 0; bool first = true;
    juce::Random rng { 0x5eed };
};
} // namespace xvx::dsp
