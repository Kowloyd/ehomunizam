// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/dsp/DrumEchoEngine.h
//
//  The complete Phase-1 echo engine. Deliberately independent of JUCE so that
//  it can be unit-tested and benchmarked on its own (see tests/EngineTests.cpp).
//
//  Signal flow (per sample, per track):
//
//    in ─► input gain ─┬─────────────────────────────────────────► dry ─┐
//                      │                                                │
//                      └─► (+) ─► RECORD HEAD ─► [ magnetic drum ]      │
//                           ▲                         │ │ │ │           │
//                           │              playback heads 1..4          │
//                           │                         │ │ │ │           │
//                           │      Σ head × fbSend × fbMaster           │
//                           │                │                          │
//                           │   loop-gain ceiling (Safe / Experimental) │
//                           │   HP (DC / mud) ─► LP (head-gap loss)     │
//                           └──── loop protection (soft knee) ◄─┘       │
//                                                                       │
//            heads × level × enable ─► pan ─► Σ ─► width ─► wet protect │
//                                                       │               │
//                                                 dry/wet mix ◄─────────┘
//                                                       │
//                                                 output gain ─► out
// =============================================================================
#pragma once

#include "MagneticDrum.h"
#include <array>
#include <atomic>

namespace eho::dsp
{
    constexpr int kNumHeads = 4;

    enum class OperatingMode : int { vintage = 0, experimental = 1 };

    /** Plain parameter snapshot, filled once per block by the processor. */
    struct EngineParameters
    {
        std::array<float, kNumHeads> headTimeMs   { 75.0f, 150.0f, 225.0f, 300.0f };
        std::array<float, kNumHeads> headLevel    { 0.7f, 0.55f, 0.45f, 0.35f };   // 0..1
        std::array<float, kNumHeads> headPan      { -0.3f, 0.3f, -0.6f, 0.6f };    // -1..1
        std::array<float, kNumHeads> headFeedback { 0.4f, 0.0f, 0.0f, 0.0f };      // 0..1
        std::array<bool,  kNumHeads> headEnabled  { true, true, true, true };

        float feedbackMaster = 0.7f;   // 0..1
        float drumSpeed      = 1.0f;   // 0.5..2 (relative surface speed)
        float inputGainDb    = 0.0f;
        float outputGainDb   = 0.0f;
        float mix            = 0.35f;  // 0..1
        float width          = 1.0f;   // 0..2
        OperatingMode mode   = OperatingMode::vintage;
    };

    class DrumEchoEngine
    {
    public:
        static constexpr float kMaxHeadTimeMs = 2000.0f;
        static constexpr float kMinDrumSpeed  = 0.5f;
        static constexpr float kMaxDrumSpeed  = 2.0f;

        /** Allocates everything. Not real-time safe – call from prepareToPlay. */
        void prepare (double sampleRate, int numInputChannels, int numOutputChannels);

        /** Clears the drum and all filter/smoother states. */
        void reset();

        /** Sets new targets. With snap = true all smoothers jump to the targets
            (used after prepare/reset so that a session opens without glides). */
        void setParameters (const EngineParameters& p, bool snap = false) noexcept;

        /** Processes one block. Input and output pointers may alias (in-place). */
        void process (const float* const* input, float* const* output, int numSamples) noexcept;

        // ---- Thread-safe read-outs for the GUI (written by the audio thread) ----
        /** Drum angle in revolutions [0, 1). */
        float getDrumPhase() const noexcept                 { return drumPhase.load (std::memory_order_relaxed); }
        /** Peak output of each head during the last block (linear). */
        float getHeadPeak (int head) const noexcept         { return headPeak[(size_t) head].load (std::memory_order_relaxed); }
        float getCurrentDrumSpeed() const noexcept          { return currentSpeed.load (std::memory_order_relaxed); }
        /** Peak of the plugin output during the last block (linear). */
        float getOutputPeak() const noexcept                { return outputPeak.load (std::memory_order_relaxed); }
        /** True if, during the last block, the feedback loop carried signal at
            or above unity gain (self-oscillation regime) or its protection
            stage was engaged. Drives the LOOP LIMIT lamp. */
        bool  isLoopLimiting() const noexcept               { return loopLimiting.load (std::memory_order_relaxed); }

        double getSampleRate() const noexcept               { return sampleRate; }
        int    getNumTracks() const noexcept                { return drum.getNumTracks(); }

        /** Nominal duration of one drum revolution at speed 1.0, used for the
            visual rotation only. Head positions are mapped onto 300° of it. */
        static constexpr float kNominalRevolutionSeconds = 2.4f;

        /** Maximum rate of change of any head delay, in samples per sample.
            0.75 bounds the transient playback pitch to 0.25x … 1.75x during
            time/speed changes (no reverse playback, no runaway whoosh). */
        static constexpr float kMaxDelaySlew = 0.75f;

    private:
        struct ModeTargets { float lowPassHz, highPassHz, loopGainCeiling; };
        static ModeTargets targetsFor (OperatingMode m) noexcept;

        double sampleRate = 48000.0;
        int numTracks = 2, numOutputs = 2;

        MagneticDrum drum;

        // Per-head smoothers. Head time uses two cascaded one-poles (continuous
        // read-head velocity, no kinks) followed by a slew limiter on the final
        // delay in samples (the head cannot move faster than the mechanism allows).
        std::array<OnePoleSmoother, kNumHeads> timeMs, timeMs2, level, feedback, enable, panL, panR, panSide;
        std::array<float, kNumHeads> delaySamples {};

        // Global smoothers
        OnePoleSmoother speed, fbMaster, inGain, outGain, dryGain, wetGain, width,
                        loopLpCoeff, loopHpCoeff, loopCeiling;

        std::array<OnePoleLowPass,  MagneticDrum::kMaxTracks> loopLowPass;
        std::array<OnePoleHighPass, MagneticDrum::kMaxTracks> loopHighPass;

        double phaseAccumulator = 0.0;
        std::atomic<float> drumPhase { 0.0f }, currentSpeed { 1.0f }, outputPeak { 0.0f };
        std::atomic<bool>  loopLimiting { false };
        std::array<std::atomic<float>, kNumHeads> headPeak {};
    };
}
