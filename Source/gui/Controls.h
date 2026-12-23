// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/Controls.h
//
//  Reusable controls, each permanently attached to a real plugin parameter.
//  Every control carries its parameter ID as componentID, so automated tests
//  can find and operate it exactly like a user would.
// =============================================================================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PanelLookAndFeel.h"

namespace eho::gui
{
    // -------------------------------------------------------------------------
    /** Synth-style knob with a printed scale and a caption. The caption shows
        the control's name; while the mouse is over the knob or it is being
        turned it shows the exact value. Double-click the caption to type a
        value, double-click the knob to return to the default. */
    class Knob final : public juce::Component
    {
    public:
        enum class Layout { vertical, horizontal };

        Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
              const juce::String& caption, KnobScale scale, Layout layout = Layout::vertical);

        void resized() override;
        void mouseEnter (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseDown (const juce::MouseEvent&) override;

        juce::Slider& getSlider() noexcept { return slider; }
        const juce::String& getParameterID() const noexcept { return parameterID; }

        /** Text shown instead of the name (e.g. the synced division "1/8 D");
            empty = show the name. */
        void setOverrideText (const juce::String& text);

        /** Right-click handler (the editor uses it for MIDI Learn). */
        std::function<void (Knob&)> onRightClick;
        /** The label that accepts typed values (used by tests). */
        juce::Label&  getEditableLabel() noexcept { return layout == Layout::vertical ? caption : value; }

    private:
        void refreshText();

        const Layout layout;
        const juce::String name, parameterID;
        juce::String overrideText;
        juce::Slider slider;
        juce::Label  caption, value;
        bool hovering = false, dragging = false;
        juce::RangedAudioParameter* parameter = nullptr;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
    };

    // -------------------------------------------------------------------------
    /** Bat-handle toggle switch for a two-state choice parameter
        (up = index 1, down = index 0). Undoable, automatable. */
    class ToggleSwitch final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        ToggleSwitch (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                      const juce::String& upLabel, const juce::String& downLabel);

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;

        std::function<void (int)> onChange;
        int getSelectedIndex() const noexcept { return selected; }

    private:
        std::unique_ptr<juce::ParameterAttachment> attachment;
        juce::String up, down;
        int selected = 0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToggleSwitch)
    };

    // -------------------------------------------------------------------------
    /** The large DRUM SHAKE switch. Pressing it sets the automatable "shake"
        parameter for as long as it is held (the engine's trigger mode decides
        what press and release mean: momentary, toggle or one-shot). It lights
        up with the real disturbance level of the engine. */
    class ShakeButton final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        ShakeButton (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                     std::function<float()> levelSource);

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void tick();

        bool isHeldDown() const noexcept { return held; }
        bool isOn() const noexcept       { return paramOn; }

    private:
        std::unique_ptr<juce::ParameterAttachment> attachment;
        std::function<float()> level;
        float glow = 0.0f;
        bool held = false, paramOn = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ShakeButton)
    };
}
