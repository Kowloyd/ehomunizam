// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/PluginEditor.cpp
// =============================================================================
#include "PluginEditor.h"
#include "Palette.h"
#include "../params/ParameterIDs.h"
#include "../params/TempoSync.h"
#include "BinaryData.h"

namespace eho::gui
{
    namespace
    {
        using R = juce::Rectangle<float>;

        constexpr float kScalePresets[] = { 0.75f, 1.0f, 1.3f };
        const char* const kScaleNames[] = { "S", "M", "L" };
        const char* const kPageNames[]  = { "DRUM", "HEADS", "MAGNETIC", "SHAKE / MIDI" };

        constexpr float kHeadsX = 314.0f, kHeadsY = 54.0f, kHeadW = 192.0f, kHeadGap = 8.0f, kHeadH = 252.0f;
        const R kBottomPlate { 44.0f, 312.0f, 1312.0f, 68.0f };

        R headColumn (int i) { return { kHeadsX + (float) i * (kHeadW + kHeadGap), kHeadsY, kHeadW, kHeadH }; }

        struct Plate { int page; R area; const char* title; const char* code; };
        const Plate kPlates[] = {
            { 0, { 44.0f, 54.0f, 262.0f, 252.0f },   "MAGNETIC DRUM",         "EHM-D1  0101" },
            { 0, { 1114.0f, 54.0f, 242.0f, 252.0f }, "FEEDBACK",              "EHM-F1  0105" },
            { 1, { 44.0f, 54.0f, 262.0f, 252.0f },   "LOOP",                  "EHM-L1  0201" },
            { 1, { 1114.0f, 54.0f, 242.0f, 252.0f }, "TEMPO",                 "EHM-T1  0205" },
            { 2, { 44.0f, 54.0f, 378.0f, 252.0f },   "MAGNETIC MEDIUM",       "EHM-M2  0301" },
            { 2, { 430.0f, 54.0f, 438.0f, 252.0f },  "MECHANICS",             "EHM-K1  0302" },
            { 2, { 876.0f, 54.0f, 480.0f, 252.0f },  "QUALITY & PROTECTION",  "EHM-Q1  0303" },
            { 3, { 44.0f, 54.0f, 656.0f, 252.0f },   "DRUM SHAKE",            "EHM-S1  0401" },
            { 3, { 708.0f, 54.0f, 322.0f, 252.0f },  "RANDOM  ·  LOCKS",      "EHM-R1  0402" },
            { 3, { 1038.0f, 54.0f, 318.0f, 252.0f }, "MIDI",                  "EHM-X1  0403" },
        };

        struct Engraving { int page; R area; const char* text; };
        const Engraving kEngravings[] = {
            { 1, { 1240.0f, 76.0f, 104.0f, 16.0f }, "SOURCE" },
            { 2, { 300.0f, 214.0f, 110.0f, 16.0f }, "WEAR" },
            { 2, { 892.0f, 80.0f, 150.0f, 16.0f },  "OVERSAMPLING" },
            { 3, { 390.0f, 74.0f, 140.0f, 16.0f },  "TRIGGER MODE" },
            { 3, { 390.0f, 214.0f, 140.0f, 16.0f }, "MIDI TRIGGER" },
            { 3, { 722.0f, 214.0f, 140.0f, 16.0f }, "MIDI TRIGGER" },
            { 3, { 1052.0f, 80.0f, 96.0f, 22.0f },  "MIDI OUT" },
        };

        const juce::Identifier kFontProperty { "eho_font" };
    }

    // =========================================================================
    PresetBar::PresetBar (presets::PresetManager& m, presets::UserPresetStore& u) : manager (m), user (u)
    {
        prev.setComponentID ("preset_prev");
        next.setComponentID ("preset_next");
        prev.setTooltip ("Previous factory preset");
        next.setTooltip ("Next factory preset");
        prev.onClick = [this] { manager.previous(); };
        next.onClick = [this] { manager.next(); };
        addAndMakeVisible (prev);
        addAndMakeVisible (next);
        setTooltip ("Click to choose one of the 100 factory presets");
        manager.addChangeListener (this);
        user.addChangeListener (this);
    }

    PresetBar::~PresetBar()
    {
        manager.removeChangeListener (this);
        user.removeChangeListener (this);
    }

    juce::Rectangle<int> PresetBar::displayArea() const
    {
        const int h = getHeight();
        return getLocalBounds().reduced (h + h / 4, 0);
    }

    void PresetBar::resized()
    {
        const int h = getHeight();
        prev.setBounds (getLocalBounds().removeFromLeft (h).reduced (h / 10));
        next.setBounds (getLocalBounds().removeFromRight (h).reduced (h / 10));
    }

    void PresetBar::paint (juce::Graphics& g)
    {
        const auto d = displayArea().toFloat();
        const float h = d.getHeight();

        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (d.translated (0.0f, 1.5f), h * 0.12f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1a18), d.getX(), d.getY(),
                                                 colours::bezel, d.getX(), d.getBottom(), false));
        g.fillRoundedRectangle (d, h * 0.12f);
        g.setColour (colours::chromeMid.withAlpha (0.6f));
        g.drawRoundedRectangle (d, h * 0.12f, 1.0f);

        juce::String top = "PRESET", bottom = "Init (default settings)";
        const int idx = manager.getCurrentIndex();
        if (idx >= 0)
        {
            top = juce::String (idx + 1).paddedLeft ('0', 3) + "  " + manager.getCategory (idx).toUpperCase();
            bottom = manager.getName (idx);
        }
        else if (user.getCurrentSlot() >= 0)
        {
            top = "USER " + juce::String (user.getCurrentSlot() + 1).paddedLeft ('0', 2);
            bottom = user.getName (user.getCurrentSlot());
        }

        const auto inner = d.reduced (h * 0.3f, h * 0.08f);
        g.setColour (colours::amber);
        g.setFont (PanelLookAndFeel::font (h * 0.30f, true));
        g.drawText (top, inner.withHeight (inner.getHeight() * 0.42f), juce::Justification::centredLeft, true);
        g.setColour (colours::engraving);
        g.setFont (PanelLookAndFeel::font (h * 0.42f, true));
        g.drawText (bottom, inner.withTrimmedTop (inner.getHeight() * 0.40f), juce::Justification::centredLeft, true);
    }

    void PresetBar::mouseDown (const juce::MouseEvent& e)
    {
        if (! displayArea().contains (e.getPosition()))
            return;

        juce::PopupMenu menu;
        for (auto& category : manager.getCategories())
        {
            juce::PopupMenu sub;
            for (int i = 0; i < manager.getNumPresets(); ++i)
                if (manager.getCategory (i) == category)
                    sub.addItem (i + 1, juce::String (i + 1).paddedLeft ('0', 3) + "  " + manager.getName (i),
                                 true, i == manager.getCurrentIndex());
            menu.addSubMenu (category, sub);
        }

        juce::Component::SafePointer<PresetBar> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [safe] (int result)
                            {
                                if (safe != nullptr && result > 0)
                                    safe->manager.load (result - 1);
                            });
    }

    // =========================================================================
    //  Building helpers
    // =========================================================================
    juce::Component& EhoEditor::parentFor (int page)
    {
        if (page >= 0 && page < kNumPages)
            return *pages[(size_t) page];
        return *this;
    }

    template <typename T>
    T* EhoEditor::place (int page, std::unique_ptr<T> c, juce::Rectangle<float> base)
    {
        T* raw = c.get();
        parentFor (page).addAndMakeVisible (raw);
        owned.add (c.release());
        placed.push_back ({ raw, base });
        return raw;
    }

    Knob* EhoEditor::addKnob (int page, const juce::String& id, const juce::String& caption, KnobScale scaleType,
                              juce::Rectangle<float> base, Knob::Layout layout)
    {
        auto* k = place (page, std::make_unique<Knob> (processor.getState(), id, caption, scaleType, layout), base);
        k->onRightClick = [this] (Knob& knob) { showMidiLearnMenu (knob); };
        return k;
    }

    juce::ComboBox* EhoEditor::addCombo (int page, const juce::String& id, juce::Rectangle<float> base)
    {
        auto* box = place (page, std::make_unique<juce::ComboBox>(), base);
        box->setComponentID (id);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.getState().getParameter (id)))
            box->addItemList (choice->choices, 1);
        comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.getState(), id, *box));
        return box;
    }

    juce::ToggleButton* EhoEditor::addJewel (int page, const juce::String& id, const juce::String& text, juce::Rectangle<float> base)
    {
        auto* b = place (page, std::make_unique<juce::ToggleButton> (text), base);
        b->setComponentID (id);
        if (id.isNotEmpty() && processor.getState().getParameter (id) != nullptr)
            buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                processor.getState(), id, *b));
        return b;
    }

    juce::Label* EhoEditor::addLabel (int page, const juce::String& text, juce::Rectangle<float> base, float fontSize,
                                      juce::Justification just, bool amber)
    {
        auto* l = place (page, std::make_unique<juce::Label> (juce::String(), text), base);
        l->setJustificationType (just);
        l->setInterceptsMouseClicks (false, false);
        l->setColour (juce::Label::textColourId, amber ? colours::amberLit : colours::engraving);
        l->getProperties().set (kFontProperty, fontSize);
        l->setMinimumHorizontalScale (0.7f);
        return l;
    }

    juce::TextButton* EhoEditor::addButton (int page, const juce::String& text, const juce::String& componentId,
                                            juce::Rectangle<float> base, std::function<void()> onClick)
    {
        auto* b = place (page, std::make_unique<juce::TextButton> (text), base);
        b->setComponentID (componentId);
        b->onClick = std::move (onClick);
        return b;
    }

    // =========================================================================
    //  Construction
    // =========================================================================
    EhoEditor::EhoEditor (EhoAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        logo = juce::ImageCache::getFromMemory (BinaryData::logo_ivory_png, BinaryData::logo_ivory_pngSize);

        for (auto& page : pages)
        {
            page = std::make_unique<juce::Component>();
            page->setInterceptsMouseClicks (false, true);   // transparent: only its children take clicks
            addChildComponent (page.get());
        }

        buildTopBar();
        buildDrumPage();
        buildHeadsPage();
        buildMagneticPage();
        buildShakeMidiPage();
        buildMasterStrip();

        // ---- size handling ----------------------------------------------------------
        setResizable (true, true);
        setResizeLimits (juce::roundToInt (kBaseWidth * 0.7f), juce::roundToInt (kBaseHeight * 0.7f),
                         kBaseWidth * 2, kBaseHeight * 2);
        if (auto* c = getConstrainer())
            c->setFixedAspectRatio ((double) kBaseWidth / (double) kBaseHeight);

        const int savedWidth = processor.getSavedEditorWidth();
        const int w = savedWidth > 0 ? juce::jlimit (juce::roundToInt (kBaseWidth * 0.7f), kBaseWidth * 2, savedWidth)
                                     : kBaseWidth;
        setPage (juce::jlimit (0, kNumPages - 1, processor.getSavedEditorPage()));
        setSize (w, juce::roundToInt ((float) w * kBaseHeight / kBaseWidth));

        startTimerHz (30);
    }

    EhoEditor::~EhoEditor()
    {
        stopTimer();
        processor.getMidiMapping().cancelLearn();
        setLookAndFeel (nullptr);
    }

    // ---- top bar ------------------------------------------------------------------------
    void EhoEditor::buildTopBar()
    {
        presetBar = place (-1, std::make_unique<PresetBar> (processor.getPresetManager(), processor.getUserPresets()),
                           R (110.0f, 9.0f, 360.0f, 34.0f));

        auto* user = addButton (-1, "USER", "user_presets", R (474.0f, 13.0f, 50.0f, 26.0f), [this] { showUserPresetMenu(); });
        user->setTooltip ("20 user preset slots: save, load, rename, clear");

        for (int i = 0; i < kNumPages; ++i)
        {
            auto* b = addButton (-1, kPageNames[i], "page_" + juce::String (i),
                                 R (734.0f + (float) i * 80.0f, 13.0f, 76.0f, 26.0f), [this, i] { setPage (i); });
            pageButtons.add (b);
        }

        midiLamp = place (-1, std::make_unique<IndicatorLamp> ("MIDI", [this]
        {
            const auto now = processor.getMidiActivity();
            const bool active = now != lastMidiActivity;
            lastMidiActivity = now;
            return active;
        }), R (1056.0f, 6.0f, 34.0f, 40.0f));

        syncLamp = place (-1, std::make_unique<IndicatorLamp> ("SYNC", [this]
        {
            const auto origin = processor.getTempoOrigin();
            return origin == EhoAudioProcessor::TempoOrigin::midiClock
                || (origin == EhoAudioProcessor::TempoOrigin::host && processor.isHostPlaying());
        }), R (1092.0f, 6.0f, 34.0f, 40.0f));

        tempoLabel       = addLabel (-1, "120.0 BPM", R (1130.0f, 10.0f, 128.0f, 17.0f), 13.0f, juce::Justification::centredLeft, true);
        tempoOriginLabel = addLabel (-1, "INTERNAL",  R (1130.0f, 27.0f, 128.0f, 14.0f), 9.5f);
        learnLabel       = addLabel (-1, "",          R (534.0f, 44.0f, 520.0f, 10.0f), 8.5f, juce::Justification::centred, true);

        for (int i = 0; i < 3; ++i)
        {
            auto* b = addButton (-1, kScaleNames[i], juce::String ("size_") + kScaleNames[i],
                                 R (1262.0f + (float) i * 31.0f, 14.0f, 28.0f, 24.0f),
                                 [this, i] { setScalePreset (kScalePresets[i]); });
            b->setTooltip ("Interface size");
            sizeButtons.add (b);
        }
    }

    // ---- page 0: DRUM --------------------------------------------------------------------
    void EhoEditor::buildDrumPage()
    {
        drumDisplay = place (0, std::make_unique<DrumDisplay> (processor.getEngine(), processor.getState()),
                             R (50.0f, 76.0f, 150.0f, 150.0f));
        addKnob (0, ids::drumSpeed, "Drum Speed", KnobScale::zeroToTen, R (198.0f, 92.0f, 106.0f, 132.0f));

        for (int h = 1; h <= dsp::kNumHeads; ++h)
            heads.add (place (0, std::make_unique<HeadModule> (processor.getState(), processor.getEngine(), h), headColumn (h - 1)));
        for (auto* head : heads)
            for (auto* c : head->getChildren())
                if (auto* k = dynamic_cast<Knob*> (c))
                    k->onRightClick = [this] (Knob& knob) { showMidiLearnMenu (knob); };

        outputMeter = place (0, std::make_unique<VuMeter> ("OUTPUT", [this] { return processor.getEngine().getOutputPeak(); }),
                             R (1146.0f, 78.0f, 178.0f, 64.0f));
        addKnob (0, ids::feedbackMaster, "FB Master", KnobScale::zeroToTen, R (1122.0f, 148.0f, 108.0f, 110.0f));
        modeSwitch = place (0, std::make_unique<ToggleSwitch> (processor.getState(), ids::mode, "Experimental", "Vintage"),
                            R (1240.0f, 150.0f, 104.0f, 96.0f));
        modeSwitch->onChange = [this] (int) { renderBackground(); repaint(); };
        loopLamp = place (0, std::make_unique<IndicatorLamp> ("LOOP LIMIT", [this] { return processor.getEngine().isLoopLimiting(); }),
                          R (1146.0f, 260.0f, 60.0f, 40.0f));
    }

    // ---- page 1: HEADS -------------------------------------------------------------------
    void EhoEditor::buildHeadsPage()
    {
        addKnob (1, ids::feedbackTone,  "FB Tone",  KnobScale::none,      R (56.0f, 78.0f, 116.0f, 118.0f));
        addKnob (1, ids::feedbackDrive, "FB Drive", KnobScale::zeroToTen, R (176.0f, 78.0f, 116.0f, 118.0f));
        addJewel (1, ids::freeze,  "FREEZE",  R (60.0f, 208.0f, 110.0f, 20.0f))->setTooltip ("Record head off: the drum keeps turning and the heads replay what is on it");
        addJewel (1, ids::reverse, "REVERSE", R (178.0f, 208.0f, 110.0f, 20.0f))->setTooltip ("All heads read the drum backwards (dual-pickup reverse)");
        freezeInfo = addLabel (1, "", R (56.0f, 236.0f, 240.0f, 28.0f), 8.0f);

        for (int h = 1; h <= dsp::kNumHeads; ++h)
        {
            auto* d = place (1, std::make_unique<HeadDetailModule> (processor.getState(), h), headColumn (h - 1));
            for (auto* c : d->getChildren())
                if (auto* k = dynamic_cast<Knob*> (c))
                    k->onRightClick = [this] (Knob& knob) { showMidiLearnMenu (knob); };
        }

        addKnob (1, ids::tempo, "Int. Tempo", KnobScale::none, R (1124.0f, 76.0f, 110.0f, 120.0f));
        addCombo (1, ids::tempoSource, R (1240.0f, 96.0f, 104.0f, 22.0f));
        addButton (1, "TAP", "tap_tempo", R (1240.0f, 132.0f, 104.0f, 34.0f), [this] { processor.tapTempo(); })
            ->setTooltip ("Tap at least twice: sets the internal tempo and switches the source to Internal");
        tempoInUseLabel = addLabel (1, "", R (1124.0f, 204.0f, 224.0f, 18.0f), 10.5f, juce::Justification::centredLeft, true);
        addLabel (1, "Heads set to a division on this page follow this tempo.",
                  R (1124.0f, 226.0f, 224.0f, 30.0f), 8.0f);
    }

    // ---- page 2: MAGNETIC ------------------------------------------------------------------
    void EhoEditor::buildMagneticPage()
    {
        addKnob (2, ids::drive,       "Drive",       KnobScale::zeroToTen, R (56.0f, 74.0f, 118.0f, 112.0f));
        addKnob (2, ids::saturation,  "Saturation",  KnobScale::zeroToTen, R (174.0f, 74.0f, 118.0f, 112.0f));
        addKnob (2, ids::hysteresis,  "Hysteresis",  KnobScale::zeroToTen, R (292.0f, 74.0f, 118.0f, 112.0f));
        addKnob (2, ids::degradation, "Degradation", KnobScale::zeroToTen, R (56.0f, 188.0f, 118.0f, 112.0f));
        addKnob (2, ids::noise,       "Noise",       KnobScale::zeroToTen, R (174.0f, 188.0f, 118.0f, 112.0f));
        addCombo (2, ids::wear, R (300.0f, 236.0f, 110.0f, 22.0f))->setTooltip ("NEW stable · AGED moderate wear · WORN pronounced wear, noise and dropouts");

        addKnob (2, ids::wow,       "Wow",        KnobScale::zeroToTen, R (442.0f, 84.0f, 104.0f, 150.0f));
        addKnob (2, ids::flutter,   "Flutter",    KnobScale::zeroToTen, R (548.0f, 84.0f, 104.0f, 150.0f));
        addKnob (2, ids::drift,     "Drift",      KnobScale::zeroToTen, R (654.0f, 84.0f, 104.0f, 150.0f));
        addKnob (2, ids::mechNoise, "Mech Noise", KnobScale::zeroToTen, R (760.0f, 84.0f, 104.0f, 150.0f));

        addCombo (2, ids::oversampling, R (892.0f, 100.0f, 150.0f, 22.0f))
            ->setTooltip ("Oversampling of the nonlinear record stage (hysteresis + saturation)");
        addJewel (2, ids::limiter, "OUTPUT LIMITER", R (892.0f, 150.0f, 170.0f, 20.0f))
            ->setTooltip ("Zero-latency peak limiter, ceiling -1 dBFS");
        limiterLabel = addLabel (2, "", R (892.0f, 178.0f, 200.0f, 18.0f), 10.0f, juce::Justification::centredLeft, true);
        addLabel (2, "Oversampling runs only the hysteresis and saturation at 2x / 4x; echo times are compensated. "
                     "The limiter only acts above -1 dBFS and adds no latency. Wear adds wow, flutter, noise, "
                     "high-frequency loss and dropouts on top of the knobs.",
                  R (1080.0f, 80.0f, 262.0f, 160.0f), 9.0f, juce::Justification::topLeft);
    }

    // ---- page 3: SHAKE / MIDI -----------------------------------------------------------------
    void EhoEditor::buildShakeMidiPage()
    {
        addKnob (3, ids::shakeIntensity, "Intensity", KnobScale::zeroToTen, R (56.0f, 74.0f, 104.0f, 112.0f));
        addKnob (3, ids::shakeSpeed,     "Speed",     KnobScale::zeroToTen, R (160.0f, 74.0f, 104.0f, 112.0f));
        addKnob (3, ids::shakeChaos,     "Chaos",     KnobScale::zeroToTen, R (264.0f, 74.0f, 104.0f, 112.0f));
        addKnob (3, ids::shakeDuration,  "Duration",  KnobScale::none,      R (56.0f, 188.0f, 104.0f, 112.0f));
        addKnob (3, ids::shakeRecovery,  "Recovery",  KnobScale::none,      R (160.0f, 188.0f, 104.0f, 112.0f));
        addKnob (3, ids::shakeResponse,  "Response",  KnobScale::none,      R (264.0f, 188.0f, 104.0f, 112.0f));
        addCombo (3, ids::shakeMode, R (390.0f, 94.0f, 140.0f, 22.0f))
            ->setTooltip ("Momentary: while held · Toggle: press on / press off · One-Shot: DURATION");
        addJewel (3, ids::shakeRetrigger, "RETRIGGER", R (390.0f, 128.0f, 140.0f, 20.0f))
            ->setTooltip ("A new trigger restarts a running disturbance");
        addKnob (3, ids::shakeSensitivity, "MIDI Sens.", KnobScale::zeroToTen, R (560.0f, 74.0f, 124.0f, 124.0f));
        shakeTriggerLabel = addLabel (3, "", R (390.0f, 234.0f, 140.0f, 20.0f), 10.5f, juce::Justification::centredLeft, true);
        addButton (3, "LEARN", "learn_shake", R (540.0f, 232.0f, 90.0f, 24.0f),
                   [this] { processor.getMidiMapping().beginLearn (midi::MidiMapping::kLearnShake); })
            ->setTooltip ("Next MIDI note or CC received becomes the DRUM SHAKE trigger");

        const auto& sections = random::RandomEngine::sectionNames();
        for (int i = 0; i < sections.size(); ++i)
        {
            const float x = i < 5 ? 722.0f : 872.0f;
            const float y = 80.0f + 24.0f * (float) (i < 5 ? i : i - 5);
            auto* b = addJewel (3, juce::String(), sections[i].toUpperCase(), R (x, y, 140.0f, 18.0f));
            b->setComponentID ("lock_" + juce::String (i));
            b->setTooltip ("Lock: RANDOM leaves this section unchanged");
            b->onClick = [this, i, b] { processor.getRandomEngine().setLocked (i, b->getToggleState()); };
            lockButtons.add (b);
        }
        seedLabel = addLabel (3, "", R (722.0f, 196.0f, 296.0f, 16.0f), 9.5f);
        randomTriggerLabel = addLabel (3, "", R (722.0f, 234.0f, 180.0f, 20.0f), 10.5f, juce::Justification::centredLeft, true);
        addButton (3, "LEARN", "learn_random", R (920.0f, 232.0f, 96.0f, 24.0f),
                   [this] { processor.getMidiMapping().beginLearn (midi::MidiMapping::kLearnRandom); })
            ->setTooltip ("Next MIDI note or CC received becomes the RANDOM trigger");

        addCombo (3, ids::midiOut, R (1150.0f, 80.0f, 192.0f, 22.0f))
            ->setTooltip ("Echo Notes: one note per head at its delay · Shake Notes · MIDI Clock (24 ppq)");
        addLabel (3, "MIDI IN: right-click any knob for MIDI Learn / Forget. DRUM SHAKE and RANDOM have their own "
                     "triggers (left). MIDI clock is used when the tempo source is MIDI Clock.\n\n"
                     "MIDI OUT needs a host that routes MIDI from audio effects (e.g. Reaper, Bitwig, Cubase).",
                  R (1052.0f, 112.0f, 292.0f, 150.0f), 9.0f, juce::Justification::topLeft);
    }

    // ---- master strip (always visible) ---------------------------------------------------------
    void EhoEditor::buildMasterStrip()
    {
        addKnob (-1, ids::inputGain,  "Input",     KnobScale::decibels24, R (128.0f, 314.0f, 150.0f, 64.0f), Knob::Layout::horizontal);
        addKnob (-1, ids::outputGain, "Output",    KnobScale::decibels24, R (284.0f, 314.0f, 150.0f, 64.0f), Knob::Layout::horizontal);
        addKnob (-1, ids::mix,        "Dry / Wet", KnobScale::percent100, R (440.0f, 314.0f, 150.0f, 64.0f), Knob::Layout::horizontal);
        addKnob (-1, ids::width,      "Width",     KnobScale::percent200, R (596.0f, 314.0f, 150.0f, 64.0f), Knob::Layout::horizontal);

        addButton (-1, "RANDOM", "random_button", R (760.0f, 318.0f, 96.0f, 56.0f), [this] { processor.triggerRandom(); })
            ->setTooltip ("New random configuration (mode on the right; locks on the SHAKE / MIDI page)");
        addCombo (-1, ids::randomMode, R (864.0f, 318.0f, 128.0f, 24.0f));
        randomPrev = addButton (-1, "<", "random_prev", R (864.0f, 348.0f, 40.0f, 26.0f), [this] { processor.getRandomEngine().previous(); });
        randomNext = addButton (-1, ">", "random_next", R (908.0f, 348.0f, 40.0f, 26.0f), [this] { processor.getRandomEngine().next(); });
        randomUndo = addButton (-1, "UNDO", "random_undo", R (952.0f, 348.0f, 40.0f, 26.0f), [this] { processor.getRandomEngine().undo(); });
        randomPrev->setTooltip ("Previous random result");
        randomNext->setTooltip ("Next random result");
        randomUndo->setTooltip ("Back to the settings before the last RANDOM");

        shakeButton = place (-1, std::make_unique<ShakeButton> (processor.getState(), ids::shake,
                                                                [this] { return processor.getEngine().getShakeLevel(); }),
                             R (1004.0f, 316.0f, 346.0f, 60.0f));
    }

    // =========================================================================
    //  Pages, size
    // =========================================================================
    void EhoEditor::setPage (int page)
    {
        currentPage = juce::jlimit (0, kNumPages - 1, page);
        for (int i = 0; i < kNumPages; ++i)
        {
            pages[(size_t) i]->setVisible (i == currentPage);
            if (i < pageButtons.size())
                pageButtons[i]->setToggleState (i == currentPage, juce::dontSendNotification);
        }
        processor.setSavedEditorPage (currentPage);
        renderBackground();
        repaint();
    }

    juce::Rectangle<int> EhoEditor::scaled (juce::Rectangle<float> r) const
    {
        const float s = scale();
        return juce::Rectangle<float> (r.getX() * s, r.getY() * s, r.getWidth() * s, r.getHeight() * s).toNearestInt();
    }

    void EhoEditor::setScalePreset (float factor)
    {
        setSize (juce::roundToInt (kBaseWidth * factor), juce::roundToInt (kBaseHeight * factor));
    }

    void EhoEditor::resized()
    {
        processor.setSavedEditorWidth (getWidth());
        const float s = scale();

        for (auto& page : pages)
            page->setBounds (getLocalBounds());

        for (auto& p : placed)
        {
            p.component->setBounds (scaled (p.base));
            if (auto* l = dynamic_cast<juce::Label*> (p.component))
            {
                const float size = (float) l->getProperties().getWithDefault (kFontProperty, 10.0f);
                l->setFont (PanelLookAndFeel::font (size * s, true));
            }
        }

        for (int i = 0; i < sizeButtons.size(); ++i)
            sizeButtons[i]->setToggleState (std::abs (s - kScalePresets[i]) < 0.02f, juce::dontSendNotification);

        renderBackground();
    }

    // =========================================================================
    //  Runtime
    // =========================================================================
    void EhoEditor::timerCallback()
    {
        // instruments
        for (auto* h : heads) h->tick();
        outputMeter->tick();
        loopLamp->tick();
        midiLamp->tick();
        syncLamp->tick();
        shakeButton->tick();

        // tempo read-out
        const auto origin = processor.getTempoOrigin();
        tempoLabel->setText (juce::String (processor.getTempoInUse(), 1) + " BPM", juce::dontSendNotification);
        tempoOriginLabel->setText (origin == EhoAudioProcessor::TempoOrigin::host ? "HOST TEMPO"
                                 : origin == EhoAudioProcessor::TempoOrigin::midiClock ? "MIDI CLOCK" : "INTERNAL",
                                   juce::dontSendNotification);

        // MIDI learn status
        auto& mapping = processor.getMidiMapping();
        const int learn = mapping.getLearnTarget();
        juce::String learnText;
        if (learn == midi::MidiMapping::kLearnShake)       learnText = "MIDI LEARN: press a key or move a controller for DRUM SHAKE";
        else if (learn == midi::MidiMapping::kLearnRandom) learnText = "MIDI LEARN: press a key or move a controller for RANDOM";
        else if (learn >= 0)
        {
            const auto& params = processor.getParameters();
            const auto name = juce::isPositiveAndBelow (learn, params.size()) ? params[learn]->getName (40) : juce::String();
            learnText = "MIDI LEARN: move a controller for " + name.toUpperCase();
        }
        learnLabel->setText (learnText, juce::dontSendNotification);

        // page-specific read-outs (cheap; only text)
        if (currentPage == 1)
        {
            freezeInfo->setText ("Frozen loop = drum circumference: "
                                 + juce::String (processor.getEngine().getDrumCircumferenceSeconds(), 2) + " s",
                                 juce::dontSendNotification);
            tempoInUseLabel->setText ("IN USE  " + juce::String (processor.getTempoInUse(), 1) + " BPM", juce::dontSendNotification);
        }
        else if (currentPage == 2)
        {
            limiterLabel->setText ("GAIN REDUCTION  " + juce::String (processor.getEngine().getLimiterReductionDb(), 1) + " dB",
                                   juce::dontSendNotification);
        }
        else if (currentPage == 3)
        {
            shakeTriggerLabel->setText (midi::MidiMapping::describe (mapping.getShakeNote(), mapping.getShakeCc()), juce::dontSendNotification);
            randomTriggerLabel->setText (midi::MidiMapping::describe (mapping.getRandomNote(), mapping.getRandomCc()), juce::dontSendNotification);

            auto& rnd = processor.getRandomEngine();
            seedLabel->setText ("LAST SEED " + juce::String ((juce::int64) rnd.getLastSeed())
                                + "   HISTORY " + juce::String (rnd.getHistoryPosition() + 1) + " / " + juce::String (rnd.getHistorySize()),
                                juce::dontSendNotification);
            for (int i = 0; i < lockButtons.size(); ++i)
                lockButtons[i]->setToggleState (rnd.isLocked (i), juce::dontSendNotification);
        }

        auto& rnd = processor.getRandomEngine();
        randomPrev->setEnabled (rnd.canGoBack());
        randomNext->setEnabled (rnd.canGoForward());
        randomUndo->setEnabled (rnd.canUndo());
    }

    // =========================================================================
    //  MIDI Learn menu
    // =========================================================================
    void EhoEditor::showMidiLearnMenu (Knob& knob)
    {
        auto* param = processor.getState().getParameter (knob.getParameterID());
        if (param == nullptr) return;

        auto& mapping = processor.getMidiMapping();
        const int index = param->getParameterIndex();
        const int cc = mapping.getCcForParameter (index);

        juce::PopupMenu menu;
        menu.addSectionHeader (param->getName (40));
        menu.addItem (1, "MIDI Learn");
        if (cc >= 0)
            menu.addItem (2, "Forget CC " + juce::String (cc));
        if (mapping.getLearnTarget() != midi::MidiMapping::kNone)
            menu.addItem (3, "Cancel MIDI Learn");

        juce::Component::SafePointer<EhoEditor> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&knob),
                            [safe, index] (int result)
                            {
                                if (safe == nullptr) return;
                                auto& m = safe->processor.getMidiMapping();
                                if (result == 1) m.beginLearn (index);
                                if (result == 2) m.forgetParameter (index);
                                if (result == 3) m.cancelLearn();
                            });
    }

    // =========================================================================
    //  User presets
    // =========================================================================
    void EhoEditor::showUserPresetMenu()
    {
        auto& store = processor.getUserPresets();
        store.reload();

        auto slotText = [&store] (int i)
        {
            return juce::String (i + 1).paddedLeft ('0', 2) + "  " + (store.isOccupied (i) ? store.getName (i) : juce::String ("(empty)"));
        };

        juce::PopupMenu load, save, rename, clear;
        for (int i = 0; i < presets::UserPresetStore::kNumSlots; ++i)
        {
            const bool used = store.isOccupied (i);
            load.addItem   (100 + i, slotText (i), used, i == store.getCurrentSlot());
            save.addItem   (200 + i, slotText (i));
            rename.addItem (300 + i, slotText (i), used);
            clear.addItem  (400 + i, slotText (i), used);
        }

        juce::PopupMenu menu;
        menu.addSectionHeader ("USER PRESETS (20 SLOTS)");
        menu.addSubMenu ("Load", load);
        menu.addSubMenu ("Save current sound to", save);
        menu.addSubMenu ("Rename", rename);
        menu.addSubMenu ("Clear", clear);

        juce::Component::SafePointer<EhoEditor> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetBar),
                            [safe] (int result)
                            {
                                if (safe == nullptr || result <= 0) return;
                                auto& s = safe->processor.getUserPresets();
                                const int slot = result % 100;
                                switch (result / 100)
                                {
                                    case 1:
                                        if (s.load (slot))
                                            safe->processor.getPresetManager().setCurrentIndexWithoutLoading (-1);
                                        break;
                                    case 2: safe->askForName (slot, false); break;
                                    case 3: safe->askForName (slot, true);  break;
                                    case 4: safe->confirmClear (slot);      break;
                                    default: break;
                                }
                            });
    }

    void EhoEditor::askForName (int slot, bool renaming)
    {
        auto& store = processor.getUserPresets();
        const bool occupied = store.isOccupied (slot);

        juce::String message = renaming ? "New name for user slot " + juce::String (slot + 1) + ":"
                                        : "Name for user slot " + juce::String (slot + 1) + ":";
        if (! renaming && occupied)
            message << "\n\nThis slot already holds \"" << store.getName (slot) << "\". Saving will overwrite it.";

        auto* window = new juce::AlertWindow (renaming ? "Rename user preset" : "Save user preset",
                                              message, juce::MessageBoxIconType::NoIcon, this);
        const auto suggestion = occupied ? store.getName (slot)
                                         : (processor.getPresetManager().getCurrentIndex() >= 0
                                                ? processor.getPresetManager().getName (processor.getPresetManager().getCurrentIndex()) + " (user)"
                                                : "User " + juce::String (slot + 1));
        window->addTextEditor ("name", suggestion);
        window->addButton (renaming ? "Rename" : (occupied ? "Overwrite" : "Save"), 1, juce::KeyPress (juce::KeyPress::returnKey));
        window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

        juce::Component::SafePointer<EhoEditor> safe (this);
        window->enterModalState (true, juce::ModalCallbackFunction::create ([safe, window, slot, renaming] (int result)
        {
            if (safe == nullptr || result != 1) return;
            const auto name = window->getTextEditorContents ("name");
            auto& s = safe->processor.getUserPresets();
            if (renaming)
            {
                s.rename (slot, name);
            }
            else if (s.save (slot, name))
            {
                safe->processor.getPresetManager().setCurrentIndexWithoutLoading (-1);
            }
        }), true);
    }

    void EhoEditor::confirmClear (int slot)
    {
        auto& store = processor.getUserPresets();
        auto* window = new juce::AlertWindow ("Clear user preset",
                                              "Clear slot " + juce::String (slot + 1) + " (\"" + store.getName (slot) + "\")?",
                                              juce::MessageBoxIconType::WarningIcon, this);
        window->addButton ("Clear", 1);
        window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

        juce::Component::SafePointer<EhoEditor> safe (this);
        window->enterModalState (true, juce::ModalCallbackFunction::create ([safe, slot] (int result)
        {
            if (safe != nullptr && result == 1)
                safe->processor.getUserPresets().clear (slot);
        }), true);
    }

    // =========================================================================
    //  Background (cached image, re-rendered on resize / page / mode change)
    // =========================================================================
    void EhoEditor::renderBackground()
    {
        if (getWidth() <= 0 || getHeight() <= 0)
            return;

        const float s  = scale();
        const float px = juce::jmax (1.0f, (float) juce::Component::getApproximateScaleFactorForComponent (this));
        background = juce::Image (juce::Image::RGB, juce::roundToInt ((float) getWidth() * px),
                                  juce::roundToInt ((float) getHeight() * px), true);
        juce::Graphics g (background);
        g.addTransform (juce::AffineTransform::scale (px));

        const float W = (float) getWidth(), H = (float) getHeight();
        auto S = [s] (R r) { return R (r.getX() * s, r.getY() * s, r.getWidth() * s, r.getHeight() * s); };

        // ---- sheet-metal frame, warm light from the upper right -------------------------
        g.setGradientFill (juce::ColourGradient (colours::frameLight, W, 0.0f, colours::frameDark, 0.0f, H, false));
        g.fillAll();
        juce::Random rng (7);
        for (int i = 0; i < 1400; ++i)
        {
            const float y = rng.nextFloat() * H, x = rng.nextFloat() * W;
            g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.02f + rng.nextFloat() * 0.025f));
            g.drawHorizontalLine ((int) y, x, juce::jmin (W, x + (40.0f + rng.nextFloat() * 260.0f) * s));
        }

        // ---- rack ears -----------------------------------------------------------------------
        for (const bool leftEar : { true, false })
        {
            const float earX = leftEar ? 0.0f : (float) kBaseWidth - 34.0f;
            const auto ear = S ({ earX, 0.0f, 34.0f, (float) kBaseHeight });
            g.setColour (juce::Colours::black.withAlpha (0.18f));
            g.fillRect (ear);
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.drawVerticalLine ((int) (leftEar ? ear.getRight() : ear.getX()), 0.0f, H);
            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.drawVerticalLine ((int) (leftEar ? ear.getRight() : ear.getX()) + 1, 0.0f, H);

            for (float sy : { 38.0f, 349.0f })
            {
                const auto slot = S ({ earX + 8.0f, sy - 7.0f, 18.0f, 14.0f });
                g.setColour (colours::bezel);
                g.fillRoundedRectangle (slot, 7.0f * s);
                PanelLookAndFeel::drawScrew (g, slot.getCentre(), 5.5f * s);
            }
        }

        // ---- logo badge + nameplate ------------------------------------------------------------
        if (logo.isValid())
        {
            const float lh = 30.0f * s;
            const float lw = lh * (float) logo.getWidth() / (float) logo.getHeight();
            const auto badge = R (46.0f * s, 8.0f * s, lw + 14.0f * s, 36.0f * s);
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRect (badge.translated (0.0f, 2.0f * s));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1f1d1b), badge.getX(), badge.getY(),
                                                     colours::bezel, badge.getX(), badge.getBottom(), false));
            g.fillRect (badge);
            g.setColour (colours::chromeMid.withAlpha (0.5f));
            g.drawRect (badge, 1.0f);
            g.drawImage (logo, R (lw, lh).withCentre (badge.getCentre()), juce::RectanglePlacement::stretchToFit);
        }

        const auto plateName = S ({ 534.0f, 8.0f, 190.0f, 36.0f });
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRect (plateName.translated (0.0f, 2.0f * s));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1f1d1b), plateName.getX(), plateName.getY(),
                                                 colours::bezel, plateName.getX(), plateName.getBottom(), false));
        g.fillRect (plateName);
        g.setColour (colours::chromeMid.withAlpha (0.5f));
        g.drawRect (plateName, 1.0f);
        PanelLookAndFeel::drawScrew (g, { plateName.getX() + 8.0f * s, plateName.getCentreY() }, 3.2f * s);
        PanelLookAndFeel::drawScrew (g, { plateName.getRight() - 8.0f * s, plateName.getCentreY() }, 3.2f * s, 1.3f);
        g.setColour (colours::engraving);
        g.setFont (PanelLookAndFeel::font (18.0f * s, false).withExtraKerningFactor (0.16f));
        g.drawText ("EHOMUNIZAM", plateName.reduced (16.0f * s, 0.0f).withTrimmedBottom (9.0f * s), juce::Justification::centred, false);
        g.setColour (colours::amber);
        g.setFont (PanelLookAndFeel::font (6.5f * s, true).withExtraKerningFactor (0.3f));
        g.drawText ("MAGNETIC DRUM ECHO", plateName.withTrimmedTop (24.0f * s), juce::Justification::centred, false);

        // ---- painted module plates ----------------------------------------------------------------
        auto plate = [&] (R r, const juce::String& title, const juce::String& code)
        {
            const auto a = S (r);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillRect (a.translated (1.5f * s, 2.5f * s));
            g.setGradientFill (juce::ColourGradient (colours::plateLight, a.getRight(), a.getY(),
                                                     colours::plateDark, a.getX(), a.getBottom(), false));
            g.fillRect (a);
            juce::Random grain ((juce::int64) (r.getX() * 31.0f + r.getY()));
            const int grains = (int) (r.getWidth() * r.getHeight() / 60.0f);
            for (int i = 0; i < grains; ++i)
            {
                g.setColour ((grain.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.035f));
                g.fillRect (a.getX() + grain.nextFloat() * a.getWidth(), a.getY() + grain.nextFloat() * a.getHeight(), s, s);
            }
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.drawRect (a, 1.0f);
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.drawHorizontalLine ((int) a.getY() + 1, a.getX() + 1.0f, a.getRight() - 1.0f);

            const float inset = 8.0f * s;
            for (auto p : { a.getTopLeft().translated (inset, inset), a.getTopRight().translated (-inset, inset),
                            a.getBottomLeft().translated (inset, -inset), a.getBottomRight().translated (-inset, -inset) })
                PanelLookAndFeel::drawScrew (g, p, 3.4f * s, p.x * 0.05f);

            g.setColour (colours::engraving);
            g.setFont (PanelLookAndFeel::font (10.5f * s, true).withExtraKerningFactor (0.14f));
            g.drawText (title, R (a.getX() + 18.0f * s, a.getY() + 4.0f * s, 260.0f * s, 16.0f * s), juce::Justification::centredLeft, false);
            if (code.isNotEmpty())
            {
                g.setFont (PanelLookAndFeel::font (7.5f * s, true));
                g.setColour (colours::engravingDim);
                g.drawText (code, R (a.getRight() - 118.0f * s, a.getY() + 4.0f * s, 100.0f * s, 14.0f * s),
                            juce::Justification::centredRight, false);
            }
        };

        for (auto& p : kPlates)
            if (p.page == currentPage)
                plate (p.area, p.title, p.code);

        if (currentPage == 0 || currentPage == 1)
            for (int i = 0; i < dsp::kNumHeads; ++i)
                plate (headColumn (i), "HEAD " + juce::String (i + 1) + (currentPage == 1 ? "  DETAIL" : ""), {});

        plate (kBottomPlate, {}, {});
        g.setColour (colours::engraving);
        g.setFont (PanelLookAndFeel::font (10.5f * s, true).withExtraKerningFactor (0.14f));
        g.drawText ("MASTER", S ({ 58.0f, 312.0f, 70.0f, 68.0f }), juce::Justification::centredLeft, false);

        // ---- engraved labels -------------------------------------------------------------------------
        g.setFont (PanelLookAndFeel::font (8.5f * s, true).withExtraKerningFactor (0.1f));
        g.setColour (colours::engravingDim);
        for (auto& e : kEngravings)
            if (e.page == currentPage)
                g.drawText (e.text, S (e.area), juce::Justification::centredLeft, false);

        if (currentPage == 1)
            for (int i = 0; i < dsp::kNumHeads; ++i)
            {
                const auto c = headColumn (i);
                g.drawText ("SYNC",  S ({ c.getX() + 12.0f, c.getY() + 26.0f, 48.0f, 20.0f }), juce::Justification::centredLeft, false);
                g.drawText ("ROUTE", S ({ c.getX() + 12.0f, c.getY() + 50.0f, 48.0f, 20.0f }), juce::Justification::centredLeft, false);
            }

        // Loop ceiling caption – reflects what the engine really does in each mode.
        if (currentPage == 0 && modeSwitch != nullptr)
        {
            const bool experimental = modeSwitch->getSelectedIndex() == 1;
            g.setFont (PanelLookAndFeel::font (8.0f * s, true));
            g.setColour (colours::engravingDim);
            g.drawText ("LOOP CEILING", S ({ 1228.0f, 252.0f, 128.0f, 14.0f }), juce::Justification::centred, false);
            g.setColour (experimental ? colours::amberLit : colours::engraving);
            g.setFont (PanelLookAndFeel::font (10.0f * s, true));
            g.drawText (experimental ? "120 %  SELF-OSC" : "95 %  SAFE", S ({ 1228.0f, 266.0f, 128.0f, 16.0f }),
                        juce::Justification::centred, false);
        }
    }

    void EhoEditor::paint (juce::Graphics& g)
    {
        if (background.isValid())
            g.drawImage (background, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
        else
            g.fillAll (colours::frame);
    }
}
