#pragma once
// DeLarsen - adaptive feedback (Larsen) suppressor.
//
// Signal path is zero-latency: a bank of narrow peaking IIR filters (notches).
// A side analysis (FFT of the post-notch signal) looks for spectral peaks that
// behave like acoustic feedback:
//   * narrow   (peak-to-neighbour ratio, PNPR)
//   * dominant (peak-to-average ratio, PAPR)
//   * persistent at the same frequency for several frames
//   * growing in level, or ringing steadily without harmonics (PHPR)
// When a peak qualifies, a notch is placed (or an existing notch deepened).
// Notches that are no longer needed are released slowly unless "hold" is on.

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include <algorithm>

namespace dl
{
constexpr int kMaxChannels   = 8;
constexpr int kMaxNotches    = 24;
constexpr int kDisplayPoints = 256;

inline float dbToGain (float db) noexcept     { return std::pow (10.0f, db * 0.05f); }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }

//==============================================================================
struct PeakingBiquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    std::array<float, kMaxChannels> z1 {}, z2 {};

    void setPeaking (double sr, double f, double q, double gainDb) noexcept
    {
        const double A     = std::pow (10.0, gainDb / 40.0);
        const double w0    = juce::MathConstants<double>::twoPi * f / sr;
        const double cw    = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * q);
        const double a0    = 1.0 + alpha / A;
        b0 = (float) ((1.0 + alpha * A) / a0);
        b1 = (float) ((-2.0 * cw) / a0);
        b2 = (float) ((1.0 - alpha * A) / a0);
        a1 = b1;
        a2 = (float) ((1.0 - alpha / A) / a0);
    }

    inline float process (int ch, float x) noexcept
    {
        const float y = b0 * x + z1[(size_t) ch];
        z1[(size_t) ch] = b1 * x - a1 * y + z2[(size_t) ch];
        z2[(size_t) ch] = b2 * x - a2 * y;
        return y;
    }

    void reset() noexcept { z1.fill (0.0f); z2.fill (0.0f); }
};

//==============================================================================
class FeedbackSuppressor
{
public:
    FeedbackSuppressor()
    {
        for (auto& d : display)    d.store (-120.0f);
        for (auto& d : displayIn)  d.store (-120.0f);
        for (auto& f : notchFreq)  f.store (0.0f);
        for (auto& g : notchDepth) g.store (0.0f);
        for (auto& b : notchManual) b.store (false);
        for (auto& m : moveRequest)   m.store (0.0f);
        for (auto& r : removeRequest) r.store (false);
    }

    void prepare (double sampleRate, int numChannels)
    {
        sr     = sampleRate;
        numCh  = juce::jlimit (1, kMaxChannels, numChannels);
        fftOrder = sampleRate > 64000.0 ? 13 : 12;           // ~11.7 Hz bins at 48 kHz
        fftSize  = 1 << fftOrder;
        hop      = fftSize / 8;
        fft      = std::make_unique<juce::dsp::FFT> (fftOrder);

        ring.assign ((size_t) fftSize, 0.0f);
        ringIn.assign ((size_t) fftSize, 0.0f);
        magInDb.assign ((size_t) fftSize / 2 + 1, -200.0f);
        ringInPos = 0;
        warnTime = 0.0; clearTime = 0.0;
        routingWarning.store (false);
        fftBuf.assign ((size_t) fftSize * 2, 0.0f);
        magDb.assign ((size_t) fftSize / 2 + 1, -200.0f);
        peaks.clear();
        peaks.reserve ((size_t) fftSize / 2);
        medianBuf.reserve ((size_t) fftSize / 2 + 1);
        window.resize ((size_t) fftSize);
        for (int i = 0; i < fftSize; ++i)
            window[(size_t) i] = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) fftSize));

        ringPos = 0; hopCount = 0; timeSec = 0.0;
        clearNotches();
        for (auto& t : tracks) t = Track();
    }

    /** strength 0..1 (0 = off), sensitivity 0..1, hold = never release notches,
        widthOctaves = bandwidth covered by each notch (also the area inside which a
        new detection deepens an existing notch instead of creating a new one) */
    void setParameters (float strength01, float sensitivity01, bool holdNotches, float widthOctaves = 0.1f) noexcept
    {
        strength    = juce::jlimit (0.0f, 1.0f, strength01);
        sensitivity = juce::jlimit (0.0f, 1.0f, sensitivity01);
        hold        = holdNotches;
        widthOct    = juce::jlimit (kMinWidthOct, kMaxWidthOct, widthOctaves);
        // Q of a peaking filter for a bandwidth of N octaves
        const double p = std::pow (2.0, (double) widthOct);
        notchQ = std::sqrt (p) / (p - 1.0);
    }

    float getWidthOctaves() const noexcept { return widthOct; }

    void requestReset() noexcept { resetRequested.store (true); }

    /** GUI: move notch i to a new frequency (it becomes a manual notch that is never released) */
    void requestMove (int i, float freq) noexcept
    {
        if (juce::isPositiveAndBelow (i, kMaxNotches)) moveRequest[(size_t) i].store (freq);
    }

    /** GUI: delete notch i */
    void requestRemove (int i) noexcept
    {
        if (juce::isPositiveAndBelow (i, kMaxNotches)) removeRequest[(size_t) i].store (true);
    }

    static constexpr float kMinWidthOct = 1.0f / 40.0f;
    static constexpr float kMaxWidthOct = 1.0f / 3.0f;

    /** Processes the buffer in place (notches) and analyses the result. */
    void process (juce::AudioBuffer<float>& buffer, bool applyFilters = true)
    {
        if (resetRequested.exchange (false))
            clearNotches();
        filtersOn = applyFilters;
        applyGuiRequests();

        const int n  = buffer.getNumSamples();
        const int nc = juce::jmin (buffer.getNumChannels(), numCh);
        if (nc <= 0) return;

        for (int start = 0; start < n; start += kChunk)
        {
            const int len = juce::jmin (kChunk, n - start);

            if (applyFilters)
            {
                updateNotchCoefficients (len);

                for (auto& nt : notches)
                {
                    if (! nt.running) continue;
                    for (int ch = 0; ch < nc; ++ch)
                    {
                        auto* d = buffer.getWritePointer (ch, start);
                        for (int i = 0; i < len; ++i)
                            d[i] = nt.filt.process (ch, d[i]);
                    }
                }
            }

            // feed the analyser with the (post-notch) mono sum
            const float inv = 1.0f / (float) nc;
            for (int i = 0; i < len; ++i)
            {
                float m = 0.0f;
                for (int ch = 0; ch < nc; ++ch)
                    m += buffer.getReadPointer (ch)[start + i];
                ring[(size_t) ringPos] = m * inv;
                ringPos = (ringPos + 1) & (fftSize - 1);

                if (++hopCount >= hop)
                {
                    hopCount = 0;
                    analyse();
                }
            }

            timeSec += (double) len / sr;
        }
    }

    /** Call with the unprocessed input before process(): used for the input
        spectrum and to detect feedback that does not go through this processor. */
    void captureInput (const juce::AudioBuffer<float>& buffer)
    {
        const int nc = juce::jmin (buffer.getNumChannels(), numCh);
        if (nc <= 0 || ringIn.empty()) return;
        const float inv = 1.0f / (float) nc;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float m = 0.0f;
            for (int ch = 0; ch < nc; ++ch) m += buffer.getReadPointer (ch)[i];
            ringIn[(size_t) ringInPos] = m * inv;
            ringInPos = (ringInPos + 1) & (fftSize - 1);
        }
        hasInput = true;
    }

    int getActiveNotchCount() const noexcept
    {
        int c = 0;
        for (auto& f : notchFreq) if (f.load() > 0.0f) ++c;
        return c;
    }

    // ---- data published for the GUI (lock-free, read on the message thread)
    std::array<std::atomic<float>, kDisplayPoints> display;   // dBFS, log-spaced 20 Hz..20 kHz (after notches)
    std::array<std::atomic<float>, kDisplayPoints> displayIn; // same, unprocessed input
    std::atomic<bool>  routingWarning { false };              // feedback persists at the input but not at the output
    std::atomic<float> routingFreq    { 0.0f };
    std::array<std::atomic<float>, kMaxNotches> notchFreq;    // 0 = unused
    std::array<std::atomic<float>, kMaxNotches> notchDepth;   // dB (negative)
    std::array<std::atomic<bool>,  kMaxNotches> notchManual;  // moved by the user
    std::atomic<float> lastEventFreq { 0.0f };
    std::atomic<int>   eventCounter  { 0 };

    static float displayFreq (int i) noexcept
    {
        return 20.0f * std::pow (1000.0f, (float) i / (float) (kDisplayPoints - 1));
    }

private:
    static constexpr int   kChunk = 32;

    struct Notch
    {
        bool   active = false;   // owned by the detector
        bool   running = false;  // filter currently in the signal path
        double freq = 1000.0, appliedFreq = 0.0;
        float  targetDb = 0.0f, currentDb = 0.0f, appliedDb = 100.0f;
        double lastHit = 0.0;
        double holdSec = 12.0;   // grows each time the same feedback comes back
        double appliedQ = 0.0;
        bool   manual = false;   // placed/moved by the user: never released
        PeakingBiquad filt;
    };

    struct Track
    {
        bool  used = false;
        int   bin = 0, count = 0, missed = 0, harmonicFrames = 0;
        float minDb = 0.0f, lastDb = 0.0f, freq = 0.0f;
    };

    struct Peak { int k; float db; float pnpr; };

    //--------------------------------------------------------------------------
    void clearNotches()
    {
        for (auto& nt : notches) { nt = Notch(); }
        for (int i = 0; i < kMaxNotches; ++i) { notchFreq[(size_t) i].store (0.0f); notchDepth[(size_t) i].store (0.0f); notchManual[(size_t) i].store (false); }
    }

    void applyGuiRequests() noexcept
    {
        const float maxD = maxDepthDb();
        for (int i = 0; i < kMaxNotches; ++i)
        {
            auto& nt = notches[(size_t) i];
            if (removeRequest[(size_t) i].exchange (false))
            {
                nt.active = false;
                nt.manual = false;
                nt.targetDb = 0.0f;           // fades out smoothly
                moveRequest[(size_t) i].store (0.0f);
                continue;
            }
            const float f = moveRequest[(size_t) i].exchange (0.0f);
            if (f > 0.0f && (nt.active || nt.running))
            {
                nt.freq   = juce::jlimit (20.0, sr * 0.45, (double) f);
                nt.active = true;
                nt.manual = true;
                if (nt.targetDb > -3.0f) nt.targetDb = std::max (maxD, -9.0f);
                nt.lastHit = timeSec;
            }
        }
    }

    float maxDepthDb() const noexcept { return -(6.0f + 30.0f * strength); }

    void updateNotchCoefficients (int len) noexcept
    {
        const float step = 2.0f * (float) len / (float) kChunk;  // up to 2 dB per 32 samples
        for (auto& nt : notches)
        {
            if (! nt.active && ! nt.running) continue;

            const float diff = nt.targetDb - nt.currentDb;
            nt.currentDb += juce::jlimit (-step, step, diff);

            if (! nt.active && nt.currentDb > -0.05f)
            {
                nt.running = false; nt.currentDb = 0.0f; nt.filt.reset();
                continue;
            }

            nt.running = true;
            if (std::abs (nt.currentDb - nt.appliedDb) > 0.02f || std::abs (nt.freq - nt.appliedFreq) > 0.01
                || std::abs (notchQ - nt.appliedQ) > 1.0e-4)
            {
                nt.filt.setPeaking (sr, nt.freq, notchQ, nt.currentDb);
                nt.appliedDb = nt.currentDb;
                nt.appliedFreq = nt.freq;
                nt.appliedQ = notchQ;
            }
        }
    }

    //--------------------------------------------------------------------------
    void analyse()
    {
        const int N = fftSize;
        for (int i = 0; i < N; ++i)
            fftBuf[(size_t) i] = ring[(size_t) ((ringPos + i) & (N - 1))] * window[(size_t) i];
        std::fill (fftBuf.begin() + N, fftBuf.end(), 0.0f);
        fft->performFrequencyOnlyForwardTransform (fftBuf.data(), true);

        const float norm = 4.0f / (float) N;   // full-scale sine -> 0 dB (Hann)
        for (int k = 0; k <= N / 2; ++k)
            magDb[(size_t) k] = 20.0f * std::log10 (fftBuf[(size_t) k] * norm + 1.0e-9f);

        if (hasInput)
        {
            for (int i = 0; i < N; ++i)
                fftBuf[(size_t) i] = ringIn[(size_t) ((ringInPos + i) & (N - 1))] * window[(size_t) i];
            std::fill (fftBuf.begin() + N, fftBuf.end(), 0.0f);
            fft->performFrequencyOnlyForwardTransform (fftBuf.data(), true);
            for (int k = 0; k <= N / 2; ++k)
                magInDb[(size_t) k] = 20.0f * std::log10 (fftBuf[(size_t) k] * norm + 1.0e-9f);
        }

        publishDisplay (magDb, display);
        if (hasInput) publishDisplay (magInDb, displayIn);

        const double dt = (double) hop / sr;
        if (hasInput && filtersOn) checkRouting (dt);
        releaseNotches (dt);

        if (strength > 0.001f && filtersOn)
            detect();

        for (int i = 0; i < kMaxNotches; ++i)
        {
            const auto& nt = notches[(size_t) i];
            notchFreq [(size_t) i].store (nt.active || nt.running ? (float) nt.freq : 0.0f);
            notchDepth[(size_t) i].store (nt.currentDb);
            notchManual[(size_t) i].store (nt.manual);
        }
    }

    /** A notch (>= 6 dB deep) has cleaned the output at that frequency,
        but the input keeps howling there: the acoustic loop is not going through
        this processor (e.g. the microphone also reaches the PA directly). */
    void checkRouting (double dt) noexcept
    {
        bool found = false; float freq = 0.0f, level = -200.0f;
        for (auto& nt : notches)
        {
            if (! nt.active || nt.currentDb > -6.0f) continue;
            const int k = juce::jlimit (12, fftSize / 2 - 12, (int) std::lround (nt.freq * fftSize / sr));
            int kp = k;   // input peak near the notch
            for (int j = k - 2; j <= k + 2; ++j) if (magInDb[(size_t) j] > magInDb[(size_t) kp]) kp = j;
            const float in  = magInDb[(size_t) kp];
            const float out = std::max ({ magDb[(size_t) kp - 1], magDb[(size_t) kp], magDb[(size_t) kp + 1] });
            double nb = 0.0;
            for (int d = 4; d <= 10; ++d)
                nb += std::pow (10.0, magInDb[(size_t) (kp - d)] * 0.1) + std::pow (10.0, magInDb[(size_t) (kp + d)] * 0.1);
            const float narrow = in - (float) (10.0 * std::log10 (nb / 14.0 + 1.0e-20));
            if (in > -45.0f && narrow > 15.0f && in - out > 6.0f && in > level)
            {
                found = true; freq = (float) nt.freq; level = in;
            }
        }

        if (found && warnTime > 0.0 && level < warnPeakDb - 6.0f)
            found = false;            // the howl at the input is dying out: the loop goes through us

        if (found)
        {
            if (warnTime == 0.0) warnPeakDb = level;
            warnPeakDb = std::max (warnPeakDb, level);
            warnTime += dt; clearTime = 0.0;
        }
        else
        {
            clearTime += dt;
            if (clearTime > 1.0) warnTime = 0.0;
        }

        // a loop that goes through us dies out within ~1-2 s once notched
        if (warnTime > 4.0) { routingWarning.store (true); routingFreq.store (freq); }
        else if (clearTime > 2.0) routingWarning.store (false);
    }

    void publishDisplay (const std::vector<float>& mags, std::array<std::atomic<float>, kDisplayPoints>& out) noexcept
    {
        const float binHz = (float) sr / (float) fftSize;
        const int   maxK  = fftSize / 2;
        for (int p = 0; p < kDisplayPoints; ++p)
        {
            const float f0 = displayFreq (p) / std::pow (1000.0f, 0.5f / (kDisplayPoints - 1));
            const float f1 = displayFreq (p) * std::pow (1000.0f, 0.5f / (kDisplayPoints - 1));
            int k0 = juce::jlimit (1, maxK, (int) std::floor (f0 / binHz));
            int k1 = juce::jlimit (1, maxK, (int) std::ceil  (f1 / binHz));
            float m = -200.0f;
            for (int k = k0; k <= k1; ++k) m = std::max (m, mags[(size_t) k]);
            const float old = out[(size_t) p].load();
            out[(size_t) p].store (std::max (m, old - 1.5f));
        }
    }

    void releaseNotches (double dt) noexcept
    {
        const float maxD = maxDepthDb();
        for (auto& nt : notches)
        {
            if (! nt.active) continue;

            if (strength <= 0.001f) { nt.targetDb = 0.0f; }
            else
            {
                nt.targetDb = std::max (nt.targetDb, maxD);
                if (! hold && ! nt.manual && timeSec - nt.lastHit > nt.holdSec)
                    nt.targetDb = std::min (0.0f, nt.targetDb + (float) (kReleaseDbPerSec * dt));
            }

            if (nt.targetDb > -0.3f)
                nt.active = false;  // filter fades out in updateNotchCoefficients
        }
    }

    float magAt (int k) const noexcept
    {
        if (k < 2 || k >= fftSize / 2 - 2) return -200.0f;
        return std::max ({ magDb[(size_t) k - 1], magDb[(size_t) k], magDb[(size_t) k + 1] });
    }

    bool isLocalPeak (int k) const noexcept
    {
        if (k < 3 || k >= fftSize / 2 - 3) return false;
        const float v = magDb[(size_t) k];
        return v > magDb[(size_t) k - 1] && v >= magDb[(size_t) k + 1]
            && v >= magDb[(size_t) k - 2] && v >= magDb[(size_t) k + 2];
    }

    bool looksHarmonic (int k, float v) const noexcept
    {
        // voiced sounds / instruments have strong partials; feedback normally doesn't
        if (magAt (2 * k) > v - 18.0f || magAt (3 * k) > v - 18.0f) return true;
        for (int div = 2; div <= 3; ++div)
        {
            const int sub = (int) std::lround ((double) k / div);
            for (int s = sub - 1; s <= sub + 1; ++s)
                if (isLocalPeak (s) && magDb[(size_t) s] > v - 12.0f && s * (double) sr / fftSize > 60.0)
                    return true;
        }
        return false;
    }

    void detect()
    {
        const int   N     = fftSize;
        const float binHz = (float) sr / (float) N;
        const int   kMin  = std::max (4, (int) std::ceil (60.0f / binHz));
        const int   kMax  = std::min (N / 2 - 12, (int) std::floor (std::min (16000.0f, (float) sr * 0.45f) / binHz));

        // thresholds driven by sensitivity
        const float s        = sensitivity;
        const float floorDb  = lerp (-50.0f, -72.0f, s);
        const float thrPNPR  = lerp (20.0f,  10.0f,  s);
        const float thrPAPR  = lerp (34.0f,  20.0f,  s);
        const float frameSec = (float) hop / (float) sr;
        const int   mFast    = std::max (3, (int) std::lround (lerp (0.14f, 0.05f, s) / frameSec));
        const int   mSlow    = std::max (mFast + 1, (int) std::lround (lerp (1.4f, 0.35f, s) / frameSec));
        const float growThr  = lerp (9.0f, 4.0f, s);

        // reference level: a plain mean is pulled up by the howl itself when the
        // feedback dominates a quiet room, and then the howl stops qualifying, so it
        // is capped by the mean of the spectrum without its strongest 5 % of bins
        medianBuf.assign (magDb.begin() + kMin, magDb.begin() + kMax + 1);
        auto cut = medianBuf.begin() + (std::ptrdiff_t) (medianBuf.size() * 95 / 100);
        std::nth_element (medianBuf.begin(), cut, medianBuf.end());
        double sumP = 0.0, sumAll = 0.0;
        for (auto it = medianBuf.begin(); it != cut; ++it) sumP += std::pow (10.0, *it * 0.1);
        sumAll = sumP;
        for (auto it = cut; it != medianBuf.end(); ++it) sumAll += std::pow (10.0, *it * 0.1);
        const float trimmedDb = (float) (10.0 * std::log10 (sumP / (double) std::max<std::ptrdiff_t> (1, cut - medianBuf.begin()) + 1.0e-20));
        const float fullDb    = (float) (10.0 * std::log10 (sumAll / (double) medianBuf.size() + 1.0e-20));
        // normally the plain mean decides; only when a howl dominates the spectrum
        // (plain mean >> rest of the spectrum) does the trimmed mean take over
        const float meanDb = std::min (fullDb, trimmedDb + 20.0f);

        peaks.clear();
        for (int k = kMin; k <= kMax; ++k)
        {
            const float v = magDb[(size_t) k];
            if (v < floorDb || ! isLocalPeak (k)) continue;

            double nb = 0.0; int nn = 0;
            for (int d = 3; d <= 10; ++d)
            {
                nb += std::pow (10.0, magDb[(size_t) (k - d)] * 0.1);
                nb += std::pow (10.0, magDb[(size_t) (k + d)] * 0.1);
                nn += 2;
            }
            const float nbDb = (float) (10.0 * std::log10 (nb / nn + 1.0e-20));
            const float pnpr = v - nbDb;
            const float papr = v - meanDb;
            if (pnpr >= thrPNPR && papr >= thrPAPR)
                peaks.push_back ({ k, v, pnpr });
        }
        std::sort (peaks.begin(), peaks.end(), [] (const Peak& a, const Peak& b) { return a.db > b.db; });
        if (peaks.size() > 6) peaks.resize (6);

        // ---- track peaks across frames
        std::array<bool, 6> taken {};
        for (auto& t : tracks)
        {
            if (! t.used) continue;
            int best = -1;
            for (size_t i = 0; i < peaks.size(); ++i)
                if (! taken[i] && std::abs (peaks[i].k - t.bin) <= 2) { best = (int) i; break; }

            if (best < 0)
            {
                if (++t.missed > 2) t.used = false;
                continue;
            }
            taken[(size_t) best] = true;
            const auto& p = peaks[(size_t) best];
            t.bin = p.k; t.missed = 0; ++t.count;
            t.lastDb = p.db; t.minDb = std::min (t.minDb, p.db);
            t.freq = interpolatedFreq (p.k);
            if (looksHarmonic (p.k, p.db)) ++t.harmonicFrames;

            const bool runaway = p.db > -8.0f && t.count >= 3 && p.pnpr > thrPNPR + 6.0f;
            const bool growing = t.count >= mFast && (t.lastDb - t.minDb) >= growThr;
            const bool steady  = t.count >= mSlow && t.harmonicFrames * 4 < t.count;

            if (runaway || growing || steady)
            {
                placeNotch (t.freq);
                t.count = 0; t.minDb = t.lastDb; t.harmonicFrames = 0;
            }
        }
        for (size_t i = 0; i < peaks.size(); ++i)
        {
            if (taken[i]) continue;
            for (auto& t : tracks)
                if (! t.used)
                {
                    t = Track();
                    t.used = true; t.bin = peaks[i].k; t.count = 1;
                    t.minDb = t.lastDb = peaks[i].db;
                    t.freq = interpolatedFreq (peaks[i].k);
                    t.harmonicFrames = looksHarmonic (peaks[i].k, peaks[i].db) ? 1 : 0;
                    break;
                }
        }
    }

    float interpolatedFreq (int k) const noexcept
    {
        const float a = magDb[(size_t) k - 1], b = magDb[(size_t) k], c = magDb[(size_t) k + 1];
        const float den = a - 2.0f * b + c;
        const float p = std::abs (den) > 1.0e-6f ? juce::jlimit (-0.5f, 0.5f, 0.5f * (a - c) / den) : 0.0f;
        return ((float) k + p) * (float) sr / (float) fftSize;
    }

    void placeNotch (float f)
    {
        const float  maxD  = maxDepthDb();
        const double binHz = sr / fftSize;
        // Only a detection inside the area covered by an existing notch (half its
        // bandwidth on each side) deepens that notch; anything outside it gets its
        // own notch, even if other notches are close by.
        const double tolOct = std::max ((double) widthOct * 0.5, std::log2 ((f + 1.0 * binHz) / f));

        Notch* nearest = nullptr;
        double nearestDist = 1.0e9;
        for (auto& nt : notches)
        {
            if (! nt.active && ! nt.running) continue;
            const double dist = std::abs (std::log2 (f / nt.freq));
            if (dist < tolOct && dist < nearestDist) { nearest = &nt; nearestDist = dist; }
        }

        if (nearest != nullptr)
        {
            auto& nt = *nearest;
            {
                // the same feedback returned while this notch was being released:
                // the room needs it, so keep it longer next time
                if (timeSec - nt.lastHit > nt.holdSec)
                    nt.holdSec = std::min (nt.holdSec * 4.0, kMaxHoldSec);
                nt.active   = true;
                nt.targetDb = std::max (maxD, std::min (nt.targetDb, nt.currentDb) - 3.0f);
                if (! nt.manual)
                    nt.freq = 0.5 * nt.freq + 0.5 * f;   // re-centre on the measured peak
                nt.lastHit  = timeSec;
                announce (f);
                return;
            }
        }

        Notch* slot = nullptr;
        for (auto& nt : notches)
            if (! nt.active && ! nt.running) { slot = &nt; break; }

        if (slot == nullptr)    // steal the least useful notch
        {
            for (auto& nt : notches)
            {
                if (timeSec - nt.lastHit < 0.5) continue;
                if (slot == nullptr || nt.currentDb > slot->currentDb) slot = &nt;
            }
            if (slot == nullptr)
                for (auto& nt : notches)
                    if (slot == nullptr || nt.lastHit < slot->lastHit) slot = &nt;
        }

        *slot = Notch();
        slot->active   = true;
        slot->freq     = f;
        slot->targetDb = std::max (maxD, -9.0f);
        slot->lastHit  = timeSec;
        slot->holdSec  = kReleaseHoldSec;
        announce (f);
    }

    void announce (float f) noexcept
    {
        lastEventFreq.store (f);
        eventCounter.fetch_add (1);
    }

    //--------------------------------------------------------------------------
    static constexpr double kReleaseHoldSec   = 12.0;
    static constexpr double kReleaseDbPerSec  = 0.5;
    static constexpr double kMaxHoldSec       = 600.0;

    double sr = 48000.0;
    int numCh = 2, fftOrder = 12, fftSize = 4096, hop = 512;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> ring, fftBuf, window, magDb, ringIn, magInDb;
    int ringInPos = 0;
    bool hasInput = false;
    double warnTime = 0.0, clearTime = 0.0;
    float warnPeakDb = -200.0f;
    std::vector<Peak> peaks;
    std::vector<float> medianBuf;
    int ringPos = 0, hopCount = 0;
    double timeSec = 0.0;

    float strength = 0.7f, sensitivity = 0.5f, widthOct = 0.1f;
    double notchQ = 14.0;
    std::array<std::atomic<float>, kMaxNotches> moveRequest;
    std::array<std::atomic<bool>,  kMaxNotches> removeRequest;
    bool  hold = false, filtersOn = true;
    std::atomic<bool> resetRequested { false };

    std::array<Notch, kMaxNotches> notches;
    std::array<Track, 16> tracks;
};
} // namespace dl
