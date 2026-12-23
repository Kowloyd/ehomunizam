// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/dsp/Oversampler.h
//
//  Per-sample 1× / 2× / 4× oversampling for the nonlinear record stage
//  (hysteresis + saturation). Each 2× stage is a 31-tap linear-phase
//  windowed-sinc half-band filter used for interpolation (up) and decimation
//  (down). 4× cascades two stages.
//
//  Latency (in base-rate samples): 2× = 15, 4× = 22.5. The engine subtracts
//  this from the head delays, so echo times stay exact.
//
//  Limitation: switching the factor resets the filter histories; that can
//  produce a very small transient at the moment of the switch.
// =============================================================================
#pragma once

#include "DspCommon.h"
#include <array>

namespace eho::dsp
{
    class HalfbandStage
    {
    public:
        static constexpr int kTaps = 31;

        HalfbandStage()
        {
            // Windowed sinc, cut-off at a quarter of the high sample rate
            // (= the Nyquist frequency of the low rate), Blackman window.
            constexpr double fc = 0.25;
            double sum = 0.0;
            for (int i = 0; i < kTaps; ++i)
            {
                const double m = (double) i - (kTaps - 1) * 0.5;
                const double sinc = (i == (kTaps - 1) / 2) ? 2.0 * fc : std::sin (2.0 * 3.14159265358979323846 * fc * m) / (3.14159265358979323846 * m);
                const double w = 0.42 - 0.5 * std::cos (2.0 * 3.14159265358979323846 * i / (kTaps - 1))
                                      + 0.08 * std::cos (4.0 * 3.14159265358979323846 * i / (kTaps - 1));
                taps[(size_t) i] = (float) (sinc * w);
                sum += sinc * w;
            }
            for (auto& t : taps) t = (float) (t / sum);   // unity DC gain
            reset();
        }

        void reset() noexcept
        {
            upHistory.fill (0.0f);
            downHistory.fill (0.0f);
            upPos = downPos = 0;
        }

        /** One low-rate sample in, two high-rate samples out. */
        void upsample (float x, float& y0, float& y1) noexcept
        {
            push (upHistory, upPos, 2.0f * x);   // zero-stuffing: ×2 keeps the gain
            y0 = convolve (upHistory, upPos);
            push (upHistory, upPos, 0.0f);
            y1 = convolve (upHistory, upPos);
        }

        /** Two high-rate samples in, one low-rate sample out. */
        float downsample (float a, float b) noexcept
        {
            push (downHistory, downPos, a);
            push (downHistory, downPos, b);
            return convolve (downHistory, downPos);
        }

    private:
        // History stored twice (double-length ring) so the convolution reads
        // one contiguous block without wrap-around checks.
        using History = std::array<float, 2 * kTaps>;

        static void push (History& h, int& pos, float v) noexcept
        {
            pos = (pos == 0) ? kTaps - 1 : pos - 1;
            h[(size_t) pos] = v;
            h[(size_t) (pos + kTaps)] = v;
        }

        float convolve (const History& h, int pos) const noexcept
        {
            float acc = 0.0f;
            for (int i = 0; i < kTaps; ++i)
                acc += taps[(size_t) i] * h[(size_t) (pos + i)];
            return acc;
        }

        std::array<float, kTaps> taps {};
        History upHistory {}, downHistory {};
        int upPos = 0, downPos = 0;
    };

    // -------------------------------------------------------------------------
    class Oversampler
    {
    public:
        /** factor: 1, 2 or 4 */
        void setFactor (int newFactor) noexcept
        {
            const int f = newFactor >= 4 ? 4 : (newFactor >= 2 ? 2 : 1);
            if (f != factor)
            {
                factor = f;
                first.reset();
                second.reset();
            }
        }

        int   getFactor() const noexcept   { return factor; }

        /** Latency of the up/down filter pair in base-rate samples. */
        float getLatency() const noexcept
        {
            constexpr float stage = (HalfbandStage::kTaps - 1) * 0.5f;    // 15 high-rate samples per filter
            if (factor == 2) return stage;                                // up + down at 2×: 2 × 15 / 2
            if (factor == 4) return stage + stage * 0.5f;                 // + inner stage at 4×
            return 0.0f;
        }

        void reset() noexcept { first.reset(); second.reset(); }

        /** Runs `f` on every oversampled sample and returns the decimated result. */
        template <typename Fn>
        float process (float x, Fn&& f) noexcept
        {
            if (factor == 1)
                return f (x);

            float a, b;
            first.upsample (x, a, b);

            if (factor == 2)
                return first.downsample (f (a), f (b));

            float a0, a1, b0, b1;
            second.upsample (a, a0, a1);
            const float ya = second.downsample (f (a0), f (a1));
            second.upsample (b, b0, b1);
            const float yb = second.downsample (f (b0), f (b1));
            return first.downsample (ya, yb);
        }

    private:
        int factor = 1;
        HalfbandStage first, second;
    };
}
