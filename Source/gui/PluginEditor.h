// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/PluginEditor.h
//
//  3U instrument-panel editor (v0.2). Designed at 1400 × 387 (19" × 3U) and
//  scaled proportionally; S / M / L presets plus free corner resizing.
// =============================================================================
#pragma once

#include "../PluginProcessor.h"
#include "PanelLookAndFeel.h"
#include "Controls.h"
#include "Instruments.h"
#include "HeadModule.h"
#include "DrumDisplay.h"

namespace eho::gui
{
    // -------------------------------------------------------------------------
    /** Preset selector: ◀ [category / name] ▶ ; click the name for the full,
        categorised list. */
    class PresetBar final : public juce::Component, public juce::SettableTooltipClient, private juce::ChangeListener
    {
    public:
        explicit PresetBar (presets::PresetManager&);
        ~PresetBar() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override { repaint(); }
        juce::Rectangle<int> displayArea() const;

        presets::PresetManager& manager;
        juce::TextButton prev { "<" }, next { ">" };
    };

    // -------------------------------------------------------------------------
    class EhoEditor final : public juce::AudioProcessorEditor, private juce::Timer
    {
    public:
        static constexpr int kBaseWidth  = 1400;
        static constexpr int kBaseHeight = 387;

        explicit EhoEditor (EhoAudioProcessor&);
        ~EhoEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        void timerCallback() override;
        float scale() const noexcept { return (float) getWidth() / (float) kBaseWidth; }
        juce::Rectangle<int> scaled (float x, float y, float w, float h) const;
        void renderBackground();
        void setScalePreset (float factor);
        void updateSizeButtons();

        EhoAudioProcessor& processor;
        PanelLookAndFeel lookAndFeel;     // must outlive every child component
        juce::TooltipWindow tooltips { this, 600 };

        juce::Image background, logo;

        PresetBar presetBar;
        juce::OwnedArray<juce::TextButton> sizeButtons;

        DrumDisplay drumDisplay;
        Knob drumSpeed;

        juce::OwnedArray<HeadModule> heads;

        VuMeter outputMeter;
        Knob feedbackMaster;
        ToggleSwitch modeSwitch;
        IndicatorLamp loopLamp;

        Knob inputGain, outputGain, mix, width;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EhoEditor)
    };
}
