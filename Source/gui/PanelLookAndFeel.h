// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/PanelLookAndFeel.h
//
//  Vintage instrument-panel look (v0.2). Everything is drawn as vectors, so
//  every GUI size and every display scale stays crisp:
//    - synth-style knobs: fluted black body, wide skirt with a white index
//      line and a brushed-aluminium cap,
//    - evenly spaced scales printed on the panel around each knob,
//    - amber jewel lamps (head ON buttons),
//    - chrome-ringed push buttons.
// =============================================================================
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace eho::gui
{
    /** Printed scale drawn on the panel around a knob. Labels are always
        evenly spaced over the knob's 270° travel. */
    enum class KnobScale
    {
        none,
        zeroToTen,     // 0 … 10   (relative scale, like classic synth panels)
        pan,           // L  50  C  50  R
        decibels24,    // −24 −12 0 +12 +24 (exact for linear dB ranges)
        percent100,    // 0 25 50 75 100
        percent200     // 0 50 100 150 200
    };

    namespace props
    {
        inline const juce::Identifier scale     { "eho_scale" };    // int (KnobScale)
        inline const juce::Identifier bipolar   { "eho_bipolar" };  // pointer zone starts at the centre
        inline const juce::Identifier jewel     { "eho_jewel" };    // ToggleButton drawn as jewel lamp
    }

    class PanelLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        PanelLookAndFeel();

        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                               float sliderPos, float startAngle, float endAngle, juce::Slider&) override;

        void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
        void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

        juce::Font getLabelFont (juce::Label&) override;

        void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                           int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
        juce::Font getPopupMenuFont() override;

        // ---- shared drawing helpers (also used by the editor background) ----
        static juce::Font font (float height, bool bold = false);

        /** Synth-style knob at centre c with skirt radius r, pointer angle a (0 = 12 o'clock). */
        static void drawSynthKnob (juce::Graphics&, juce::Point<float> c, float r, float angle, bool enabled);

        /** Evenly spaced ticks and labels around a knob. */
        static void drawScale (juce::Graphics&, juce::Point<float> c, float innerR, float labelR,
                               float startAngle, float endAngle, KnobScale scale, float fontHeight);

        /** Amber jewel lamp with chrome bezel; brightness 0 (off) … 1 (fully lit). */
        static void drawJewel (juce::Graphics&, juce::Rectangle<float> area, float brightness);

        /** Chrome Phillips screw. */
        static void drawScrew (juce::Graphics&, juce::Point<float> c, float r, float rotation = 0.6f);
    };
}
