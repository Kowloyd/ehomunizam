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

    /** Cached raw parameter pointers, resolved once. Reading them is lock-free
        (std::atomic<float>) and therefore safe on the audio thread. */
    class ParameterSnapshot
    {
    public:
        explicit ParameterSnapshot (juce::AudioProcessorValueTreeState& state);

        /** Fills an engine parameter struct from the current parameter values. */
        void read (dsp::EngineParameters& out) const noexcept;

    private:
        struct Head { std::atomic<float>* time; std::atomic<float>* level; std::atomic<float>* pan;
                      std::atomic<float>* fb;   std::atomic<float>* on; };

        std::array<Head, dsp::kNumHeads> heads {};
        std::atomic<float>* drumSpeed = nullptr;
        std::atomic<float>* fbMaster  = nullptr;
        std::atomic<float>* mode      = nullptr;
        std::atomic<float>* inGain    = nullptr;
        std::atomic<float>* outGain   = nullptr;
        std::atomic<float>* mix       = nullptr;
        std::atomic<float>* width     = nullptr;
    };
}
