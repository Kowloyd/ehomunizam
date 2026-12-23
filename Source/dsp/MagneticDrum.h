// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/dsp/MagneticDrum.h
//
//  The shared virtual magnetic medium.
//
//  Physical picture
//  ----------------
//  A real drum echo has ONE rotating magnetic drum, ONE record head and several
//  playback heads mounted at fixed angles around the circumference. Every
//  playback head reads the same magnetised track; a head's delay is the time
//  the drum needs to carry a point of the track from the record head to that
//  playback head:
//
//        delay_h = angularDistance_h / angularVelocity
//
//  In this model the drum surface is represented as a circular buffer that is
//  written at the audio sample rate by the record head. A playback head's
//  "position" is expressed as its nominal delay at nominal drum speed, so
//  changing the drum speed scales every head's delay together, exactly as on
//  the hardware. During a speed change the read positions move relative to the
//  written material, which produces the characteristic pitch bend; at a new
//  steady speed the pitch returns to normal (recording and playback happen at
//  the same surface speed), again as on the real machine.
//
//  One track per audio channel (mono = 1 track, stereo = 2 parallel tracks on
//  the same drum, sharing rotation, heads and mechanics).
//
//  Limitation (documented): the record head writes at a constant sample rate
//  instead of re-sampling to the surface speed. For steady speeds this is
//  exactly equivalent; during fast speed changes the transient pitch contour
//  is a close approximation rather than an exact integral of the rotation.
// =============================================================================
#pragma once

#include "DspCommon.h"
#include <vector>

namespace eho::dsp
{
    class MagneticDrum
    {
    public:
        static constexpr int kMaxTracks = 2;

        /** Allocates the medium. Call from prepareToPlay only (allocates). */
        void prepare (int numTracksToUse, double sampleRate, double maxDelaySeconds)
        {
            numTracks = std::clamp (numTracksToUse, 1, kMaxTracks);
            const auto needed = (uint32_t) std::ceil (maxDelaySeconds * sampleRate) + 16u;
            size = nextPowerOfTwo (needed);
            mask = size - 1;
            data.assign ((size_t) size * (size_t) numTracks, 0.0f);
            writeIndex = 0;
        }

        void clear() noexcept
        {
            std::fill (data.begin(), data.end(), 0.0f);
            writeIndex = 0;
        }

        int      getNumTracks() const noexcept     { return numTracks; }
        uint32_t getSize() const noexcept          { return size; }

        /** Largest delay (in samples) that can be read safely with 4-point interpolation. */
        float getMaxReadDelay() const noexcept     { return (float) size - 8.0f; }
        /** Smallest safe delay: the newest sample written is at delay 1; Hermite
            needs one sample "in the future" of the read position, so we keep a margin. */
        static constexpr float kMinReadDelay = 4.0f;

        /** Record head: magnetise the current position of the given track. */
        void write (int track, float value) noexcept
        {
            data[(size_t) track * size + writeIndex] = value;
        }

        /** What is magnetised at the record head right now: the material written
            one full revolution ago (used by FREEZE, which keeps it unchanged). */
        float peekAtRecordHead (int track) const noexcept
        {
            return data[(size_t) track * size + writeIndex];
        }

        /** Rotate the drum by one sample (after all tracks have been written). */
        void advance() noexcept                     { writeIndex = (writeIndex + 1) & mask; }

        /** Playback head: read the track `delaySamples` behind the record head
            with 4-point Hermite interpolation. delaySamples must be within
            [kMinReadDelay, getMaxReadDelay()]. */
        float read (int track, float delaySamples) const noexcept
        {
            const float* t   = data.data() + (size_t) track * size;
            // Position of the sample written `delay` samples ago. Computed in
            // double precision: with float, the fraction would be quantised to
            // ~1/64 sample on a 4-second drum, audible in slow pitch glides.
            const double pos  = (double) writeIndex - (double) delaySamples;
            const double fl   = std::floor (pos);
            const float  frac = (float) (pos - fl);
            const auto   i0   = (uint32_t) ((int64_t) fl & (int64_t) mask);

            const float xm1 = t[(i0 - 1u) & mask];
            const float x0  = t[i0];
            const float x1  = t[(i0 + 1u) & mask];
            const float x2  = t[(i0 + 2u) & mask];
            return hermite4 (xm1, x0, x1, x2, frac);
        }

    private:
        std::vector<float> data;
        uint32_t size = 0, mask = 0, writeIndex = 0;
        int numTracks = 1;
    };
}
