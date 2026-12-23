// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/dsp/MagneticModel.h
//
//  Phase 2 – the magnetic recording chain (per track).
//
//  RECORD:  pre-emphasis ─► [ hysteresis ─► saturation ]oversampled ─► DC block ─► drum
//  PLAY:    drum ─► gap loss ─► head bump ─► de-emphasis      (see HeadChannel)
//
//  Models and their limitations
//  ----------------------------
//  * Pre-/de-emphasis: one-pole shelves around 3 kHz (+6 dB max). Highs are
//    driven harder into the nonlinear stage, exactly like a tape/drum record
//    amplifier, so bright material saturates first. The de-emphasis is an
//    approximate (not exact) inverse of the pre-emphasis.
//
//  * Hysteresis: Prandtl–Ishlinskii style model built from three "play"
//    (backlash) operators of different widths, averaged and blended with the
//    input. This is a physically motivated approximation of the magnetisation
//    lag of the medium (memory of the previous field), not a solution of the
//    Jiles–Atherton equations. A small leak lets the stored magnetisation relax
//    towards the input (the role of the AC bias on real machines), so the
//    model cannot hold a DC offset when the signal stops.
//
//  * Saturation: asymmetric rational sigmoid with a moveable knee. The bias
//    term produces even harmonics; its DC is removed afterwards. Independent of
//    the hysteresis amount. Small-signal gain is ≤ 1 (contractive), so the
//    feedback-loop stability guarantees of Phase 1 still hold.
//
//  At saturation = 0 and hysteresis = 0 the chain is exactly linear and the
//  emphasis/DC stages are bypassed (bit-transparent apart from the oversampler).
// =============================================================================
#pragma once

#include "DspCommon.h"
#include "Oversampler.h"

namespace eho::dsp
{
    /** Values for one sample of the record chain (already smoothed). */
    struct RecordSettings
    {
        float driveGain   = 1.0f;   // linear (0 … +18 dB)
        float saturation  = 0.0f;   // 0 … 1   (amount of the nonlinear curve)
        float knee        = 1.2f;   // saturation knee (lower = earlier compression)
        float bias        = 0.0f;   // asymmetry (even harmonics)
        float hysteresis  = 0.0f;   // 0 … 1   (blend of the play operators)
        float hystWidth   = 0.0f;   // width of the widest play operator
        float emphasis    = 0.0f;   // 0 … 1   (pre-emphasis amount; same value drives de-emphasis)
    };

    class RecordChain
    {
    public:
        void prepare (double baseSampleRate) noexcept
        {
            sampleRate = baseSampleRate;
            emphasisCoeff = OnePoleLowPass::coefficientFor (3000.0f, sampleRate);
            dcCoeff       = OnePoleHighPass::coefficientFor (8.0f, sampleRate);
            setOversampling (oversampler.getFactor());
            reset();
        }

        void setOversampling (int factor) noexcept
        {
            oversampler.setFactor (factor);
            // the hysteresis leak is defined in time, so it depends on the inner rate
            const double innerRate = sampleRate * oversampler.getFactor();
            leak = (float) (1.0 - std::exp (-1.0 / (0.004 * innerRate)));   // ≈ 4 ms relaxation
        }

        float getLatency() const noexcept { return oversampler.getLatency(); }

        void reset() noexcept
        {
            oversampler.reset();
            emphasisLp.reset();
            dc.reset();
            p1 = p2 = p3 = 0.0f;
        }

        float process (float x, const RecordSettings& s) noexcept
        {
            const bool nonlinear = s.saturation > 1.0e-5f || s.hysteresis > 1.0e-5f;

            // pre-emphasis (shelf): x + e·(x − LP(x))
            const float lpOut = emphasisLp.process (x, emphasisCoeff);
            float y = x + s.emphasis * (x - lpOut);

            if (nonlinear)
                y = oversampler.process (y, [this, &s] (float v) { return nonlinearStage (v, s); });
            else if (oversampler.getFactor() > 1)
                y = oversampler.process (y, [] (float v) { return v; });   // keep latency constant

            // DC blocker after the asymmetric curve (mixed in only when needed)
            const float blocked = dc.process (y, dcCoeff);
            const float dcAmount = smoothStep (0.0f, 0.02f, s.saturation + s.hysteresis);
            return y + dcAmount * (blocked - y);
        }

    private:
        float nonlinearStage (float v, const RecordSettings& s) noexcept
        {
            // ---- hysteresis: three play operators (widths r, r/2, r/4) --------
            const float r = s.hystWidth;
            p1 = std::clamp (p1, v - r,         v + r);
            p2 = std::clamp (p2, v - r * 0.5f,  v + r * 0.5f);
            p3 = std::clamp (p3, v - r * 0.25f, v + r * 0.25f);
            p1 += leak * (v - p1);
            p2 += leak * (v - p2);
            p3 += leak * (v - p3);
            const float memory = (p1 + p2 + p3) * (1.0f / 3.0f);
            const float h = v + 0.65f * s.hysteresis * (memory - v);

            // ---- saturation: asymmetric sigmoid, unity small-signal gain -------
            const float driven = h * s.driveGain;
            const float k = s.knee;
            const float curve = k * sigmoid ((driven + s.bias) / k) - k * sigmoid (s.bias / k);
            const float out = driven + s.saturation * (curve - driven);
            return out / s.driveGain;
        }

        double sampleRate = 48000.0;
        Oversampler oversampler;
        OnePoleLowPass emphasisLp;
        OnePoleHighPass dc;
        float emphasisCoeff = 0.3f, dcCoeff = 0.999f, leak = 0.005f;
        float p1 = 0.0f, p2 = 0.0f, p3 = 0.0f;
    };

    // -------------------------------------------------------------------------
    /** Per-head, per-track playback coloration and user filters. */
    struct HeadChannel
    {
        SvfTpt gapLoss, bump, userHp, userLp;
        OnePoleLowPass deEmphasisLp;

        void reset() noexcept
        {
            gapLoss.reset(); bump.reset(); userHp.reset(); userLp.reset(); deEmphasisLp.reset();
        }

        void flush() noexcept
        {
            gapLoss.flush(); bump.flush(); userHp.flush(); userLp.flush(); deEmphasisLp.flush();
        }
    };

    /** Coefficients shared by all channels of one head (updated every 32 samples). */
    struct HeadColour
    {
        SvfTpt::Coeffs gap, bump, hp, lp;
        float gapAmount = 0.0f;      // 0 = bypass
        float bumpGain  = 0.0f;      // added band-pass amount (0 = bypass)
        float hpAmount  = 0.0f;      // 0 = bypass (cut-off at 20 Hz)
        float lpAmount  = 0.0f;      // 0 = bypass (cut-off at 20 kHz)
    };

    inline float processHeadChannel (HeadChannel& ch, float v, const HeadColour& c,
                                     float emphasis, float emphasisCoeff) noexcept
    {
        // gap loss (playback-head resolution, falls with speed and wear)
        float lp, bp, hp;
        ch.gapLoss.process (v, c.gap, lp, bp, hp);
        v += c.gapAmount * (lp - v);

        // head bump (low-frequency resonance of the playback head)
        ch.bump.process (v, c.bump, lp, bp, hp);
        v += c.bumpGain * bp;

        // de-emphasis: approximate inverse of the record pre-emphasis
        const float l = ch.deEmphasisLp.process (v, emphasisCoeff);
        v -= (emphasis / (1.0f + emphasis)) * (v - l);

        // user HP / LP (12 dB/oct), cross-faded to bypass at the end stops
        ch.userHp.process (v, c.hp, lp, bp, hp);
        v += c.hpAmount * (hp - v);
        ch.userLp.process (v, c.lp, lp, bp, hp);
        v += c.lpAmount * (lp - v);
        return v;
    }
}
