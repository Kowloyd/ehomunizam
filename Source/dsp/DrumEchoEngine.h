// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/dsp/DrumEchoEngine.h
//
//  The complete echo engine (Phases 1–4). Deliberately independent of JUCE so
//  that it can be unit-tested and benchmarked on its own (tests/EngineTests.cpp).
//
//  Signal flow (per sample, per track):
//
//   in ─► input gain ─┬──────────────────────────────────────────────────► dry ─┐
//                     │                                                          │
//                     └─► (+) ─► RECORD CHAIN ─► (+ hiss) ─► FREEZE ─► [ drum ]  │
//                          ▲     pre-emphasis,              gate        │││││    │
//                          │     hysteresis + saturation          4 playback     │
//                          │     (oversampled), DC block           heads         │
//                          │                                          │          │
//                          │   HEAD: dual-pickup reader (pitch / reverse / shake │
//                          │   jumps) ◄ wow · flutter · drift · shake jitter     │
//                          │   → dropouts → gap loss → head bump → de-emphasis   │
//                          │   → user HP / LP                                    │
//                          │                                          │          │
//                          │   FEEDBACK MATRIX: per head send (own track) and    │
//                          │   cross send (other track), routed through the      │
//                          │   feedback path of any head                         │
//                          │   → loop-gain ceiling (Vintage 0.95 / Exp. 1.20)    │
//                          │   → loop HP/LP (mode · tone · degradation)          │
//                          └── loop drive / protection (soft knee)               │
//                                                                                │
//   heads × level ─► pan ─► Σ ─► + mechanical noise ─► width ─► wet protection   │
//                                                     │                          │
//                                               dry / wet mix ◄──────────────────┘
//                                                     │
//                                     output gain ─► limiter ─► guard ─► out
// =============================================================================
#pragma once

#include "MagneticDrum.h"
#include "MagneticModel.h"
#include "Mechanics.h"
#include "DrumShake.h"
#include "HeadReader.h"
#include <array>
#include <atomic>

namespace eho::dsp
{
    constexpr int kNumHeads = 4;

    enum class OperatingMode : int { vintage = 0, experimental = 1 };
    enum class Wear : int { fresh = 0, aged = 1, worn = 2 };

    /** Plain parameter snapshot, filled once per block by the processor.
        The defaults here are NEUTRAL (transparent): every Phase 2–4 feature is
        off, so the Phase-1 tests keep measuring the bare drum. The plugin's own
        parameter defaults (ParameterLayout.cpp) are the musical ones. */
    struct EngineParameters
    {
        // ---- Phase 1 --------------------------------------------------------------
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

        // ---- per head (Phase 3 / 4) -----------------------------------------------
        std::array<float, kNumHeads> headPitch         { 0.0f, 0.0f, 0.0f, 0.0f };          // semitones
        std::array<float, kNumHeads> headHighPassHz    { 20.0f, 20.0f, 20.0f, 20.0f };      // 20 = off
        std::array<float, kNumHeads> headLowPassHz     { 20000.0f, 20000.0f, 20000.0f, 20000.0f };   // 20000 = off
        std::array<float, kNumHeads> headModDepth      { 1.0f, 1.0f, 1.0f, 1.0f };          // 0..2 (× wow/flutter/drift)
        std::array<float, kNumHeads> headCrossFeedback { 0.0f, 0.0f, 0.0f, 0.0f };          // 0..1 (to the other track)
        std::array<int,   kNumHeads> headRoute         { 0, 1, 2, 3 };                      // feedback path used (head index)

        // ---- magnetic model (Phase 2) ------------------------------------------------
        float driveDb     = 0.0f;      // 0..18
        float saturation  = 0.0f;      // 0..1
        float hysteresis  = 0.0f;      // 0..1
        float degradation = 0.0f;      // 0..1  (HF loss per pass + head gap loss)
        float noise       = 0.0f;      // 0..1  (magnetic hiss)
        Wear  wear        = Wear::fresh;

        // ---- mechanics (Phase 3) --------------------------------------------------------
        float wow = 0.0f, flutter = 0.0f, drift = 0.0f, mechanicalNoise = 0.0f;   // 0..1

        // ---- loop (Phase 4) --------------------------------------------------------------
        float feedbackTone  = 0.0f;    // −1 (dark) … +1 (bright)
        float feedbackDrive = 0.0f;    // 0..1 (loop saturation)
        bool  freeze        = false;
        bool  reverse       = false;

        // ---- quality ----------------------------------------------------------------------
        int   oversampling  = 1;       // 1, 2, 4
        bool  limiter       = false;

        // ---- DRUM SHAKE (Phase 3) -----------------------------------------------------------
        float shakeIntensity = 0.6f, shakeSpeed = 0.5f, shakeChaos = 0.5f;   // 0..1
        ShakeSettings shake;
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

        // ---- DRUM SHAKE trigger (call between process() calls, audio thread) ----
        void pressShake (float velocity) noexcept    { shakeEnvelope.press (velocity); }
        void releaseShake() noexcept                 { shakeEnvelope.release(); }

        // ---- Thread-safe read-outs for the GUI (written by the audio thread) ----
        float getDrumPhase() const noexcept                 { return drumPhase.load (std::memory_order_relaxed); }
        float getHeadPeak (int head) const noexcept         { return headPeak[(size_t) head].load (std::memory_order_relaxed); }
        float getCurrentDrumSpeed() const noexcept          { return currentSpeed.load (std::memory_order_relaxed); }
        float getOutputPeak() const noexcept                { return outputPeak.load (std::memory_order_relaxed); }
        bool  isLoopLimiting() const noexcept               { return loopLimiting.load (std::memory_order_relaxed); }
        /** DRUM SHAKE disturbance during the last block (0 … 1). */
        float getShakeLevel() const noexcept                { return shakeLevel.load (std::memory_order_relaxed); }
        /** Output-limiter gain reduction during the last block (dB, ≤ 0). */
        float getLimiterReductionDb() const noexcept        { return limiterReduction.load (std::memory_order_relaxed); }

        double getSampleRate() const noexcept               { return sampleRate; }
        int    getNumTracks() const noexcept                { return drum.getNumTracks(); }
        /** Length of the drum circumference in seconds (= loop length while frozen). */
        double getDrumCircumferenceSeconds() const noexcept { return (double) drum.getSize() / sampleRate; }

        static constexpr float kNominalRevolutionSeconds = 2.4f;

        /** Maximum rate of change of any head delay, in samples per sample
            (bounds the transient pitch to 0.25× … 1.75× during time/speed
            changes). DRUM SHAKE temporarily loosens this limit. */
        static constexpr float kMaxDelaySlew = 0.75f;

    private:
        struct ModeTargets { float lowPassHz, highPassHz, loopGainCeiling; };
        static ModeTargets targetsFor (OperatingMode m) noexcept;
        void updateCoefficients (float drumSpeed) noexcept;

        double sampleRate = 48000.0;
        int numTracks = 2, numOutputs = 2;

        MagneticDrum drum;

        // ---- per head ------------------------------------------------------------------
        std::array<OnePoleSmoother, kNumHeads> timeMs, timeMs2, level, feedback, enable, panL, panR, panSide,
                                               crossFeedback, modDepth, highPassHz, lowPassHz, dropDip;
        std::array<float, kNumHeads> delaySamples {}, pitch {};
        std::array<int,   kNumHeads> route { 0, 1, 2, 3 };
        std::array<HeadReader, kNumHeads> readers;
        std::array<ShakeHeadEvents, kNumHeads> shakeEvents;
        std::array<DropoutGenerator, kNumHeads> dropouts;
        std::array<HeadColour, kNumHeads> colours;
        std::array<std::array<HeadChannel, MagneticDrum::kMaxTracks>, kNumHeads> channels;      // playback chain
        std::array<std::array<HeadChannel, MagneticDrum::kMaxTracks>, kNumHeads> feedbackPaths; // routed feedback filters

        // ---- global smoothers -----------------------------------------------------------------
        OnePoleSmoother speed, fbMaster, inGain, outGain, dryGain, wetGain, width,
                        loopLpCoeff, loopHpCoeff, loopCeiling,
                        drive, saturation, hysteresis, degradation, noise, wearAmount,
                        wow, flutter, drift, mechNoiseLevel, fbTone, fbDrive, freezeGain,
                        shakeIntensity, shakeSpeed, shakeChaos;

        float modeLowPassHz = 4500.0f, modeHighPassHz = 80.0f;
        bool  reverseOn = false, limiterOn = false;
        float osLatency = 0.0f, hissAmplitude = 0.0f, emphasisCoeff = 0.3f;

        std::array<OnePoleLowPass,  MagneticDrum::kMaxTracks> loopLowPass;
        std::array<OnePoleHighPass, MagneticDrum::kMaxTracks> loopHighPass;
        std::array<RecordChain,     MagneticDrum::kMaxTracks> recordChains;
        std::array<TransportModulation, MagneticDrum::kMaxTracks> transport;
        std::array<OnePoleLowPass,  MagneticDrum::kMaxTracks> hissShaping;
        MechanicalNoise mechanicalNoise;
        FastRandom noiseRng;

        // ---- DRUM SHAKE --------------------------------------------------------------------------
        ShakeEnvelope shakeEnvelope;
        SmoothNoise shakeNoise;
        FastRandom shakeRng;
        float shakeLfoPhase = 0.0f;

        // ---- output limiter -------------------------------------------------------------------------
        float limiterGain = 1.0f, limiterRelease = 0.001f;

        int coefficientCounter = 0;
        double phaseAccumulator = 0.0;

        std::atomic<float> drumPhase { 0.0f }, currentSpeed { 1.0f }, outputPeak { 0.0f },
                           shakeLevel { 0.0f }, limiterReduction { 0.0f };
        std::atomic<bool>  loopLimiting { false };
        std::array<std::atomic<float>, kNumHeads> headPeak {};
    };
}
