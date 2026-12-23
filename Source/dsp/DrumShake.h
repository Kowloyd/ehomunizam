// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/dsp/DrumShake.h
//
//  Phase 3 – DRUM SHAKE: a physical disturbance of the drum mechanism.
//
//  DRUM SHAKE is NOT a glitch effect on the output. It disturbs the transport
//  that every playback head depends on:
//    * the surface speed wobbles (sine ↔ random, by CHAOS) at a rate set by
//      SPEED → pitch bends and warps on all heads together,
//    * each head's read position jitters independently → irregular pitch,
//    * heads skip forwards/backwards and stutter (a short stretch of the drum
//      is read repeatedly) → irregular repetitions and rhythmic displacement,
//      always with 4 ms cross-fades, never with hard cuts,
//    * the head loses contact for short moments → magnetic dropouts.
//  The amount follows an envelope: RESPONSE (attack) → hold → RECOVERY.
//
//  ShakeEnvelope implements the trigger behaviour (momentary / toggle /
//  one-shot, retrigger, velocity sensitivity). ShakeHeadEvents produces the
//  skip / stutter / dropout events for one head.
// =============================================================================
#pragma once

#include "DspCommon.h"

namespace eho::dsp
{
    enum class ShakeMode : int { momentary = 0, toggle = 1, oneShot = 2 };

    struct ShakeSettings
    {
        ShakeMode mode      = ShakeMode::momentary;
        bool  retrigger     = true;
        float sensitivity   = 0.5f;    // 0 … 1   (velocity → amount curve)
        float responseS     = 0.02f;   // attack time
        float durationS     = 1.0f;    // hold time in one-shot mode
        float recoveryS     = 0.8f;    // return to stable operation
    };

    class ShakeEnvelope
    {
    public:
        void prepare (double sr) noexcept { sampleRate = (float) sr; reset(); }
        void reset() noexcept             { stage = Stage::idle; env = 0.0f; amount = 0.0f; gate = false; holdLeft = 0; }

        void setSettings (const ShakeSettings& s) noexcept { settings = s; }

        /** Button press, note-on or CC above the threshold. velocity 0 … 1 */
        void press (float velocity) noexcept
        {
            const bool active = stage != Stage::idle;

            if (settings.mode == ShakeMode::toggle && active && gate)
            {
                gate = false;                       // second press switches it off
                stage = Stage::recover;
                return;
            }

            if (active && stage != Stage::recover && ! settings.retrigger)
                return;                             // already shaking, retrigger disabled

            // sensitivity: 0 → strongly velocity dependent, 1 → almost always full
            const float exponent = 2.0f - 1.7f * std::clamp (settings.sensitivity, 0.0f, 1.0f);
            amount = std::pow (std::clamp (velocity, 0.0f, 1.0f), exponent);
            gate = true;
            stage = Stage::attack;
            holdLeft = (int) (std::max (settings.durationS, 0.0f) * sampleRate);
        }

        /** Button release, note-off or CC below the threshold. */
        void release() noexcept
        {
            if (settings.mode != ShakeMode::momentary)
                return;
            gate = false;
            if (stage == Stage::attack || stage == Stage::hold)
                stage = Stage::recover;
        }

        /** Envelope × amount, 0 … 1. */
        float next() noexcept
        {
            switch (stage)
            {
                case Stage::idle:
                    return 0.0f;

                case Stage::attack:
                    env += 1.0f / (std::max (settings.responseS, 0.001f) * sampleRate);
                    if (env >= 1.0f) { env = 1.0f; stage = Stage::hold; }
                    break;

                case Stage::hold:
                    if (settings.mode == ShakeMode::oneShot)
                    {
                        if (--holdLeft <= 0) stage = Stage::recover;
                    }
                    else if (! gate)
                    {
                        stage = Stage::recover;
                    }
                    break;

                case Stage::recover:
                    env *= std::exp (-1.0f / (std::max (settings.recoveryS, 0.01f) * 0.25f * sampleRate));
                    if (env < 1.0e-4f) { env = 0.0f; stage = Stage::idle; }
                    break;
            }
            return env * amount;
        }

        bool isActive() const noexcept { return stage != Stage::idle; }

    private:
        enum class Stage { idle, attack, hold, recover };
        Stage stage = Stage::idle;
        ShakeSettings settings;
        float sampleRate = 48000.0f, env = 0.0f, amount = 0.0f;
        bool gate = false;
        int holdLeft = 0;
    };

    // -------------------------------------------------------------------------
    /** Skip / stutter / dropout events for one playback head. */
    class ShakeHeadEvents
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
            offset = 0.0f; stutterLen = 0; stutterCount = 0; repeatsLeft = 0; stutterTotal = 0.0f;
            dropoutLeft = 0; jitter.reset();
        }

        /** depth = envelope × intensity (0 … 1), speed / chaos 0 … 1.
            Returns true when a new jump target was requested (read via getOffset()). */
        bool next (float depth, float speed, float chaos) noexcept
        {
            bool jumped = false;

            // ---- running stutter: jump back by one grain each time a grain has played
            if (repeatsLeft > 0 && ++stutterCount >= stutterLen)
            {
                stutterCount = 0;
                --repeatsLeft;
                offset += (float) stutterLen;
                stutterTotal += (float) stutterLen;
                if (repeatsLeft == 0)
                {
                    offset -= stutterTotal;   // return to the live position
                    stutterTotal = 0.0f;
                }
                jumped = true;
            }

            if (dropoutLeft > 0) --dropoutLeft;

            if (depth <= 1.0e-4f)
            {
                // drift back to the normal position when the shake has ended
                if (repeatsLeft == 0 && std::abs (offset) > 0.5f)
                {
                    offset = 0.0f;
                    jumped = true;
                }
                return jumped;
            }

            const float eventsPerSecond = depth * (0.8f + 6.0f * chaos) * (0.5f + 2.0f * speed);
            if (repeatsLeft == 0 && rng.next01() < eventsPerSecond / sampleRate)
            {
                const float choice = rng.next01();
                if (choice < 0.45f)
                {
                    // skip: jump forwards or backwards on the drum
                    const float jump = (0.02f + 0.10f * rng.next01()) * depth * sampleRate;
                    offset += rng.next01() < 0.5f ? jump : -jump;
                    offset = std::clamp (offset, -0.15f * sampleRate, 0.15f * sampleRate);
                    jumped = true;
                }
                else if (choice < 0.80f)
                {
                    // stutter: replay a short grain 2 … 5 times
                    stutterLen   = std::max (64, (int) ((0.03f + 0.12f * rng.next01() * (1.0f - 0.5f * speed)) * sampleRate));
                    repeatsLeft  = 2 + (int) (3.0f * rng.next01() * (0.5f + chaos));
                    stutterCount = 0;
                    stutterTotal = 0.0f;
                }
                else
                {
                    dropoutLeft = (int) ((0.01f + 0.05f * rng.next01()) * sampleRate);
                }
            }
            return jumped;
        }

        float getOffset() const noexcept        { return offset; }
        bool  isDroppingOut() const noexcept    { return dropoutLeft > 0; }

        /** Independent position jitter in samples (irregular pitch). */
        float nextJitter (float depth, float speed, float chaos) noexcept
        {
            const float rate = 3.0f + 25.0f * speed;
            return jitter.next (rate, sampleRate, rng) * depth * (0.002f + 0.02f * chaos) * sampleRate;
        }

    private:
        float sampleRate = 48000.0f;
        FastRandom rng;
        SmoothNoise jitter;
        float offset = 0.0f, stutterTotal = 0.0f;
        int stutterLen = 0, stutterCount = 0, repeatsLeft = 0, dropoutLeft = 0;
    };
}
