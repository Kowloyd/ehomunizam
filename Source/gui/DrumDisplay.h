// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/DrumDisplay.h
//
//  Live view of the virtual drum: real rotation (from the audio engine), the
//  record head and the four playback heads at their actual positions, each
//  lighting up with its actual output level. Runs at 30 Hz, repaints only
//  itself, and reads lock-free atomics – no audio-thread synchronisation.
// =============================================================================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../dsp/DrumEchoEngine.h"

namespace eho::gui
{
    class DrumDisplay final : public juce::Component, private juce::Timer
    {
    public:
        DrumDisplay (const dsp::DrumEchoEngine& engine, juce::AudioProcessorValueTreeState& state);
        ~DrumDisplay() override;

        void paint (juce::Graphics&) override;

    private:
        void timerCallback() override;

        const dsp::DrumEchoEngine& engine;
        std::array<std::atomic<float>*, dsp::kNumHeads> headTime {}, headOn {};

        float phase = 0.0f, shake = 0.0f;
        juce::Random jitter { 99 };
        std::array<float, dsp::kNumHeads> glow {};

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumDisplay)
    };
}
