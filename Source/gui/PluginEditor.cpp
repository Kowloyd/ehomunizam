// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/PluginEditor.cpp
// =============================================================================
#include "PluginEditor.h"
#include "Palette.h"
#include "../params/ParameterIDs.h"
#include "BinaryData.h"

namespace eho::gui
{
    namespace
    {
        constexpr float kScalePresets[] = { 0.75f, 1.0f, 1.3f };
        const char* const kScaleNames[] = { "S", "M", "L" };

        // Section plates at the base size (1400 × 387)
        const juce::Rectangle<float> kLeftPlate   { 44.0f,   54.0f, 262.0f, 252.0f };
        const juce::Rectangle<float> kRightPlate  { 1114.0f, 54.0f, 242.0f, 252.0f };
        const juce::Rectangle<float> kBottomPlate { 44.0f,  312.0f, 1312.0f, 68.0f };
        constexpr float kHeadsX = 314.0f, kHeadsY = 54.0f, kHeadW = 192.0f, kHeadGap = 8.0f, kHeadH = 252.0f;
    }

    // =========================================================================
    PresetBar::PresetBar (presets::PresetManager& m) : manager (m)
    {
        prev.setComponentID ("preset_prev");
        next.setComponentID ("preset_next");
        prev.setTooltip ("Previous preset");
        next.setTooltip ("Next preset");
        prev.onClick = [this] { manager.previous(); };
        next.onClick = [this] { manager.next(); };
        addAndMakeVisible (prev);
        addAndMakeVisible (next);
        setTooltip ("Click to choose a factory preset");
        manager.addChangeListener (this);
    }

    PresetBar::~PresetBar() { manager.removeChangeListener (this); }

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

        // black window with cream text, like an engraved instrument plate
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (d.translated (0.0f, 1.5f), h * 0.12f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1a18), d.getX(), d.getY(),
                                                 colours::bezel, d.getX(), d.getBottom(), false));
        g.fillRoundedRectangle (d, h * 0.12f);
        g.setColour (colours::chromeMid.withAlpha (0.6f));
        g.drawRoundedRectangle (d, h * 0.12f, 1.0f);

        const int idx = manager.getCurrentIndex();
        const auto inner = d.reduced (h * 0.3f, h * 0.08f);
        g.setColour (colours::amber);
        g.setFont (PanelLookAndFeel::font (h * 0.30f, true));
        g.drawText (idx >= 0 ? juce::String (idx + 1).paddedLeft ('0', 3) + "  " + manager.getCategory (idx).toUpperCase()
                             : juce::String ("PRESET"),
                    inner.withHeight (inner.getHeight() * 0.42f), juce::Justification::centredLeft, true);
        g.setColour (colours::engraving);
        g.setFont (PanelLookAndFeel::font (h * 0.42f, true));
        g.drawText (idx >= 0 ? manager.getName (idx) : juce::String ("Init (default settings)"),
                    inner.withTrimmedTop (inner.getHeight() * 0.40f), juce::Justification::centredLeft, true);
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
    EhoEditor::EhoEditor (EhoAudioProcessor& p)
        : AudioProcessorEditor (p),
          processor (p),
          presetBar      (p.getPresetManager()),
          drumDisplay    (p.getEngine(), p.getState()),
          drumSpeed      (p.getState(), ids::drumSpeed, "Drum Speed", KnobScale::zeroToTen),
          outputMeter    ("OUTPUT", [&p] { return p.getEngine().getOutputPeak(); }),
          feedbackMaster (p.getState(), ids::feedbackMaster, "FB Master", KnobScale::zeroToTen),
          modeSwitch     (p.getState(), ids::mode, "Experimental", "Vintage"),
          loopLamp       ("LOOP LIMIT", [&p] { return p.getEngine().isLoopLimiting(); }),
          inputGain      (p.getState(), ids::inputGain,  "Input",     KnobScale::decibels24, Knob::Layout::horizontal),
          outputGain     (p.getState(), ids::outputGain, "Output",    KnobScale::decibels24, Knob::Layout::horizontal),
          mix            (p.getState(), ids::mix,        "Dry / Wet", KnobScale::percent100, Knob::Layout::horizontal),
          width          (p.getState(), ids::width,      "Width",     KnobScale::percent200, Knob::Layout::horizontal)
    {
        setLookAndFeel (&lookAndFeel);

        logo = juce::ImageCache::getFromMemory (BinaryData::logo_ivory_png, BinaryData::logo_ivory_pngSize);

        addAndMakeVisible (presetBar);

        for (int i = 0; i < 3; ++i)
        {
            auto* b = sizeButtons.add (new juce::TextButton (kScaleNames[i]));
            b->setComponentID (juce::String ("size_") + kScaleNames[i]);
            b->setTooltip ("Interface size");
            b->onClick = [this, i] { setScalePreset (kScalePresets[i]); };
            addAndMakeVisible (b);
        }

        addAndMakeVisible (drumDisplay);
        addAndMakeVisible (drumSpeed);

        for (int h = 1; h <= dsp::kNumHeads; ++h)
            addAndMakeVisible (heads.add (new HeadModule (p.getState(), p.getEngine(), h)));

        addAndMakeVisible (outputMeter);
        addAndMakeVisible (feedbackMaster);
        addAndMakeVisible (modeSwitch);
        addAndMakeVisible (loopLamp);
        modeSwitch.onChange = [this] (int) { renderBackground(); repaint(); };   // ceiling caption follows the mode

        for (auto* k : { &inputGain, &outputGain, &mix, &width })
            addAndMakeVisible (k);

        // ---- size handling --------------------------------------------------------
        setResizable (true, true);
        setResizeLimits (juce::roundToInt (kBaseWidth * 0.7f), juce::roundToInt (kBaseHeight * 0.7f),
                         kBaseWidth * 2, kBaseHeight * 2);
        if (auto* c = getConstrainer())
            c->setFixedAspectRatio ((double) kBaseWidth / (double) kBaseHeight);

        const int savedWidth = processor.getSavedEditorWidth();
        const int w = savedWidth > 0 ? juce::jlimit (juce::roundToInt (kBaseWidth * 0.7f), kBaseWidth * 2, savedWidth)
                                     : kBaseWidth;
        setSize (w, juce::roundToInt ((float) w * kBaseHeight / kBaseWidth));

        startTimerHz (30);
    }

    EhoEditor::~EhoEditor()
    {
        stopTimer();
        setLookAndFeel (nullptr);
    }

    void EhoEditor::timerCallback()
    {
        for (auto* h : heads) h->tick();
        outputMeter.tick();
        loopLamp.tick();
    }

    juce::Rectangle<int> EhoEditor::scaled (float x, float y, float w, float h) const
    {
        const float s = scale();
        return juce::Rectangle<float> (x * s, y * s, w * s, h * s).toNearestInt();
    }

    void EhoEditor::setScalePreset (float factor)
    {
        setSize (juce::roundToInt (kBaseWidth * factor), juce::roundToInt (kBaseHeight * factor));
    }

    void EhoEditor::updateSizeButtons()
    {
        for (int i = 0; i < sizeButtons.size(); ++i)
            sizeButtons[i]->setToggleState (std::abs (scale() - kScalePresets[i]) < 0.02f, juce::dontSendNotification);
    }

    // -------------------------------------------------------------------------
    void EhoEditor::resized()
    {
        processor.setSavedEditorWidth (getWidth());

        // top bar
        presetBar.setBounds (scaled (150.0f, 9.0f, 400.0f, 34.0f));
        for (int i = 0; i < sizeButtons.size(); ++i)
            sizeButtons[i]->setBounds (scaled (1262.0f + (float) i * 31.0f, 14.0f, 28.0f, 24.0f));
        updateSizeButtons();

        // left: magnetic drum
        drumDisplay.setBounds (scaled (50.0f, 76.0f, 150.0f, 150.0f));
        drumSpeed.setBounds   (scaled (198.0f, 92.0f, 106.0f, 132.0f));

        // centre: heads
        for (int i = 0; i < heads.size(); ++i)
            heads[i]->setBounds (scaled (kHeadsX + (float) i * (kHeadW + kHeadGap), kHeadsY, kHeadW, kHeadH));

        // right: output + feedback
        outputMeter.setBounds    (scaled (1146.0f, 78.0f, 178.0f, 64.0f));
        feedbackMaster.setBounds (scaled (1122.0f, 148.0f, 108.0f, 110.0f));
        modeSwitch.setBounds     (scaled (1240.0f, 150.0f, 104.0f, 96.0f));
        loopLamp.setBounds       (scaled (1146.0f, 260.0f, 60.0f, 40.0f));

        // bottom: master strip aligned to the head columns
        Knob* master[] = { &inputGain, &outputGain, &mix, &width };
        for (int i = 0; i < 4; ++i)
            master[i]->setBounds (scaled (kHeadsX + (float) i * (kHeadW + kHeadGap) + 14.0f, 314.0f, 170.0f, 64.0f));

        renderBackground();
    }

    // -------------------------------------------------------------------------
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
        auto S = [s] (juce::Rectangle<float> r) { return juce::Rectangle<float> (r.getX() * s, r.getY() * s, r.getWidth() * s, r.getHeight() * s); };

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

        // ---- logo + nameplate -----------------------------------------------------------------
        if (logo.isValid())
        {
            // logo on its own small black badge (the ivory logo needs a dark ground)
            const float lh = 30.0f * s;
            const float lw = lh * (float) logo.getWidth() / (float) logo.getHeight();
            const auto badge = juce::Rectangle<float> (46.0f * s, 8.0f * s, lw + 14.0f * s, 36.0f * s);
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRect (badge.translated (0.0f, 2.0f * s));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1f1d1b), badge.getX(), badge.getY(),
                                                     colours::bezel, badge.getX(), badge.getBottom(), false));
            g.fillRect (badge);
            g.setColour (colours::chromeMid.withAlpha (0.5f));
            g.drawRect (badge, 1.0f);
            g.drawImage (logo, juce::Rectangle<float> (lw, lh).withCentre (badge.getCentre()), juce::RectanglePlacement::stretchToFit);
        }

        const auto plateName = S ({ 585.0f, 8.0f, 230.0f, 36.0f });
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRect (plateName.translated (0.0f, 2.0f * s));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1f1d1b), plateName.getX(), plateName.getY(),
                                                 colours::bezel, plateName.getX(), plateName.getBottom(), false));
        g.fillRect (plateName);
        g.setColour (colours::chromeMid.withAlpha (0.5f));
        g.drawRect (plateName, 1.0f);
        PanelLookAndFeel::drawScrew (g, { plateName.getX() + 9.0f * s, plateName.getCentreY() }, 3.6f * s);
        PanelLookAndFeel::drawScrew (g, { plateName.getRight() - 9.0f * s, plateName.getCentreY() }, 3.6f * s, 1.3f);
        g.setColour (colours::engraving);
        g.setFont (PanelLookAndFeel::font (22.0f * s, false).withExtraKerningFactor (0.16f));
        g.drawText ("EHOMUNIZAM", plateName.reduced (18.0f * s, 0.0f), juce::Justification::centred, false);

        g.setColour (colours::bezel.withAlpha (0.85f));
        g.setFont (PanelLookAndFeel::font (10.0f * s, true).withExtraKerningFactor (0.3f));
        g.drawText ("MAGNETIC DRUM ECHO", S ({ 840.0f, 14.0f, 300.0f, 24.0f }), juce::Justification::centredLeft, false);

        // ---- painted module plates -----------------------------------------------------------------
        auto plate = [&] (juce::Rectangle<float> r, const juce::String& title, const juce::String& code)
        {
            const auto a = S (r);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillRect (a.translated (1.5f * s, 2.5f * s));
            g.setGradientFill (juce::ColourGradient (colours::plateLight, a.getRight(), a.getY(),
                                                     colours::plateDark, a.getX(), a.getBottom(), false));
            g.fillRect (a);
            // fine paint texture
            juce::Random grain ((juce::int64) (r.getX() * 31.0f + r.getY()));
            for (int i = 0; i < (int) (a.getWidth() * a.getHeight() / (60.0f * s * s)); ++i)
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
            g.drawText (title, juce::Rectangle<float> (a.getX() + 18.0f * s, a.getY() + 4.0f * s, 200.0f * s, 16.0f * s),
                        juce::Justification::centredLeft, false);
            if (code.isNotEmpty())
            {
                g.setFont (PanelLookAndFeel::font (7.5f * s, true));
                g.setColour (colours::engravingDim);
                g.drawText (code, juce::Rectangle<float> (a.getRight() - 118.0f * s, a.getY() + 4.0f * s, 100.0f * s, 14.0f * s),
                            juce::Justification::centredRight, false);
            }
        };

        plate (kLeftPlate,  "MAGNETIC DRUM", "EHM-D1  0101");
        plate (kRightPlate, "FEEDBACK",      "EHM-F1  0105");
        for (int i = 0; i < dsp::kNumHeads; ++i)
            plate ({ kHeadsX + (float) i * (kHeadW + kHeadGap), kHeadsY, kHeadW, kHeadH }, "HEAD " + juce::String (i + 1), {});
        plate (kBottomPlate, {}, "EHM-M1  0106");

        g.setColour (colours::engraving);
        g.setFont (PanelLookAndFeel::font (10.5f * s, true).withExtraKerningFactor (0.14f));
        g.drawText ("MASTER", S ({ 62.0f, 312.0f, 200.0f, 68.0f }), juce::Justification::centredLeft, false);

        // Loop ceiling caption – reflects what the engine really does in each mode.
        const bool experimental = modeSwitch.getSelectedIndex() == 1;
        g.setFont (PanelLookAndFeel::font (8.0f * s, true));
        g.setColour (colours::engravingDim);
        g.drawText ("LOOP CEILING", S ({ 1228.0f, 252.0f, 128.0f, 14.0f }), juce::Justification::centred, false);
        g.setColour (experimental ? colours::amberLit : colours::engraving);
        g.setFont (PanelLookAndFeel::font (10.0f * s, true));
        g.drawText (experimental ? "120 %  SELF-OSC" : "95 %  SAFE", S ({ 1228.0f, 266.0f, 128.0f, 16.0f }),
                    juce::Justification::centred, false);
    }

    void EhoEditor::paint (juce::Graphics& g)
    {
        if (background.isValid())
            g.drawImage (background, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
        else
            g.fillAll (colours::frame);
    }
}
