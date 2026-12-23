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
}
