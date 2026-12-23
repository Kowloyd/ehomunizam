// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/PanelLookAndFeel.cpp
// =============================================================================
#include "PanelLookAndFeel.h"
#include "Palette.h"

namespace eho::gui
{
    namespace
    {
        juce::Point<float> polar (juce::Point<float> c, float r, float a)
        {
            return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
        }

        struct ScaleSpec { int ticks; juce::StringArray labels; };

        ScaleSpec specFor (KnobScale s, bool roomForAllNumbers)
        {
            switch (s)
            {
                case KnobScale::zeroToTen:
                    return roomForAllNumbers
                        ? ScaleSpec { 11, { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" } }
                        : ScaleSpec { 11, { "0", "2", "4", "6", "8", "10" } };
                case KnobScale::pan:         return { 11, { "L", "50", "C", "50", "R" } };
                case KnobScale::decibels24:  return { 9,  { "-24", "-12", "0", "+12", "+24" } };
                case KnobScale::percent100:  return { 11, { "0", "25", "50", "75", "100" } };
                case KnobScale::percent200:  return { 9,  { "0", "50", "100", "150", "200" } };
                case KnobScale::none:        break;
            }
            return { 0, {} };
        }
    }

    PanelLookAndFeel::PanelLookAndFeel()
    {
        setColour (juce::Label::textColourId,                 colours::engraving);
        setColour (juce::Label::textWhenEditingColourId,      colours::meterInk);
        setColour (juce::Label::backgroundWhenEditingColourId, colours::meterFace);
        setColour (juce::Label::outlineWhenEditingColourId,   colours::amber);
        setColour (juce::TextEditor::highlightColourId,       colours::amber.withAlpha (0.5f));
        setColour (juce::TextEditor::highlightedTextColourId, colours::meterInk);
        setColour (juce::CaretComponent::caretColourId,       colours::meterInk);
        setColour (juce::TextButton::textColourOffId,         colours::engraving);
        setColour (juce::TextButton::textColourOnId,          colours::meterInk);
        setColour (juce::ToggleButton::textColourId,          colours::engraving);
        setColour (juce::ComboBox::textColourId,              colours::amberLit);
        setColour (juce::ComboBox::backgroundColourId,        colours::bezel);
        setColour (juce::ComboBox::outlineColourId,           colours::chromeMid);
        setColour (juce::ComboBox::arrowColourId,             colours::amber);
        setColour (juce::AlertWindow::backgroundColourId,     colours::plateDark);
        setColour (juce::AlertWindow::textColourId,           colours::engraving);
        setColour (juce::AlertWindow::outlineColourId,        colours::chromeMid);
        setColour (juce::TextEditor::backgroundColourId,      colours::meterFace);
        setColour (juce::TextEditor::textColourId,            colours::meterInk);
        setColour (juce::TextEditor::outlineColourId,         colours::chromeMid);
        setColour (juce::PopupMenu::backgroundColourId,       colours::plateDark);
        setColour (juce::PopupMenu::textColourId,             colours::engraving);
        setColour (juce::PopupMenu::headerTextColourId,       colours::amber);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::amber);
        setColour (juce::PopupMenu::highlightedTextColourId,  colours::meterInk);
        setColour (juce::TooltipWindow::backgroundColourId,   colours::meterFace);
        setColour (juce::TooltipWindow::textColourId,         colours::meterInk);
        setColour (juce::TooltipWindow::outlineColourId,      colours::bezel);
    }

    juce::Font PanelLookAndFeel::font (float height, bool bold)
    {
        return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
    }

    // -------------------------------------------------------------------------
    void PanelLookAndFeel::drawScrew (juce::Graphics& g, juce::Point<float> c, float r, float rotation)
    {
        const auto head = juce::Rectangle<float> (2.0f * r, 2.0f * r).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (head.translated (0.0f, r * 0.25f).expanded (r * 0.1f));
        g.setGradientFill (juce::ColourGradient (colours::chromeLight, head.getX(), head.getY(),
                                                 colours::chromeDark, head.getRight(), head.getBottom(), false));
        g.fillEllipse (head);
        g.setColour (colours::chromeDark.darker (0.5f));
        const float l = r * 0.62f, w = juce::jmax (0.8f, r * 0.24f);
        g.drawLine ({ polar (c, l, rotation), polar (c, l, rotation + juce::MathConstants<float>::pi) }, w);
        g.drawLine ({ polar (c, l, rotation + juce::MathConstants<float>::halfPi),
                      polar (c, l, rotation - juce::MathConstants<float>::halfPi) }, w);
    }

    // -------------------------------------------------------------------------
    void PanelLookAndFeel::drawSynthKnob (juce::Graphics& g, juce::Point<float> c, float r, float angle, bool enabled)
    {
        // ---- shadow ------------------------------------------------------------
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (juce::Rectangle<float> (2.0f * r, 2.0f * r).withCentre (c.translated (r * 0.06f, r * 0.14f)).expanded (r * 0.05f));

        // ---- skirt -----------------------------------------------------------------
        const auto skirt = juce::Rectangle<float> (2.0f * r, 2.0f * r).withCentre (c);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3836), skirt.getX(), skirt.getY(),
                                                 colours::knobBlack, skirt.getRight(), skirt.getBottom(), false));
        g.fillEllipse (skirt);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawEllipse (skirt.reduced (0.6f), juce::jmax (0.6f, r * 0.03f));

        // white index line on the skirt
        g.setColour (enabled ? colours::engraving : colours::disabled);
        g.drawLine ({ polar (c, r * 0.70f, angle), polar (c, r * 0.97f, angle) }, juce::jmax (1.2f, r * 0.08f));

        // ---- fluted body ---------------------------------------------------------------
        const float bodyR = r * 0.68f;
        const auto body = juce::Rectangle<float> (2.0f * bodyR, 2.0f * bodyR).withCentre (c);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2a28), body.getX(), body.getY(),
                                                 juce::Colour (0xff0b0a0a), body.getRight(), body.getBottom(), false));
        g.fillEllipse (body);

        // flutes: alternating light/dark notches around the rim, rotating with the knob
        const int flutes = 24;
        for (int i = 0; i < flutes; ++i)
        {
            const float a = angle + (float) i * juce::MathConstants<float>::twoPi / (float) flutes;
            const float light = 0.5f + 0.5f * std::cos (a + 0.8f);   // light from upper left
            g.setColour (juce::Colours::white.withAlpha (0.04f + 0.12f * light));
            g.drawLine ({ polar (c, bodyR * 0.80f, a), polar (c, bodyR * 0.99f, a) }, juce::jmax (0.7f, r * 0.05f));
        }

        // ---- brushed aluminium cap --------------------------------------------------------
        const float capR = bodyR * 0.70f;
        const auto cap = juce::Rectangle<float> (2.0f * capR, 2.0f * capR).withCentre (c);
        juce::ColourGradient alu (colours::aluminium.brighter (0.3f), cap.getX(), cap.getY(),
                                  colours::chromeMid.darker (0.25f), cap.getRight(), cap.getBottom(), false);
        alu.addColour (0.5, colours::aluminium);
        g.setGradientFill (alu);
        g.fillEllipse (cap);
        // concentric machining rings
        for (int i = 1; i < 6; ++i)
        {
            g.setColour ((i % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.07f));
            g.drawEllipse (cap.reduced (capR * 0.16f * (float) i * 0.6f), 0.6f);
        }
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (cap, juce::jmax (0.6f, r * 0.03f));

        // small dot on the cap continues the index
        g.setColour (juce::Colours::black.withAlpha (enabled ? 0.65f : 0.3f));
        const auto dot = polar (c, capR * 0.62f, angle);
        g.fillEllipse (juce::Rectangle<float> (capR * 0.18f, capR * 0.18f).withCentre (dot));
    }

    // -------------------------------------------------------------------------
    void PanelLookAndFeel::drawScale (juce::Graphics& g, juce::Point<float> c, float innerR, float labelR,
                                      float startAngle, float endAngle, KnobScale scale, float fontHeight)
    {
        const auto spec = specFor (scale, labelR > 44.0f);
        if (spec.ticks < 2) return;

        // Ticks – evenly spaced
        g.setColour (colours::engraving.withAlpha (0.85f));
        for (int i = 0; i < spec.ticks; ++i)
        {
            const float a = startAngle + (endAngle - startAngle) * (float) i / (float) (spec.ticks - 1);
            const bool major = (i % ((spec.ticks - 1) / juce::jmax (1, spec.labels.size() - 1))) == 0;
            const float len = (labelR - innerR) * (major ? 0.42f : 0.26f);
            g.drawLine ({ polar (c, innerR, a), polar (c, innerR + len, a) }, major ? 1.2f : 0.8f);
        }

        // Labels – evenly spaced over the same 270°
        g.setFont (font (fontHeight, true));
        const int n = spec.labels.size();
        for (int i = 0; i < n; ++i)
        {
            const float a = startAngle + (endAngle - startAngle) * (float) i / (float) (n - 1);
            const auto p  = polar (c, labelR, a);
            g.drawText (spec.labels[i], juce::Rectangle<float> (fontHeight * 2.6f, fontHeight * 1.2f).withCentre (p),
                        juce::Justification::centred, false);
        }
    }

    void PanelLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                             float pos, float startAngle, float endAngle, juce::Slider& s)
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
        const float size  = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const auto  c     = bounds.getCentre();
        const float R     = size * 0.5f;

        const auto scale = (KnobScale) (int) s.getProperties().getWithDefault (props::scale, 0);
        const float angle = startAngle + pos * (endAngle - startAngle);

        float knobR = R * 0.92f;
        if (scale != KnobScale::none)
        {
            const float fontH = juce::jmax (6.0f, R * 0.22f);
            knobR = R * 0.56f;
            drawScale (g, c, R * 0.62f, R - fontH * 0.62f, startAngle, endAngle, scale, fontH);
        }

        drawSynthKnob (g, c, knobR, angle, s.isEnabled());
    }

    // -------------------------------------------------------------------------
    void PanelLookAndFeel::drawJewel (juce::Graphics& g, juce::Rectangle<float> area, float brightness)
    {
        const float d = juce::jmin (area.getWidth(), area.getHeight());
        const auto  ring = juce::Rectangle<float> (d, d).withCentre (area.getCentre());
        const auto  lens = ring.reduced (d * 0.17f);
        const auto  c = lens.getCentre();

        // chrome bezel
        g.setGradientFill (juce::ColourGradient (colours::chromeLight, ring.getX(), ring.getY(),
                                                 colours::chromeDark, ring.getRight(), ring.getBottom(), false));
        g.fillEllipse (ring);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (ring, 0.8f);

        if (brightness > 0.01f)
        {
            g.setColour (colours::amberLit.withAlpha (0.28f * brightness));
            g.fillEllipse (ring.expanded (d * 0.35f * brightness));
        }

        // faceted lens
        const auto base = colours::amberOff.interpolatedWith (colours::amber, brightness);
        g.setGradientFill (juce::ColourGradient (base.brighter (0.4f + 0.6f * brightness), c.x - lens.getWidth() * 0.2f, c.y - lens.getHeight() * 0.25f,
                                                 base.darker (0.5f), lens.getRight(), lens.getBottom(), true));
        g.fillEllipse (lens);
        const int facets = 8;
        for (int i = 0; i < facets; ++i)
        {
            const float a = (float) i * juce::MathConstants<float>::twoPi / (float) facets;
            g.setColour (juce::Colours::white.withAlpha (0.10f + 0.12f * brightness));
            g.drawLine ({ c, polar (c, lens.getWidth() * 0.5f, a) }, 0.6f);
        }
        if (brightness > 0.01f)
        {
            g.setColour (colours::amberLit.brighter (0.5f).withAlpha (0.85f * brightness));
            g.fillEllipse (juce::Rectangle<float> (lens.getWidth() * 0.32f, lens.getWidth() * 0.32f).withCentre (c));
        }
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillEllipse (juce::Rectangle<float> (lens.getWidth() * 0.18f, lens.getWidth() * 0.12f)
                           .withCentre ({ c.x - lens.getWidth() * 0.2f, c.y - lens.getHeight() * 0.22f }));
    }

    void PanelLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
    {
        const auto area = b.getLocalBounds().toFloat();
        const bool on   = b.getToggleState();
        const float h   = area.getHeight();

        drawJewel (g, area.withWidth (h), on ? 1.0f : 0.0f);

        g.setColour (on ? colours::engraving : (highlighted ? colours::engraving : colours::engravingDim));
        g.setFont (font (h * 0.58f, true));
        g.drawText (b.getButtonText(), area.withTrimmedLeft (h + h * 0.25f), juce::Justification::centredLeft, false);
    }

    // -------------------------------------------------------------------------
    void PanelLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                                 bool highlighted, bool down)
    {
        const auto area   = b.getLocalBounds().toFloat().reduced (0.5f);
        const float corner = area.getHeight() * 0.22f;
        const bool on = b.getToggleState();

        // chrome ring
        g.setGradientFill (juce::ColourGradient (colours::chromeLight, area.getX(), area.getY(),
                                                 colours::chromeDark, area.getRight(), area.getBottom(), false));
        g.fillRoundedRectangle (area, corner);

        // cap
        const auto cap = area.reduced (area.getHeight() * 0.14f);
        if (on)
            g.setGradientFill (juce::ColourGradient (colours::amberLit, cap.getX(), cap.getY(),
                                                     colours::amber.darker (0.3f), cap.getX(), cap.getBottom(), false));
        else
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3634).withMultipliedBrightness (highlighted ? 1.3f : 1.0f),
                                                     cap.getX(), cap.getY(), colours::knobBlack, cap.getX(), cap.getBottom(), false));
        g.fillRoundedRectangle (down ? cap.translated (0.0f, 0.6f) : cap, corner * 0.7f);
    }

    void PanelLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
    {
        g.setColour (b.getToggleState() ? colours::meterInk : colours::engraving);
        // shrink the caption until it fits the cap with a small margin
        const auto text = b.getButtonText();
        const float available = (float) b.getWidth() * 0.84f;
        float size = (float) b.getHeight() * 0.46f;
        auto f = font (size, true);
        while (size > 7.0f && juce::GlyphArrangement::getStringWidth (f, text) > available)
        {
            size -= 0.5f;
            f = font (size, true);
        }
        g.setFont (f);
        g.drawText (text, b.getLocalBounds(), juce::Justification::centred, false);
    }

    juce::Font PanelLookAndFeel::getLabelFont (juce::Label& l)
    {
        return l.getFont();   // sizes are set by the owning control in resized()
    }

    // -------------------------------------------------------------------------
    void PanelLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                         int, int, int, int, juce::ComboBox& box)
    {
        const auto area = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
        const float corner = area.getHeight() * 0.15f;

        // black instrument window with a thin chrome rim
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1a18), 0.0f, 0.0f,
                                                 colours::bezel, 0.0f, (float) height, false));
        g.fillRoundedRectangle (area, corner);
        g.setColour ((box.hasKeyboardFocus (true) || isButtonDown ? colours::amber : colours::chromeMid).withAlpha (0.7f));
        g.drawRoundedRectangle (area, corner, 1.0f);

        // arrow
        const float a = area.getHeight() * 0.22f;
        const juce::Point<float> c (area.getRight() - area.getHeight() * 0.55f, area.getCentreY());
        juce::Path arrow;
        arrow.addTriangle (c.x - a, c.y - a * 0.5f, c.x + a, c.y - a * 0.5f, c.x, c.y + a * 0.6f);
        g.setColour (box.isEnabled() ? colours::amber : colours::disabled);
        g.fillPath (arrow);
    }

    juce::Font PanelLookAndFeel::getComboBoxFont (juce::ComboBox& box)
    {
        return font ((float) box.getHeight() * 0.55f, true);
    }

    void PanelLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
    {
        label.setBounds (box.getLocalBounds().withTrimmedLeft (juce::roundToInt ((float) box.getHeight() * 0.25f))
                                             .withTrimmedRight (box.getHeight()));
        label.setFont (getComboBoxFont (box));
        label.setColour (juce::Label::textColourId, colours::amberLit);
    }

    juce::Font PanelLookAndFeel::getPopupMenuFont()
    {
        return font (14.0f, true);
    }
}
