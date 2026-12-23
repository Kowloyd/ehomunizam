// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/dsp/Mechanics.h
//
//  Phase 3 – mechanical imperfections of the drum transport.
//
//  * Wow:     slow speed variation (eccentric drum / motor regulation),
//             ~0.6 Hz × drum speed + slow random component.
//  * Flutter: fast speed variation (bearings, belt), two partials at
//             7.7 and 12.9 Hz × drum speed plus band-limited noise.
//  * Drift:   very slow random walk that detunes the two tracks against
//             each other (stereo drift, the "non-hardware" width trick).
//  * Mechanical noise: motor hum, rumble and the once-per-revolution tick.
//  * Dropouts: short losses of magnetisation (worn oxide), per head.
//
//  Wow/flutter/drift are produced as read-position offsets in samples, which
//  is equivalent to the speed modulation for modulation periods shorter than
//  the head delay. Limitation: for very long delays and very slow wow the
//  real machine integrates the speed error over the transit time; this model
//  applies it directly.
// =============================================================================
#pragma once

#include "DspCommon.h"

namespace eho::dsp
{
    class TransportModulation
    {
    public:
        void prepare (double sr, uint32_t seed) noexcept
        {
            sampleRate = (float) sr;
            rng.seed (seed);
            reset();
        }

        void reset() noexcept
        {
            wowPhase = 0.0f; flutterPhase1 = 0.0f; flutterPhase2 = 0.3f;
            wowNoise.reset(); flutterNoise.reset(); driftNoise.reset();
        }

        /** Returns the read offset in samples for this track. All depths 0 … 1.
            trackSign = +1 for left / mono, −1 for right (drift detunes in opposite directions). */
        float next (float drumSpeed, float wow, float flutter, float drift, float trackSign, float phaseOffset) noexcept
        {
            wowPhase      += 0.6f * drumSpeed / sampleRate;
            flutterPhase1 += 7.7f * drumSpeed / sampleRate;
            flutterPhase2 += 12.9f * drumSpeed / sampleRate;
            wowPhase      -= std::floor (wowPhase);
            flutterPhase1 -= std::floor (flutterPhase1);
            flutterPhase2 -= std::floor (flutterPhase2);

            if (wow <= 0.0f && flutter <= 0.0f && drift <= 0.0f)
                return 0.0f;   // nothing to modulate – skip the oscillators (CPU)

            const float wowSig = 0.75f * std::sin (kTwoPi * (wowPhase + phaseOffset))
                               + 0.25f * wowNoise.next (0.35f, sampleRate, rng);
            const float flutSig = 0.5f * std::sin (kTwoPi * flutterPhase1)
                                + 0.3f * std::sin (kTwoPi * (flutterPhase2 + phaseOffset))
                                + 0.2f * flutterNoise.next (22.0f, sampleRate, rng);
            const float driftSig = driftNoise.next (0.08f, sampleRate, rng);

            const float msToSamples = sampleRate * 0.001f;
            return msToSamples * (3.5f * wow * wowSig + 0.25f * flutter * flutSig + 2.0f * drift * driftSig * trackSign);
        }

    private:
        float sampleRate = 48000.0f;
        FastRandom rng;
        float wowPhase = 0.0f, flutterPhase1 = 0.0f, flutterPhase2 = 0.3f;
        SmoothNoise wowNoise, flutterNoise, driftNoise;
    };

    // -------------------------------------------------------------------------
    class MechanicalNoise
    {
    public:
        void prepare (double sr) noexcept
        {
            sampleRate = (float) sr;
            rng.seed (0x51f15eedu);
            rumbleCoeffs = SvfTpt::make (60.0f, 0.7f, sr);
            reset();
        }

        void reset() noexcept { humPhase = 0.0f; revolution = 0.0f; tick = 0.0f; tickPhase = 0.0f; rumble.reset(); }

        /** level 0 … 1 → up to about −40 dBFS. */
        float next (float level, float drumSpeed) noexcept
        {
            // revolution counter → tick at every turn of the drum
            revolution += drumSpeed / (sampleRate * 2.4f);
            if (revolution >= 1.0f)
            {
                revolution -= 1.0f;
                tick = 1.0f;
                tickPhase = 0.0f;
            }

            if (level <= 0.0f)
            {
                tick *= 0.995f;
                return 0.0f;
            }

            humPhase += 50.0f * drumSpeed / sampleRate;
            humPhase -= std::floor (humPhase);
            const float hum = 0.6f * std::sin (kTwoPi * humPhase) + 0.3f * std::sin (2.0f * kTwoPi * humPhase);
            const float rum = rumble.lowPass (rng.nextBipolar(), rumbleCoeffs) * 4.0f;

            tickPhase += 1200.0f / sampleRate;
            const float click = tick * std::sin (kTwoPi * tickPhase);
            tick *= 0.992f;   // ≈ 3 ms decay

            const float amp = dbToGain (-62.0f + 22.0f * level);
            return amp * (0.4f * hum + rum + 2.0f * click);
        }

    private:
        float sampleRate = 48000.0f;
        FastRandom rng;
        SvfTpt rumble;
        SvfTpt::Coeffs rumbleCoeffs;
        float humPhase = 0.0f, revolution = 0.0f, tick = 0.0f, tickPhase = 0.0f;
    };

    // -------------------------------------------------------------------------
    /** Short gain dips (oxide dropouts or DRUM SHAKE playback losses). */
    class DropoutGenerator
    {
    public:
        void prepare (double sr, uint32_t seed) noexcept
        {
            sampleRate = (float) sr;
            rng.seed (seed);
            smoothing = 1.0f - std::exp (-1.0f / (0.002f * sampleRate));   // 2 ms edges, no clicks
            reset();
        }

        void reset() noexcept { gain = 1.0f; target = 1.0f; remaining = 0; }

        /** ratePerSecond: expected dropouts per second; depth 0 … 1. */
        float next (float ratePerSecond, float depth) noexcept
        {
            if (remaining > 0)
            {
                if (--remaining == 0) target = 1.0f;
            }
            else if (ratePerSecond > 0.0f && rng.next01() < ratePerSecond / sampleRate)
            {
                remaining = (int) (sampleRate * (0.005f + 0.05f * rng.next01()));
                target = 1.0f - std::clamp (depth, 0.0f, 1.0f) * (0.6f + 0.4f * rng.next01());
            }
            gain += smoothing * (target - gain);
            return gain;
        }

    private:
        float sampleRate = 48000.0f, smoothing = 0.01f, gain = 1.0f, target = 1.0f;
        int remaining = 0;
        FastRandom rng;
    };
}
