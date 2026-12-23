// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/params/ParameterIDs.h
//
//  STABLE parameter identifiers.
//  These strings are stored in DAW sessions, automation lanes and presets.
//  NEVER rename or reuse an ID. New parameters get new IDs (and the version
//  hint of the phase in which they were introduced).
// =============================================================================
#pragma once

#include <juce_core/juce_core.h>

namespace eho::ids
{
    /** Version hint passed to juce::ParameterID (required by AU/VST3 hosts to
        order parameters consistently across plugin versions). */
    constexpr int kPhase1 = 1;

    // ---- Playback heads (index 1..4) ----------------------------------------
    inline juce::String headTime     (int head)  { return "head" + juce::String (head) + "_time"; }
    inline juce::String headLevel    (int head)  { return "head" + juce::String (head) + "_level"; }
    inline juce::String headPan      (int head)  { return "head" + juce::String (head) + "_pan"; }
    inline juce::String headFeedback (int head)  { return "head" + juce::String (head) + "_fb"; }
    inline juce::String headEnabled  (int head)  { return "head" + juce::String (head) + "_on"; }

    // ---- Magnetic drum / mechanics ------------------------------------------
    inline const juce::String drumSpeed      { "drum_speed" };

    // ---- Feedback ------------------------------------------------------------
    inline const juce::String feedbackMaster { "fb_master" };

    // ---- Operating mode ------------------------------------------------------
    inline const juce::String mode           { "mode" };

    // ---- Master section ------------------------------------------------------
    inline const juce::String inputGain      { "in_gain" };
    inline const juce::String outputGain     { "out_gain" };
    inline const juce::String mix            { "mix" };
    inline const juce::String width          { "width" };
}
