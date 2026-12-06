#pragma once
// DeLarsen - "Quality" mode cleaner (STFT, 1024-point, 75 % overlap).
// Latency = 1024 samples (21.3 ms @ 48 kHz), reported to the host.
//   * noise / bleed : decision-directed Wiener filter with a
//                     minimum-statistics noise estimate per bin
//   * de-reverb     : late-reverberation spectral subtraction (Lebart model)
// Gains are computed on the channel average and applied to every channel.

#include "FeedbackSuppressor.h"

namespace dl
{
class SpectralCleaner
{
public:
    static constexpr int kOrder = 10;
    static constexpr int N      = 1 << kOrder;
    static constexpr int H      = N / 4;
    static constexpr int K      = N / 2 + 1;

    int getLatency() const noexcept { return N; }

    void prepare (double sampleRate, int numChannels)
    {
        sr    = sampleRate;
        numCh = juce::jlimit (1, kMaxChannels, numChannels);
        fft   = std::make_unique<juce::dsp::FFT> (kOrder);

        win.resize (N);
        for (int i = 0; i < N; ++i)
            win[(size_t) i] = std::sqrt (0.5f * (1.0f - std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N)));

        for (int ch = 0; ch < kMaxChannels; ++ch)
        {
            inBuf[(size_t) ch].assign (N, 0.0f);
            outBuf[(size_t) ch].assign (N, 0.0f);
            ready[(size_t) ch].assign (H, 0.0f);
            spec[(size_t) ch].assign (2 * N, 0.0f);
        }

        hopSec = (float) H / (float) sr;
        delayFrames = juce::jlimit (1, kHist - 1, (int) std::lround (0.05 / hopSec));
        noiseRise = std::pow (10.0f, 0.25f * hopSec);   // +2.5 dB/s

        reset();
    }

    void reset()
    {
        for (int ch = 0; ch < kMaxChannels; ++ch)
        {
            std::fill (inBuf[(size_t) ch].begin(),  inBuf[(size_t) ch].end(),  0.0f);
            std::fill (outBuf[(size_t) ch].begin(), outBuf[(size_t) ch].end(), 0.0f);
            std::fill (ready[(size_t) ch].begin(),  ready[(size_t) ch].end(),  0.0f);
        }
        P.fill (0.0f); Ps.fill (0.0f); noise.fill (0.0f); gPrev.fill (1.0f);
        gammaPrev.fill (1.0f); gRevSm.fill (1.0f);
        for (auto& h : hist) h.fill (0.0f);
        histPos = 0; pos = 0; frames = 0;
        reductionDb.store (0.0f);
    }

    void process (juce::AudioBuffer<float>& buffer, float clean01, float dereverb01)
    {
        clean = clean01; derev = dereverb01;
        const int n  = buffer.getNumSamples();
        const int nc = juce::jmin (buffer.getNumChannels(), numCh);

        for (int i = 0; i < n; ++i)
        {
            for (int ch = 0; ch < nc; ++ch)
            {
                auto* d = buffer.getWritePointer (ch);
                inBuf[(size_t) ch][(size_t) (N - H + pos)] = d[i];
                d[i] = ready[(size_t) ch][(size_t) pos];
            }
            if (++pos >= H)
            {
                pos = 0;
                processFrame (nc);
            }
        }
    }

    std::atomic<float> reductionDb { 0.0f };

private:
    static constexpr int kHist = 32;

    void processFrame (int nc)
    {
        // ---- analysis
        for (int ch = 0; ch < nc; ++ch)
        {
            auto& s = spec[(size_t) ch];
            for (int i = 0; i < N; ++i) s[(size_t) i] = inBuf[(size_t) ch][(size_t) i] * win[(size_t) i];
            std::fill (s.begin() + N, s.end(), 0.0f);
            fft->performRealOnlyForwardTransform (s.data());
        }

        const float invNc = 1.0f / (float) nc;
        for (int k = 0; k < K; ++k)
        {
            float re = 0, im = 0;
            for (int ch = 0; ch < nc; ++ch) { re += spec[(size_t) ch][(size_t) (2 * k)]; im += spec[(size_t) ch][(size_t) (2 * k + 1)]; }
            re *= invNc; im *= invNc;
            P[(size_t) k] = re * re + im * im + 1.0e-12f;
        }

        computeGains();

        // ---- synthesis
        for (int ch = 0; ch < nc; ++ch)
        {
            auto& s = spec[(size_t) ch];
            for (int k = 0; k < K; ++k)
            {
                s[(size_t) (2 * k)]     *= G[(size_t) k];
                s[(size_t) (2 * k + 1)] *= G[(size_t) k];
                if (k > 0 && k < N / 2)
                {
                    s[(size_t) (2 * (N - k))]     *= G[(size_t) k];
                    s[(size_t) (2 * (N - k) + 1)] *= G[(size_t) k];
                }
            }
            fft->performRealOnlyInverseTransform (s.data());

            auto& o = outBuf[(size_t) ch];
            for (int i = 0; i < N; ++i) o[(size_t) i] += s[(size_t) i] * win[(size_t) i] * 0.5f;

            auto& r = ready[(size_t) ch];
            std::copy (o.begin(), o.begin() + H, r.begin());
            std::move (o.begin() + H, o.end(), o.begin());
            std::fill (o.end() - H, o.end(), 0.0f);

            auto& in = inBuf[(size_t) ch];
            std::move (in.begin() + H, in.end(), in.begin());
        }
        ++frames;
    }

    void computeGains() noexcept
    {
        const bool doN = clean > 0.001f;
        const bool doR = derev > 0.001f;

        // history for the reverb model
        hist[(size_t) histPos] = P;
        const auto& Pd = hist[(size_t) ((histPos - delayFrames + kHist) % kHist)];
        histPos = (histPos + 1) % kHist;

        const float gMinN  = dbToGain (-30.0f * clean);
        const float gMinR  = dbToGain (-25.0f * derev);
        const float over   = 1.0f + 2.0f * clean;
        const float T60    = 0.8f;
        const float decay  = std::exp (-13.8f * (float) delayFrames * hopSec / T60);
        const float rScale = 1.6f * derev * decay;

        float gSum = 0.0f;
        for (int k = 0; k < K; ++k)
        {
            const float p = P[(size_t) k];
            auto& ps = Ps[(size_t) k];
            ps = frames == 0 ? p : 0.7f * ps + 0.3f * p;

            auto& nz = noise[(size_t) k];
            if (frames == 0 || ps < nz) nz = ps;
            else                        nz *= noiseRise;

            float g = 1.0f;
            if (doN)
            {
                const float gamma = p / (over * nz + 1.0e-12f);
                const float xi = 0.96f * gPrev[(size_t) k] * gPrev[(size_t) k] * gammaPrev[(size_t) k]
                               + 0.04f * std::max (gamma - 1.0f, 0.0f);
                const float gw = xi / (1.0f + xi);
                gammaPrev[(size_t) k] = gamma;
                gPrev[(size_t) k] = gw;
                g = std::max (gMinN, gw);
            }
            if (doR)
            {
                const float r  = rScale * Pd[(size_t) k];
                float gr = std::max (gMinR, 1.0f - r / p);
                auto& sm = gRevSm[(size_t) k];
                sm = gr < sm ? gr : 0.6f * sm + 0.4f * gr;
                g *= sm;
            }
            Graw[(size_t) k] = g;
        }

        // light frequency smoothing to reduce musical noise
        for (int k = 0; k < K; ++k)
        {
            const float a = Graw[(size_t) std::max (0, k - 1)];
            const float b = Graw[(size_t) k];
            const float c = Graw[(size_t) std::min (K - 1, k + 1)];
            G[(size_t) k] = std::max (0.01f, 0.25f * a + 0.5f * b + 0.25f * c);
            gSum += G[(size_t) k];
        }
        reductionDb.store (juce::Decibels::gainToDecibels (gSum / (float) K, -60.0f));
    }

    double sr = 48000.0;
    int numCh = 2, pos = 0, histPos = 0, delayFrames = 4;
    long frames = 0;
    float clean = 0, derev = 0, hopSec = 0.005f, noiseRise = 1.0f;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> win;
    std::array<std::vector<float>, kMaxChannels> inBuf, outBuf, ready, spec;
    std::array<float, K> P {}, Ps {}, noise {}, gPrev {}, gammaPrev {}, gRevSm {}, Graw {}, G {};
    std::array<std::array<float, K>, kHist> hist {};
};
} // namespace dl
