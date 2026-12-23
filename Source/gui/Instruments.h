// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/Instruments.h
//
//  Read-only panel instruments: VU meter and indicator lamp. They read
//  lock-free values from the audio engine; the editor drives them with one
//  30 Hz timer, and they repaint only when their reading changes.
// =============================================================================
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace eho::gui
{
    /** Moving-coil style meter with a classic VU scale (−20 … +3).
        Reference: 0 VU = −12 dBFS peak. */
    class VuMeter final : public juce::Component
    {
    public:
        VuMeter (juce::String caption, std::function<float()> linearPeakSource);

        void tick();                       // called at 30 Hz
        void paint (juce::Graphics&) override;

        float getDisplayedVu() const noexcept { return displayedVu; }

        static constexpr float kReferenceDbfs = -12.0f;

    private:
        juce::String caption;
        std::function<float()> source;
        float displayedVu = -23.0f;
    };

    /** Amber indicator lamp with a caption (not clickable). */
    class IndicatorLamp final : public juce::Component
    {
    public:
        IndicatorLamp (juce::String caption, std::function<bool()> stateSource);

        void tick();
        void paint (juce::Graphics&) override;
        float getBrightness() const noexcept { return brightness; }
        const juce::String& getCaption() const noexcept { return caption; }

    private:
        juce::String caption;
        std::function<bool()> source;
        float brightness = 0.0f;
    };
}
