// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/params/ParameterLayout.h
// =============================================================================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../dsp/DrumEchoEngine.h"

namespace eho
{
    /** Builds the complete, automatable parameter set for the plugin. */
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    /** Values that are not DSP parameters but steer the processor. */
    struct ControlValues
    {
        std::array<int, dsp::kNumHeads> headSync { 0, 0, 0, 0 };   // 0 = free
        float tempoBpm     = 120.0f;
        int   tempoSource  = 0;      // 0 host, 1 internal, 2 MIDI clock
        int   midiOut      = 0;      // 0 off, 1 echo notes, 2 shake notes, 3 MIDI clock
        bool  shakeButton  = false;
        bool  randomGo     = false;
    };

    /** Cached raw parameter pointers, resolved once. Reading them is lock-free
        (std::atomic<float>) and therefore safe on the audio thread. */
    class ParameterSnapshot
    {
    public:
        explicit ParameterSnapshot (juce::AudioProcessorValueTreeState& state);

        /** Fills an engine parameter struct from the current parameter values. */
        void read (dsp::EngineParameters& out) const noexcept;
        void read (ControlValues& out) const noexcept;

    private:
        struct Head
        {
            std::atomic<float>* time = nullptr;  std::atomic<float>* level = nullptr; std::atomic<float>* pan = nullptr;
            std::atomic<float>* fb = nullptr;    std::atomic<float>* on = nullptr;
            std::atomic<float>* pitch = nullptr; std::atomic<float>* hp = nullptr;    std::atomic<float>* lp = nullptr;
            std::atomic<float>* mod = nullptr;   std::atomic<float>* xfb = nullptr;   std::atomic<float>* route = nullptr;
            std::atomic<float>* sync = nullptr;
        };

        std::array<Head, dsp::kNumHeads> heads {};
        std::atomic<float>* drumSpeed = nullptr, * fbMaster = nullptr, * mode = nullptr, * inGain = nullptr,
                          * outGain = nullptr, * mix = nullptr, * width = nullptr,
                          * drive = nullptr, * saturation = nullptr, * hysteresis = nullptr, * degradation = nullptr,
                          * wear = nullptr, * noise = nullptr,
                          * wow = nullptr, * flutter = nullptr, * drift = nullptr, * mechNoise = nullptr,
                          * fbTone = nullptr, * fbDrive = nullptr, * freeze = nullptr, * reverse = nullptr,
                          * oversampling = nullptr, * limiter = nullptr,
                          * shake = nullptr, * shakeIntensity = nullptr, * shakeSpeed = nullptr, * shakeChaos = nullptr,
                          * shakeDuration = nullptr, * shakeRecovery = nullptr, * shakeResponse = nullptr,
                          * shakeMode = nullptr, * shakeRetrigger = nullptr, * shakeSensitivity = nullptr,
                          * tempo = nullptr, * tempoSource = nullptr, * midiOut = nullptr,
                          * randomGo = nullptr;
    };
}
