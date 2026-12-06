#pragma once
// DeLarsen - zero-latency cleaner ("Live" mode).
//
// 8-band Linkwitz-Riley crossover (phase-compensated so that the bands sum
// back to an all-pass response, i.e. no comb filtering and 0 samples latency).
// In every band:
//   * noise / bleed : downward expander below an adaptive noise floor
//                     (minimum-statistics style tracker)
//   * de-reverb     : tail expander relative to a slowly decaying peak hold,
//                     which shortens room decay after each transient/syllable
// Gains are linked across channels.

#include "FeedbackSuppressor.h"

namespace dl
{
class LiveCleaner
{
public:
    static constexpr int NB = 8;

    void prepare (double sampleRate, int maxBlock, int numChannels)
    {
        sr    = sampleRate;
        numCh = juce::jlimit (1, kMaxChannels, numChannels);

        const float fx[NB - 1] = { 120.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f };
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, maxBlock), (juce::uint32) numCh };

        for (int i = 0; i < NB - 1; ++i)
        {
            const float f = std::min (fx[i], (float) sr * 0.42f);
            xo[(size_t) i].setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
            xo[(size_t) i].setCutoffFrequency (f);
            xo[(size_t) i].prepare (spec);
        }

        for (int b = 0; b < NB; ++b)
        {
            ap[(size_t) b].clear();
            for (int j = b + 1; j < NB - 1; ++j)
            {
                juce::dsp::LinkwitzRileyFilter<float> f;
                f.setType (juce::dsp::LinkwitzRileyFilterType::allpass);
                f.setCutoffFrequency (std::min (fx[j], (float) sr * 0.42f));
                f.prepare (spec);
                ap[(size_t) b].push_back (f);
            }
        }

        const auto coef = [this] (double ms) { return (float) (1.0 - std::exp (-1.0 / (sr * ms * 0.001))); };
        envAtk  = coef (3.0);
        envRel  = coef (40.0);
        gOpen   = coef (2.0);
        gClose  = coef (45.0);

        const double dt = (double) kCtl / sr;
        floorRise = (float) std::pow (10.0, 0.25 * dt);    // +2.5 dB/s (power)
        peakFall  = (float) std::pow (10.0, -1.2 * dt);    // -12 dB/s  (power)

        reset();
    }

    void reset()
    {
        for (auto& f : xo) f.reset();
        for (auto& v : ap) for (auto& f : v) f.reset();
        env.fill (1.0e-9f);
        floorP.fill (1.0e-7f);
        peak.fill (1.0e-9f);
        gain.fill (1.0f);
        target.fill (1.0f);
        ctl = 0;
        wasActive = false;
        reductionDb.store (0.0f);
    }

    /** clean01 = noise/bleed reduction, dereverb01 = tail reduction */
    void process (juce::AudioBuffer<float>& buffer, float clean01, float dereverb01)
    {
        const bool active = clean01 > 0.001f || dereverb01 > 0.001f;
        if (! active)
        {
            if (wasActive) reset();
            return;
        }
        wasActive = true;

        const int n  = buffer.getNumSamples();
        const int nc = juce::jmin (buffer.getNumChannels(), numCh);
        const float invNc = 1.0f / (float) nc;

        std::array<float*, kMaxChannels> d {};
        for (int ch = 0; ch < nc; ++ch) d[(size_t) ch] = buffer.getWritePointer (ch);

        float bands[kMaxChannels][NB];
        float grAcc = 0.0f; int grCount = 0;

        for (int i = 0; i < n; ++i)
        {
            for (int ch = 0; ch < nc; ++ch)
            {
                float rest = d[(size_t) ch][i];
                for (int b = 0; b < NB - 1; ++b)
                {
                    float lo, hi;
                    xo[(size_t) b].processSample (ch, rest, lo, hi);
                    bands[ch][b] = lo;
                    rest = hi;
                }
                bands[ch][NB - 1] = rest;

                for (int b = 0; b < NB - 1; ++b)
                    for (auto& f : ap[(size_t) b])
                        bands[ch][b] = f.processSample (ch, bands[ch][b]);
            }

            for (int b = 0; b < NB; ++b)
            {
                float p = 0.0f;
                for (int ch = 0; ch < nc; ++ch) p += bands[ch][b] * bands[ch][b];
                p *= invNc;
                auto& e = env[(size_t) b];
                e += (p - e) * (p > e ? envAtk : envRel);
            }

            if (++ctl >= kCtl)
            {
                ctl = 0;
                updateTargets (clean01, dereverb01);
                float g = 0.0f;
                for (auto t : target) g += t;
                grAcc += juce::Decibels::gainToDecibels (g / NB, -60.0f);
                ++grCount;
            }

            for (int b = 0; b < NB; ++b)
            {
                auto& g = gain[(size_t) b];
                const float t = target[(size_t) b];
                g += (t - g) * (t > g ? gOpen : gClose);
            }

            for (int ch = 0; ch < nc; ++ch)
            {
                float y = 0.0f;
                for (int b = 0; b < NB; ++b) y += bands[ch][b] * gain[(size_t) b];
                d[(size_t) ch][i] = y;
            }
        }

        if (grCount > 0) reductionDb.store (grAcc / (float) grCount);
    }

    std::atomic<float> reductionDb { 0.0f };

private:
    static constexpr int kCtl = 16;

    void updateTargets (float clean, float derev) noexcept
    {
        const float minN = dbToGain (-30.0f * clean);
        const float minR = dbToGain (-20.0f * derev);
        const float expN = 0.25f + 0.5f * clean;
        const float expR = 0.3f * derev;
        constexpr float marginP = 10.0f;            // +10 dB above the floor = fully open
        constexpr float floorCap = 1.0e-3f;         // noise floor never above -30 dBFS

        for (int b = 0; b < NB; ++b)
        {
            const float e = env[(size_t) b];
            auto& fl = floorP[(size_t) b];
            if (e < fl) fl += (e - fl) * 0.3f;
            else        fl *= floorRise;
            fl = juce::jlimit (1.0e-11f, floorCap, fl);

            auto& pk = peak[(size_t) b];
            pk = std::max (e, pk * peakFall);

            float g = 1.0f;
            if (clean > 0.001f)
            {
                const float thr = fl * marginP;
                if (e < thr) g *= std::max (minN, std::pow (e / thr, expN));
            }
            if (derev > 0.001f)
            {
                const float ref = pk * 0.5f;
                if (e < ref) g *= std::max (minR, std::pow (e / ref, expR));
            }
            target[(size_t) b] = std::max (g, 0.01f);
        }
    }

    double sr = 48000.0;
    int numCh = 2, ctl = 0;
    bool wasActive = false;
    std::array<juce::dsp::LinkwitzRileyFilter<float>, NB - 1> xo;
    std::array<std::vector<juce::dsp::LinkwitzRileyFilter<float>>, NB> ap;
    std::array<float, NB> env {}, floorP {}, peak {}, gain {}, target {};
    float envAtk = 0, envRel = 0, gOpen = 0, gClose = 0, floorRise = 1, peakFall = 1;
};
} // namespace dl
