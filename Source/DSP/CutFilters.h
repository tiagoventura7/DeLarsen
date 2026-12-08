#pragma once
// DeLarsen - Low Cut (high-pass) and High Cut (low-pass), 12 dB/oct, zero latency.
// "Curve" (resonance) is given in dB relative to a Butterworth response:
//   0 dB = Butterworth (Q 0.707), + = resonant bump at the cutoff, - = softer knee.

#include "FeedbackSuppressor.h"
#include <complex>

namespace dl
{
struct CutSettings
{
    bool  lcOn = false, hcOn = false;
    float lcFreq = 100.0f, lcRes = 0.0f;
    float hcFreq = 10000.0f, hcRes = 0.0f;
};

struct BiquadCoefs { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };

inline double qFromResDb (float resDb) { return 0.70710678 * std::pow (10.0, resDb / 20.0); }

inline BiquadCoefs makeCut (bool highPass, double sr, double f, double q)
{
    f = juce::jlimit (10.0, sr * 0.49, f);
    const double w0 = juce::MathConstants<double>::twoPi * f / sr;
    const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    BiquadCoefs c;
    if (highPass) { c.b0 = (1.0 + cw) * 0.5; c.b1 = -(1.0 + cw); }
    else          { c.b0 = (1.0 - cw) * 0.5; c.b1 =  (1.0 - cw); }
    c.b2 = c.b0;
    c.b0 /= a0; c.b1 /= a0; c.b2 /= a0;
    c.a1 = -2.0 * cw / a0;
    c.a2 = (1.0 - alpha) / a0;
    return c;
}

/** magnitude in dB of a biquad at frequency f (used by the GUI to draw the curve) */
inline float magnitudeDb (const BiquadCoefs& c, double sr, double f)
{
    const auto z  = std::polar (1.0, -juce::MathConstants<double>::twoPi * f / sr);
    const auto z2 = z * z;
    const auto h = (c.b0 + c.b1 * z + c.b2 * z2) / (1.0 + c.a1 * z + c.a2 * z2);
    return (float) (20.0 * std::log10 (std::abs (h) + 1.0e-12));
}

class CutFilters
{
public:
    void prepare (double sampleRate, int numChannels)
    {
        sr = sampleRate;
        numCh = juce::jlimit (1, kMaxChannels, numChannels);
        lcF.reset (sr, 0.03); hcF.reset (sr, 0.03);
        for (auto* s : { &lcR, &hcR, &lcMix, &hcMix }) s->reset (sr, 0.03);
        lcF.setCurrentAndTargetValue (target.lcFreq);
        hcF.setCurrentAndTargetValue (target.hcFreq);
        lcR.setCurrentAndTargetValue (target.lcRes);
        hcR.setCurrentAndTargetValue (target.hcRes);
        lcMix.setCurrentAndTargetValue (target.lcOn ? 1.0f : 0.0f);
        hcMix.setCurrentAndTargetValue (target.hcOn ? 1.0f : 0.0f);
        reset();
        updateCoefs();
    }

    void reset() { for (auto& z : state) z = {}; }

    void setSettings (const CutSettings& s)
    {
        target = s;
        lcF.setTargetValue (s.lcFreq); lcR.setTargetValue (s.lcRes);
        hcF.setTargetValue (s.hcFreq); hcR.setTargetValue (s.hcRes);
        lcMix.setTargetValue (s.lcOn ? 1.0f : 0.0f);
        hcMix.setTargetValue (s.hcOn ? 1.0f : 0.0f);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const bool idle = ! target.lcOn && ! target.hcOn && ! lcMix.isSmoothing() && ! hcMix.isSmoothing();
        if (idle) { reset(); return; }

        const int n  = buffer.getNumSamples();
        const int nc = juce::jmin (buffer.getNumChannels(), numCh);

        for (int start = 0; start < n; start += kChunk)
        {
            const int len = juce::jmin (kChunk, n - start);
            lcF.skip (len); hcF.skip (len); lcR.skip (len); hcR.skip (len);
            updateCoefs();

            for (int i = 0; i < len; ++i)
            {
                const float ml = lcMix.getNextValue(), mh = hcMix.getNextValue();
                for (int ch = 0; ch < nc; ++ch)
                {
                    float* d = buffer.getWritePointer (ch, start);
                    float x = d[i];
                    const float yl = run (lc, state[(size_t) ch][0], x);
                    x = x + ml * (yl - x);
                    const float yh = run (hc, state[(size_t) ch][1], x);
                    d[i] = x + mh * (yh - x);
                }
            }
        }
    }

private:
    static constexpr int kChunk = 32;
    struct Z { double z1 = 0, z2 = 0; };

    static inline float run (const BiquadCoefs& c, Z& z, float xin) noexcept
    {
        const double x = xin;
        const double y = c.b0 * x + z.z1;
        z.z1 = c.b1 * x - c.a1 * y + z.z2;
        z.z2 = c.b2 * x - c.a2 * y;
        return (float) y;
    }

    void updateCoefs()
    {
        lc = makeCut (true,  sr, lcF.getCurrentValue(), qFromResDb (lcR.getCurrentValue()));
        hc = makeCut (false, sr, hcF.getCurrentValue(), qFromResDb (hcR.getCurrentValue()));
    }

    double sr = 48000.0;
    int numCh = 2;
    CutSettings target;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> lcF { 100.0f }, hcF { 10000.0f };
    juce::SmoothedValue<float> lcR, hcR, lcMix, hcMix;
    BiquadCoefs lc, hc;
    std::array<std::array<Z, 2>, kMaxChannels> state {};
};
} // namespace dl
