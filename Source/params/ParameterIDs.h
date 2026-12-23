// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/params/ParameterIDs.h
//
//  STABLE parameter identifiers.
//  These strings are stored in DAW sessions, automation lanes and presets.
//  NEVER rename or reuse an ID. New parameters get new IDs (and the version
//  hint of the release in which they were introduced).
// =============================================================================
#pragma once

#include <juce_core/juce_core.h>

namespace eho::ids
{
    /** Version hints passed to juce::ParameterID (AU/VST3 hosts use them to
        order parameters consistently across plugin versions). */
    constexpr int kPhase1 = 1;   // v0.1 / v0.2
    constexpr int kV1     = 2;   // v1.0 (Phases 2–6)

    // ---- Playback heads (index 1..4) ----------------------------------------
    inline juce::String head (int h, const char* field) { return "head" + juce::String (h) + "_" + field; }

    inline juce::String headTime      (int h)  { return head (h, "time"); }
    inline juce::String headLevel     (int h)  { return head (h, "level"); }
    inline juce::String headPan       (int h)  { return head (h, "pan"); }
    inline juce::String headFeedback  (int h)  { return head (h, "fb"); }
    inline juce::String headEnabled   (int h)  { return head (h, "on"); }
    // v1.0
    inline juce::String headPitch     (int h)  { return head (h, "pitch"); }
    inline juce::String headHighPass  (int h)  { return head (h, "hp"); }
    inline juce::String headLowPass   (int h)  { return head (h, "lp"); }
    inline juce::String headModDepth  (int h)  { return head (h, "mod"); }
    inline juce::String headCrossFeed (int h)  { return head (h, "xfb"); }
    inline juce::String headRoute     (int h)  { return head (h, "route"); }
    inline juce::String headSync      (int h)  { return head (h, "sync"); }

    // ---- Magnetic drum ---------------------------------------------------------
    inline const juce::String drumSpeed      { "drum_speed" };
    inline const juce::String drive          { "drive" };
    inline const juce::String saturation     { "saturation" };
    inline const juce::String hysteresis     { "hysteresis" };
    inline const juce::String degradation    { "degradation" };
    inline const juce::String wear           { "wear" };
    inline const juce::String noise          { "noise" };

    // ---- Mechanics ---------------------------------------------------------------
    inline const juce::String wow            { "wow" };
    inline const juce::String flutter        { "flutter" };
    inline const juce::String drift          { "drift" };
    inline const juce::String mechNoise      { "mech_noise" };

    // ---- Feedback ------------------------------------------------------------------
    inline const juce::String feedbackMaster { "fb_master" };
    inline const juce::String feedbackTone   { "fb_tone" };
    inline const juce::String feedbackDrive  { "fb_drive" };
    inline const juce::String freeze         { "freeze" };
    inline const juce::String reverse        { "reverse" };

    // ---- Operating mode / quality ------------------------------------------------------
    inline const juce::String mode           { "mode" };
    inline const juce::String oversampling   { "oversampling" };
    inline const juce::String limiter        { "limiter" };

    // ---- Master section ----------------------------------------------------------------
    inline const juce::String inputGain      { "in_gain" };
    inline const juce::String outputGain     { "out_gain" };
    inline const juce::String mix            { "mix" };
    inline const juce::String width          { "width" };

    // ---- DRUM SHAKE --------------------------------------------------------------------
    inline const juce::String shake          { "shake" };            // the button itself (automatable)
    inline const juce::String shakeIntensity { "shake_intensity" };
    inline const juce::String shakeSpeed     { "shake_speed" };
    inline const juce::String shakeChaos     { "shake_chaos" };
    inline const juce::String shakeDuration  { "shake_duration" };
    inline const juce::String shakeRecovery  { "shake_recovery" };
    inline const juce::String shakeResponse  { "shake_response" };
    inline const juce::String shakeMode      { "shake_mode" };
    inline const juce::String shakeRetrigger { "shake_retrig" };
    inline const juce::String shakeSensitivity { "shake_sens" };

    // ---- Tempo / MIDI --------------------------------------------------------------------
    inline const juce::String tempo          { "tempo" };
    inline const juce::String tempoSource    { "tempo_source" };
    inline const juce::String midiOut        { "midi_out" };

    // ---- RANDOM ----------------------------------------------------------------------------
    inline const juce::String randomGo       { "random_go" };        // trigger (automatable)
    inline const juce::String randomMode     { "random_mode" };
}
