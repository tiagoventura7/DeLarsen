// Offline tests for the DeLarsen DSP.
//   1. Acoustic feedback loop simulation (mic -> processor -> PA -> room -> mic)
//   2. False positives on speech-like and musical material without a loop
//   3. Transparency: Live crossover sums flat, Quality STFT reconstructs perfectly
#include <juce_dsp/juce_dsp.h>
#include "DSP/FeedbackSuppressor.h"
#include "DSP/LiveCleaner.h"
#include "DSP/SpectralCleaner.h"
#include "DSP/CutFilters.h"
#include <cstdio>
#include <random>

static constexpr double FS = 48000.0;
static constexpr int    BS = 64;

struct Resonator   // RBJ band-pass (0 dB peak) scaled by gain
{
    float b0, b2, a1, a2, g, z1 = 0, z2 = 0;
    Resonator (double f, double q, float gain) : g (gain)
    {
        const double w = juce::MathConstants<double>::twoPi * f / FS, al = std::sin (w) / (2 * q), a0 = 1 + al;
        b0 = (float) (al / a0); b2 = (float) (-al / a0); a1 = (float) (-2 * std::cos (w) / a0); a2 = (float) ((1 - al) / a0);
    }
    float process (float x) { const float y = b0 * x + z1; z1 = -a1 * y + z2; z2 = b2 * x - a2 * y; return y * g; }
};

struct SpeechSource
{
    std::mt19937 rng { 1234 };
    std::normal_distribution<float> nd { 0.0f, 1.0f };
    double phase = 0.0; long n = 0;
    Resonator f1 { 700, 6, 1.0f }, f2 { 1200, 8, 0.6f }, f3 { 2600, 10, 0.3f };
    float next()
    {
        const double t = n++ / FS;
        const double f0 = 140.0 + 40.0 * std::sin (t * 2.1) + 15.0 * std::sin (t * 7.3);
        phase += f0 / FS;
        float pulse = 0.0f;
        if (phase >= 1.0) { phase -= 1.0; pulse = 1.0f; }
        const double syl = std::fmod (t, 0.45);
        const float env = syl < 0.28 ? (float) std::sin (juce::MathConstants<double>::pi * syl / 0.28) : 0.0f;
        const float voiced = (f1.process (pulse) + f2.process (pulse) + f3.process (pulse)) * 3.0f * env;
        return voiced * 4.0f + nd (rng) * 0.0005f;
    }
};

static double rms (const std::vector<float>& v, size_t a, size_t b)
{
    double s = 0; for (size_t i = a; i < b; ++i) s += (double) v[i] * v[i];
    return std::sqrt (s / (double) (b - a));
}
static double db (double x) { return 20.0 * std::log10 (x + 1e-12); }

//------------------------------------------------------------------------------
static void feedbackLoop (bool usePlugin, int mode, bool closeModes = false, float width = 0.1f)
{
    const int seconds = 40, total = (int) FS * seconds, D = 480;   // 10 ms PA->mic
    dl::FeedbackSuppressor fb; fb.prepare (FS, 1); fb.setParameters (usePlugin ? 1.0f : 0.0f, 0.5f, false, width);
    dl::LiveCleaner lc;       lc.prepare (FS, BS, 1);
    dl::SpectralCleaner sc;   sc.prepare (FS, 1);

    // room: two strong modes above unity loop gain + broadband reflection
    Resonator m1 { closeModes ? 1000.0 : 1250.0, 25.0, 1.35f },
              m2 { closeModes ? 1075.0 : 2730.0, 30.0, closeModes ? 1.3f : 1.2f },
              m3 { closeModes ?  930.0 :  410.0, 25.0, closeModes ? 1.3f : 1.1f };
    SpeechSource src;
    std::vector<float> out ((size_t) total, 0.0f), dry ((size_t) total, 0.0f);
    juce::AudioBuffer<float> buf (1, BS);

    for (int start = 0; start < total; start += BS)
    {
        for (int i = 0; i < BS; ++i)
        {
            const int n = start + i;
            const float s = src.next();
            dry[(size_t) n] = s;
            float fbk = 0.0f;
            if (n >= D)
            {
                const float y = out[(size_t) (n - D)];
                fbk = m1.process (y) + m2.process (y) + m3.process (y) + 0.15f * y;
            }
            buf.setSample (0, i, s + fbk);
        }
        if (usePlugin)
        {
            fb.captureInput (buf);
            fb.process (buf, true);
            if (! closeModes)   // close-modes test isolates the anti-feedback stage
            {
                if (mode == 0) lc.process (buf, 0.3f, 0.15f);
                else           sc.process (buf, 0.3f, 0.15f);
            }
        }
        for (int i = 0; i < BS; ++i)
            out[(size_t) (start + i)] = 4.0f * std::tanh (buf.getSample (0, i) / 4.0f);   // amp clipping
    }

    const size_t a = (size_t) (FS * 15), b = (size_t) total;
    std::printf ("  per-second output RMS: ");
    for (int sec = 0; sec < seconds; ++sec) std::printf ("%4.0f", db (rms (out, (size_t) (sec * FS), (size_t) ((sec + 1) * FS))));
    std::printf ("\n");
    if (closeModes) std::printf ("  [close modes 930/1000/1075 Hz, width 1/%d oct]\n", juce::roundToInt (1.0f / width));
    std::printf ("  %-28s output RMS (15-20 s): %7.1f dBFS   dry speech: %6.1f dBFS   notches: %d\n",
                 usePlugin ? (mode == 0 ? "with DeLarsen (Live)" : "with DeLarsen (Quality)") : "without processing",
                 db (rms (out, a, b)), db (rms (dry, a, b)), fb.getActiveNotchCount());
    if (usePlugin) std::printf ("      routing warning: %s (expected: no)\n", fb.routingWarning.load() ? "YES" : "no");
    if (usePlugin)
        for (int i = 0; i < dl::kMaxNotches; ++i)
            if (fb.notchFreq[(size_t) i].load() > 0)
                std::printf ("      notch %7.1f Hz  %6.1f dB\n", fb.notchFreq[(size_t) i].load(), fb.notchDepth[(size_t) i].load());
}

//------------------------------------------------------------------------------
static void falsePositives()
{
    for (int kind = 0; kind < 3; ++kind)
    {
        dl::FeedbackSuppressor fb; fb.prepare (FS, 1); fb.setParameters (1.0f, 0.5f, true);
        SpeechSource src;
        juce::AudioBuffer<float> buf (1, BS);
        double ph = 0;
        int placed = 0, lastEv = 0;
        for (int start = 0; start < (int) FS * 20; start += BS)
        {
            for (int i = 0; i < BS; ++i)
            {
                const double t = (start + i) / FS;
                float v = 0.0f;
                if (kind == 0) v = src.next();
                else
                {
                    // sustained notes with harmonics (kind 1: sawtooth-ish; kind 2: flute-like, 2 partials)
                    const double notes[] = { 220.0, 261.6, 329.6, 392.0, 440.0 };
                    const double f = notes[(int) (t / 2.0) % 5];
                    ph += f / FS; if (ph > 1) ph -= 1;
                    if (kind == 1) for (int h = 1; h <= 10; ++h) v += (float) (std::sin (juce::MathConstants<double>::twoPi * ph * h) / h);
                    else v = (float) (std::sin (juce::MathConstants<double>::twoPi * ph) + 0.3 * std::sin (juce::MathConstants<double>::twoPi * ph * 2));
                    v *= 0.2f;
                }
                buf.setSample (0, i, v);
            }
            fb.process (buf, true);
            const int ev = fb.eventCounter.load();
            placed += ev - lastEv; lastEv = ev;
        }
        const char* names[] = { "speech-like voice", "sustained sawtooth notes", "sustained pure-ish notes" };
        std::printf ("  %-28s notch events in 20 s: %d\n", names[kind], placed);
    }
}

//------------------------------------------------------------------------------
static void transparency()
{
    // Live: impulse response magnitude must be flat (crossovers sum to all-pass)
    {
        dl::LiveCleaner lc; lc.prepare (FS, 4096, 1);
        const int N = 8192;
        juce::AudioBuffer<float> b (1, N); b.clear(); b.setSample (0, 0, 1.0f);
        // tiny amounts (> 0 so the band split runs) with a pre-roll of loud noise so gains are open
        lc.process (b, 0.0011f, 0.0f);
        juce::dsp::FFT fft (13);
        std::vector<float> d (2 * N, 0.0f);
        for (int i = 0; i < N; ++i) d[(size_t) i] = b.getSample (0, i);
        fft.performFrequencyOnlyForwardTransform (d.data(), true);
        float mn = 1e9f, mx = -1e9f;
        for (int k = 20; k < N / 2 - 20; ++k) { const float v = 20.0f * std::log10 (d[(size_t) k] + 1e-12f); mn = std::min (mn, v); mx = std::max (mx, v); }
        std::printf ("  Live crossover magnitude ripple (gains ~ open): %.2f dB .. %.2f dB\n", mn, mx);
    }
    // Quality: with clean = dereverb = 0 output must equal input delayed by N
    {
        dl::SpectralCleaner sc; sc.prepare (FS, 1);
        const int L = 48000;
        std::vector<float> x ((size_t) L);
        std::mt19937 r (7); std::uniform_real_distribution<float> u (-0.5f, 0.5f);
        for (auto& v : x) v = u (r);
        juce::AudioBuffer<float> b (1, BS);
        std::vector<float> y ((size_t) L);
        for (int s = 0; s < L; s += BS)
        {
            for (int i = 0; i < BS; ++i) b.setSample (0, i, x[(size_t) (s + i)]);
            sc.process (b, 0.0f, 0.0f);
            for (int i = 0; i < BS; ++i) y[(size_t) (s + i)] = b.getSample (0, i);
        }
        const int lat = sc.getLatency();
        double err = 0, sig = 0;
        for (int i = lat + 2048; i < L; ++i) { const double e = y[(size_t) i] - x[(size_t) (i - lat)]; err += e * e; sig += (double) x[(size_t) (i - lat)] * x[(size_t) (i - lat)]; }
        std::printf ("  Quality STFT reconstruction error: %.1f dB (latency %d samples)\n", 10 * std::log10 (err / sig + 1e-30), lat);
    }
}

// The howl comes from a loop that does NOT go through the processor (mic also
// sent straight to the PA): the input keeps howling whatever we output.
static void externalLoop (float speech)
{
    dl::FeedbackSuppressor fb; fb.prepare (FS, 1); fb.setParameters (1.0f, 0.5f, false, 1.0f / 3.0f);
    SpeechSource src;
    juce::AudioBuffer<float> buf (1, BS);
    double firstWarn = -1;
    for (int start = 0; start < (int) FS * 12; start += BS)
    {
        for (int i = 0; i < BS; ++i)
        {
            const double t = (start + i) / FS;
            buf.setSample (0, i, src.next() * speech + 0.15f * (float) std::sin (juce::MathConstants<double>::twoPi * 4305.0 * t)
                                                  + 0.10f * (float) std::sin (juce::MathConstants<double>::twoPi * 5100.0 * t));
        }
        fb.captureInput (buf);
        fb.process (buf, true);
        if (firstWarn < 0 && fb.routingWarning.load()) firstWarn = start / FS;
    }
    float deepest = 0.0f;
    for (int k = 0; k < dl::kMaxNotches; ++k)
        if (fb.notchFreq[(size_t) k].load() > 0) deepest = std::min (deepest, fb.notchDepth[(size_t) k].load());
    std::printf ("  %-12s external howl 4305 + 5100 Hz: notches %d (deepest %.0f dB), routing warning after %.1f s (freq %.0f Hz)\n",
                 speech > 0 ? "with voice," : "howl only,", fb.getActiveNotchCount(), deepest, firstWarn, fb.routingFreq.load());
}

static void cutFilters()
{
    // measure the processed response with sine bursts
    auto measure = [] (dl::CutSettings cs, double f)
    {
        dl::CutFilters cf; cf.setSettings (cs); cf.prepare (FS, 1);
        const int L = 48000;
        juce::AudioBuffer<float> b (1, L);
        for (int i = 0; i < L; ++i) b.setSample (0, i, (float) std::sin (juce::MathConstants<double>::twoPi * f * i / FS));
        cf.process (b);
        double e = 0; for (int i = L / 2; i < L; ++i) e += (double) b.getSample (0, i) * b.getSample (0, i);
        return 10.0 * std::log10 (e / (L / 2) / 0.5);
    };
    dl::CutSettings lc; lc.lcOn = true; lc.lcFreq = 100;
    dl::CutSettings hc; hc.hcOn = true; hc.hcFreq = 10000;
    dl::CutSettings lcRes = lc; lcRes.lcRes = 6.0f;
    std::printf ("  Low Cut 100 Hz, Q 0:   50 Hz %6.1f dB | 100 Hz %6.1f dB | 1 kHz %6.1f dB\n", measure (lc, 50), measure (lc, 100), measure (lc, 1000));
    std::printf ("  Low Cut 100 Hz, Q +6:  100 Hz %6.1f dB (resonance)\n", measure (lcRes, 100));
    std::printf ("  High Cut 10 kHz, Q 0:  1 kHz %6.1f dB | 10 kHz %6.1f dB | 20 kHz %6.1f dB\n", measure (hc, 1000), measure (hc, 10000), measure (hc, 20000));
}

int main()
{
    std::printf ("\n== 1. Feedback loop (room modes at 410 / 1250 / 2730 Hz above unity gain)\n");
    feedbackLoop (false, 0);
    feedbackLoop (true, 0);
    feedbackLoop (true, 1);
    std::printf ("\n== 1b. Feedback at modes close to each other\n");
    feedbackLoop (false, 0, true);
    feedbackLoop (true, 0, true, 1.0f / 3.0f);
    feedbackLoop (true, 0, true, 0.1f);
    feedbackLoop (true, 0, true, 1.0f / 24.0f);
    std::printf ("\n== 2. False positives (no feedback loop, hold on)\n");
    falsePositives();
    std::printf ("\n== 3. Transparency\n");
    transparency();
    std::printf ("\n== 5. Feedback loop outside DeLarsen (routing warning)\n");
    externalLoop (0.3f);
    externalLoop (0.0f);
    std::printf ("\n== 4. Low Cut / High Cut\n");
    cutFilters();
    std::printf ("\n");
    return 0;
}
