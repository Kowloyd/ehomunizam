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
        /** 30 Hz: meter + synced-time display. */
        void tick();

    private:
        void updateEnabledLook();

        std::atomic<float>* syncParam = nullptr;
        int lastSync = -1;
        juce::ToggleButton onButton { "ON" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAttachment;
        VuMeter meter;
        Knob time, level, pan, feedback;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeadModule)
    };

    // -------------------------------------------------------------------------
    /** Second page of a head: sync, feedback route, pitch, filters, modulation
        depth and cross feedback. */
    class HeadDetailModule final : public juce::Component
    {
    public:
        HeadDetailModule (juce::AudioProcessorValueTreeState& state, int headNumber);
        void resized() override;

    private:
        juce::ComboBox syncBox, routeBox;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> syncAttachment, routeAttachment;
        Knob pitch, modDepth, highPass, lowPass, crossFeed;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeadDetailModule)
    };
}
