// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/PluginEditor.h
//
//  3U instrument-panel editor (v1.0). Designed at 1400 × 387 (19" × 3U) and
//  scaled proportionally; S / M / L presets plus free corner resizing.
//
//  Four pages share the top bar and the master strip:
//    DRUM        – drum, four heads, feedback, output     (the main page)
//    HEADS       – per-head sync, route, pitch, filters, modulation, cross
//                  feedback; loop tone/drive, freeze, reverse; tempo
//    MAGNETIC    – magnetic medium, wear, mechanics, quality & protection
//    SHAKE/MIDI  – DRUM SHAKE settings and trigger, RANDOM locks, MIDI
//  The DRUM SHAKE switch and the RANDOM controls are always visible.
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
    /** Preset selector: ◀ [number · category · name, click = menu] ▶ */
    class PresetBar final : public juce::Component, public juce::SettableTooltipClient, private juce::ChangeListener
    {
    public:
        PresetBar (presets::PresetManager&, presets::UserPresetStore&);
        ~PresetBar() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override { repaint(); }
        juce::Rectangle<int> displayArea() const;

        presets::PresetManager& manager;
        presets::UserPresetStore& user;
        juce::TextButton prev { "<" }, next { ">" };
    };

    // -------------------------------------------------------------------------
    class EhoEditor final : public juce::AudioProcessorEditor, private juce::Timer
    {
    public:
        static constexpr int kBaseWidth  = 1400;
        static constexpr int kBaseHeight = 387;
        static constexpr int kNumPages   = 4;

        explicit EhoEditor (EhoAudioProcessor&);
        ~EhoEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;

        void setPage (int page);
        int  getPage() const noexcept { return currentPage; }

        /** Right-click menu of a knob: MIDI Learn / Forget. */
        void showMidiLearnMenu (Knob&);

    private:
        // ---- building ---------------------------------------------------------
        struct Placed { juce::Component* component; juce::Rectangle<float> base; };

        juce::Component& parentFor (int page);
        template <typename T> T* place (int page, std::unique_ptr<T> c, juce::Rectangle<float> base);
        Knob* addKnob (int page, const juce::String& id, const juce::String& caption, KnobScale scale,
                       juce::Rectangle<float> base, Knob::Layout layout = Knob::Layout::vertical);
        juce::ComboBox* addCombo (int page, const juce::String& id, juce::Rectangle<float> base);
        juce::ToggleButton* addJewel (int page, const juce::String& id, const juce::String& text, juce::Rectangle<float> base);
        juce::Label* addLabel (int page, const juce::String& text, juce::Rectangle<float> base, float fontSize,
                               juce::Justification just = juce::Justification::centredLeft, bool amber = false);
        juce::TextButton* addButton (int page, const juce::String& text, const juce::String& componentId,
                                     juce::Rectangle<float> base, std::function<void()> onClick);

        void buildTopBar();
        void buildDrumPage();
        void buildHeadsPage();
        void buildMagneticPage();
        void buildShakeMidiPage();
        void buildMasterStrip();

        // ---- actions --------------------------------------------------------------
        void showUserPresetMenu();
        void askForName (int slot, bool renaming);
        void confirmClear (int slot);

        // ---- runtime ----------------------------------------------------------------
        void timerCallback() override;
        float scale() const noexcept { return (float) getWidth() / (float) kBaseWidth; }
        juce::Rectangle<int> scaled (juce::Rectangle<float> r) const;
        void renderBackground();
        void setScalePreset (float factor);

        EhoAudioProcessor& processor;
        PanelLookAndFeel lookAndFeel;     // must outlive every child component
        juce::TooltipWindow tooltips { this, 600 };

        juce::Image background, logo;
        int currentPage = 0;

        std::array<std::unique_ptr<juce::Component>, kNumPages> pages;
        std::vector<Placed> placed;
        juce::OwnedArray<juce::Component> owned;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

        // ---- components the editor talks to at runtime ------------------------------
        PresetBar* presetBar = nullptr;
        juce::Array<juce::TextButton*> pageButtons, sizeButtons;
        IndicatorLamp* midiLamp = nullptr;
        IndicatorLamp* syncLamp = nullptr;
        juce::Label* tempoLabel = nullptr;
        juce::Label* tempoOriginLabel = nullptr;
        juce::Label* learnLabel = nullptr;

        DrumDisplay* drumDisplay = nullptr;
        juce::Array<HeadModule*> heads;
        VuMeter* outputMeter = nullptr;
        ToggleSwitch* modeSwitch = nullptr;
        IndicatorLamp* loopLamp = nullptr;

        juce::Label* freezeInfo = nullptr;
        juce::Label* tempoInUseLabel = nullptr;
        juce::Label* limiterLabel = nullptr;
        juce::Label* shakeTriggerLabel = nullptr;
        juce::Label* randomTriggerLabel = nullptr;
        juce::Label* seedLabel = nullptr;
        juce::Array<juce::ToggleButton*> lockButtons;

        ShakeButton* shakeButton = nullptr;
        juce::TextButton* randomPrev = nullptr;
        juce::TextButton* randomNext = nullptr;
        juce::TextButton* randomUndo = nullptr;

        juce::uint32 lastMidiActivity = 0;
        bool midiSeen = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EhoEditor)
    };
}
