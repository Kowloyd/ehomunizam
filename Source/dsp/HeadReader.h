// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/dsp/HeadReader.h
//
//  How one playback head reads the shared drum.
//
//  * Direct read at the head's delay (Hermite interpolation) – the normal case.
//  * Pitch offset (±12 semitones) and REVERSE use a dual-pickup reader: two
//    taps sweep across a window at the rate (1 − ratio) and are cross-faded with
//    sin² windows (the classic rotating-head pitch shifter). Both taps still
//    read the SAME drum, so the shared-medium architecture is preserved.
//    The reader fades between direct and shifted reading (30 ms), so switching
//    pitch/reverse on or off does not click.
//  * Position jumps (DRUM SHAKE skips/stutters) are cross-faded over 4 ms;
//    a jump requested during a running cross-fade waits until it is done.
//
//  Limitation: as in every windowed pitch shifter, large shifts on sustained
//  material produce a slight periodic modulation at the window rate.
// =============================================================================
#pragma once

#include "MagneticDrum.h"

namespace eho::dsp
{
    class HeadReader
    {
    public:
        void prepare (double sr) noexcept
        {
            sampleRate = (float) sr;
            fadeIncrement = 1.0f / (0.004f * sampleRate);
            shiftGain.setTimeConstant (sr, 0.03);
            reset();
        }

        void reset() noexcept
        {
            offNow = offPrev = pendingOffset = 0.0f;
            fade = 1.0f;
            hasPending = false;
            phase = 0.0f;
            rate = 0.0f;
            window = pendingWindow = 0.05f * sampleRate;
            shiftGain.reset (0.0f);
            gainNow = 0.0f;
        }

        /** Called every 32 samples. baseDelay = current head delay in samples. */
        void setPitch (float semitones, bool reverse, float baseDelay) noexcept
        {
            const bool active = std::abs (semitones) > 0.01f || reverse;
            shiftGain.setTarget (active ? 1.0f : 0.0f);
            if (! active && gainNow <= 0.0f)
            {
                rate = 0.0f;
                return;
            }

            float ratio = std::pow (2.0f, std::clamp (semitones, -24.0f, 24.0f) / 12.0f);
            if (reverse) ratio = -ratio;
            rate = 1.0f - ratio;   // change of the tap delay per output sample

            pendingWindow = reverse ? std::clamp (baseDelay, 0.08f * sampleRate, 0.40f * sampleRate)
                                    : 0.05f * sampleRate;
        }

        /** Requests a cross-faded jump of the read position (in samples, + = further back). */
        void requestOffset (float newOffset) noexcept
        {
            if (fade < 1.0f) { pendingOffset = newOffset; hasPending = true; return; }
            offPrev = offNow;
            offNow = newOffset;
            fade = 0.0f;
        }

        float read (const MagneticDrum& drum, int track, float delay, float minDelay, float maxDelay) const noexcept
        {
            if (fade >= 1.0f)
                return voice (drum, track, delay + offNow, minDelay, maxDelay);

            const float w = 0.5f - 0.5f * std::cos (kPi * fade);
            return voice (drum, track, delay + offPrev, minDelay, maxDelay) * (1.0f - w)
                 + voice (drum, track, delay + offNow,  minDelay, maxDelay) * w;
        }

        /** Advance one sample (after all tracks were read). */
        void advance() noexcept
        {
            if (fade < 1.0f)
            {
                fade += fadeIncrement;
                if (fade >= 1.0f)
                {
                    fade = 1.0f;
                    if (hasPending)
                    {
                        hasPending = false;
                        offPrev = offNow;
                        offNow = pendingOffset;
                        fade = 0.0f;
                    }
                }
            }

            gainNow = shiftGain.next();
            if (gainNow > 0.0f || std::abs (rate) > 0.0f)
            {
                phase += std::abs (rate) / window;
                if (phase >= 1.0f)
                {
                    phase -= std::floor (phase);
                    window = pendingWindow;   // change the window only at a wrap: no jumps
                }
            }
        }

    private:
        float voice (const MagneticDrum& drum, int track, float delay, float minDelay, float maxDelay) const noexcept
        {
            const float direct = drum.read (track, std::clamp (delay, minDelay, maxDelay));
            if (gainNow <= 0.0f)
                return direct;

            const float pA = phase;
            const float pB = pA + 0.5f >= 1.0f ? pA - 0.5f : pA + 0.5f;
            const float oA = (rate >= 0.0f ? pA : 1.0f - pA) * window;
            const float oB = (rate >= 0.0f ? pB : 1.0f - pB) * window;
            const float sA = std::sin (kPi * pA), sB = std::sin (kPi * pB);
            const float shifted = drum.read (track, std::clamp (delay + oA, minDelay, maxDelay)) * (sA * sA)
                                + drum.read (track, std::clamp (delay + oB, minDelay, maxDelay)) * (sB * sB);
            return direct + gainNow * (shifted - direct);
        }

        float sampleRate = 48000.0f, fadeIncrement = 0.005f;
        float offNow = 0.0f, offPrev = 0.0f, pendingOffset = 0.0f, fade = 1.0f;
        bool  hasPending = false;
        float phase = 0.0f, rate = 0.0f, window = 2400.0f, pendingWindow = 2400.0f;
        OnePoleSmoother shiftGain;
        float gainNow = 0.0f;
    };
}
