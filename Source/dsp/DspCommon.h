// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/dsp/DspCommon.h
//
//  Small, JUCE-independent DSP building blocks shared by the engine.
//  Everything here is header-only, allocation-free and real-time safe.
// =============================================================================
#pragma once

#include <cmath>
#include <cstdint>
#include <algorithm>

namespace eho::dsp
{
    constexpr float kPi      = 3.14159265358979323846f;
    constexpr float kTwoPi   = 2.0f * kPi;
    constexpr float kSqrt2   = 1.41421356237309504880f;

    inline float dbToGain (float db) noexcept      { return std::pow (10.0f, db * 0.05f); }

    /** Flushes values that are about to become denormal to zero. Used on
        recursive filter states as a second line of defence (the plugin also
        enables FTZ/DAZ with juce::ScopedNoDenormals). */
    inline float flushDenormal (float x) noexcept  { return std::abs (x) < 1.0e-20f ? 0.0f : x; }

    // -------------------------------------------------------------------------
    /** Exponential (one-pole) parameter smoother.
        Used for every audio-rate parameter so that automation never produces
        zipper noise or clicks. tauSeconds is the time constant (63 % point). */
    class OnePoleSmoother
    {
    public:
        void setTimeConstant (double sampleRate, double tauSeconds) noexcept
        {
            coeff = tauSeconds <= 0.0 ? 1.0f
                                      : (float) (1.0 - std::exp (-1.0 / (tauSeconds * sampleRate)));
        }

        void  reset (float v) noexcept        { current = target = v; }
        void  setTarget (float t) noexcept    { target = t; }
        float getTarget() const noexcept      { return target; }
        float getCurrent() const noexcept     { return current; }

        float next() noexcept
        {
            current += coeff * (target - current);
            // Snap when we are inaudibly close, so that "isSmoothing" becomes false
            // and steady-state values are exact.
            if (std::abs (target - current) < 1.0e-7f)
                current = target;
            return current;
        }

        bool isSmoothing() const noexcept     { return std::abs (target - current) > 0.0f; }

    private:
        float current = 0.0f, target = 0.0f, coeff = 1.0f;
    };

    // -------------------------------------------------------------------------
    /** 4-point, 3rd-order Hermite (Catmull-Rom) interpolation.
        xm1 = x[-1], x0 = x[0], x1 = x[1], x2 = x[2], t in [0, 1). */
    inline float hermite4 (float xm1, float x0, float x1, float x2, float t) noexcept
    {
        const float c0 = x0;
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + c0;
    }

    // -------------------------------------------------------------------------
    /** Soft-knee limiter curve.
        Linear (exactly unity gain) below |x| = knee, then bends smoothly
        (continuous first derivative) towards the asymptote |x| = ceiling.
        This is NOT the magnetic saturation model – it is a protection stage
        that keeps feedback loops and the wet bus bounded. */
    inline float kneeClip (float x, float knee, float ceiling) noexcept
    {
        const float a = std::abs (x);
        if (a <= knee)
            return x;

        const float range = ceiling - knee;
        const float u     = (a - knee) / range;
        const float y     = knee + range * (u / std::sqrt (1.0f + u * u));
        return x < 0.0f ? -y : y;
    }

    // -------------------------------------------------------------------------
    /** One-pole low-pass (6 dB/oct), coefficient may be changed per sample. */
    struct OnePoleLowPass
    {
        float state = 0.0f;

        static float coefficientFor (float cutoffHz, double sampleRate) noexcept
        {
            const float fc = std::min (cutoffHz, (float) (0.45 * sampleRate));
            return 1.0f - std::exp (-kTwoPi * fc / (float) sampleRate);
        }

        float process (float x, float coeff) noexcept
        {
            state += coeff * (x - state);
            return state;
        }

        void reset() noexcept          { state = 0.0f; }
        void flush() noexcept          { state = flushDenormal (state); }
    };

    /** One-pole high-pass (6 dB/oct) – removes DC and sub-bass build-up in loops. */
    struct OnePoleHighPass
    {
        float xPrev = 0.0f, yPrev = 0.0f;

        static float coefficientFor (float cutoffHz, double sampleRate) noexcept
        {
            return std::exp (-kTwoPi * cutoffHz / (float) sampleRate);
        }

        float process (float x, float coeff) noexcept
        {
            const float y = coeff * (yPrev + x - xPrev);
            xPrev = x;
            yPrev = y;
            return y;
        }

        void reset() noexcept          { xPrev = yPrev = 0.0f; }
        void flush() noexcept          { xPrev = flushDenormal (xPrev); yPrev = flushDenormal (yPrev); }
    };

    inline uint32_t nextPowerOfTwo (uint32_t v) noexcept
    {
        uint32_t p = 1;
        while (p < v) p <<= 1;
        return p;
    }

    inline float lerp (float a, float b, float t) noexcept      { return a + t * (b - a); }

    /** 0 below e0, 1 above e1, smooth in between. */
    inline float smoothStep (float e0, float e1, float x) noexcept
    {
        const float t = std::clamp ((x - e0) / (e1 - e0), 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }

    /** Rational sigmoid: slope 1 at 0, asymptote ±1. Cheaper and softer than tanh. */
    inline float sigmoid (float z) noexcept                     { return z / std::sqrt (1.0f + z * z); }

    // -------------------------------------------------------------------------
    /** Topology-preserving-transform state-variable filter (Zavalishin / Cytomic).
        Stable under fast modulation; gives LP, BP and HP at once. */
    struct SvfTpt
    {
        struct Coeffs { float a1 = 1.0f, a2 = 0.0f, a3 = 0.0f, k = 1.4142f; };

        static Coeffs make (float cutoffHz, float q, double sampleRate) noexcept
        {
            const float fc = std::clamp (cutoffHz, 5.0f, (float) (0.49 * sampleRate));
            const float g  = std::tan (kPi * fc / (float) sampleRate);
            Coeffs c;
            c.k  = 1.0f / std::max (q, 0.05f);
            c.a1 = 1.0f / (1.0f + g * (g + c.k));
            c.a2 = g * c.a1;
            c.a3 = g * c.a2;
            return c;
        }

        float ic1 = 0.0f, ic2 = 0.0f;

        void process (float x, const Coeffs& c, float& lp, float& bp, float& hp) noexcept
        {
            const float v3 = x - ic2;
            const float v1 = c.a1 * ic1 + c.a2 * v3;
            const float v2 = ic2 + c.a2 * ic1 + c.a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            lp = v2;
            bp = v1;
            hp = x - c.k * v1 - v2;
        }

        float lowPass (float x, const Coeffs& c) noexcept  { float l, b, h; process (x, c, l, b, h); return l; }
        float highPass (float x, const Coeffs& c) noexcept { float l, b, h; process (x, c, l, b, h); return h; }
        float bandPass (float x, const Coeffs& c) noexcept { float l, b, h; process (x, c, l, b, h); return b; }

        void reset() noexcept  { ic1 = ic2 = 0.0f; }
        void flush() noexcept  { ic1 = flushDenormal (ic1); ic2 = flushDenormal (ic2); }
    };

    // -------------------------------------------------------------------------
    /** Tiny deterministic random generator (xorshift32), real-time safe. */
    struct FastRandom
    {
        uint32_t state = 0x9e3779b9u;

        void seed (uint32_t s) noexcept       { state = s != 0 ? s : 0x9e3779b9u; }

        uint32_t nextInt() noexcept
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return state;
        }

        /** Uniform in [0, 1). */
        float next01() noexcept               { return (float) (nextInt() >> 8) * (1.0f / 16777216.0f); }
        /** Uniform in [-1, 1). */
        float nextBipolar() noexcept          { return next01() * 2.0f - 1.0f; }
    };

    /** Band-limited random modulation: a new random target at `rateHz`,
        joined by raised-cosine interpolation (smooth, no steps). Output −1…1. */
    struct SmoothNoise
    {
        float phase = 1.0f, from = 0.0f, to = 0.0f;

        float next (float rateHz, float sampleRate, FastRandom& rng) noexcept
        {
            phase += rateHz / sampleRate;
            if (phase >= 1.0f)
            {
                phase -= std::floor (phase);
                from = to;
                to = rng.nextBipolar();
            }
            const float w = 0.5f - 0.5f * std::cos (kPi * phase);
            return from + w * (to - from);
        }

        void reset() noexcept { phase = 1.0f; from = to = 0.0f; }
    };
}
