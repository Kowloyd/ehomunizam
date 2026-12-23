// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/HeadModule.h
//
//  One playback-head module: jewel ON switch, level meter, Time, Level, Pan,
//  Feedback. The plate itself is drawn by the editor's cached background.
// =============================================================================
#pragma once

#include "Controls.h"
#include "Instruments.h"
#include "../dsp/DrumEchoEngine.h"

namespace eho::gui
{
    class HeadModule final : public juce::Component
    {
    public:
        HeadModule (juce::AudioProcessorValueTreeState& state, const dsp::DrumEchoEngine& engine, int headNumber);

        void resized() override;
        void tick() { meter.tick(); }

    private:
        void updateEnabledLook();

        juce::ToggleButton onButton { "ON" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAttachment;
        VuMeter meter;
        Knob time, level, pan, feedback;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeadModule)
    };
}
