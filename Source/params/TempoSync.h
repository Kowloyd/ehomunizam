// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/params/TempoSync.h
//
//  Musical delay divisions for host / internal / MIDI-clock synchronisation.
//  The order of this list is stored in sessions: only ever APPEND to it.
// =============================================================================
#pragma once

#include <juce_core/juce_core.h>

namespace eho::sync
{
    /** Choice index 0 = Free (milliseconds). */
    inline const juce::StringArray& divisionNames()
    {
        static const juce::StringArray names {
            "Free",
            "1/1", "1/2", "1/4", "1/8", "1/16", "1/32",
            "1/1 D", "1/2 D", "1/4 D", "1/8 D", "1/16 D", "1/32 D",
            "1/1 T", "1/2 T", "1/4 T", "1/8 T", "1/16 T", "1/32 T"
        };
        return names;
    }

    /** Length of a division in quarter notes (0 for Free). */
    inline double divisionInBeats (int index) noexcept
    {
        if (index <= 0 || index > 18) return 0.0;
        static constexpr double straight[] = { 4.0, 2.0, 1.0, 0.5, 0.25, 0.125 };
        const int group = (index - 1) / 6;            // 0 straight, 1 dotted, 2 triplet
        const double base = straight[(index - 1) % 6];
        return group == 0 ? base : (group == 1 ? base * 1.5 : base * 2.0 / 3.0);
    }

    /** Delay in ms for a division at a tempo, clamped to the 1 … 2000 ms head range. */
    inline float divisionToMs (int index, double bpm) noexcept
    {
        const double beats = divisionInBeats (index);
        if (beats <= 0.0 || bpm <= 0.0) return 0.0f;
        return (float) juce::jlimit (1.0, 2000.0, beats * 60000.0 / bpm);
    }
}
