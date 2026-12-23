// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/Instruments.cpp
// =============================================================================
#include "Instruments.h"
#include "PanelLookAndFeel.h"
#include "Palette.h"

namespace eho::gui
{
    namespace
    {
        constexpr float kMinVu = -20.0f, kMaxVu = 3.0f;
        constexpr float kSweep = 0.84f;   // radians each side of vertical

        /** VU scale position 0..1 (linear in voltage, like a real VU meter). */
        float vuPosition (float vu)
        {
            const float lo = std::pow (10.0f, kMinVu / 20.0f), hi = std::pow (10.0f, kMaxVu / 20.0f);
            return (std::pow (10.0f, vu / 20.0f) - lo) / (hi - lo);
        }

        juce::Point<float> polar (juce::Point<float> c, float r, float a)
        {
            return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
        }
    }

    VuMeter::VuMeter (juce::String text, std::function<float()> src)
        : caption (std::move (text)), source (std::move (src))
    {
        setInterceptsMouseClicks (false, false);
    }

    void VuMeter::tick()
    {
        const float peak   = source ? source() : 0.0f;
        const float dbfs   = 20.0f * std::log10 (juce::jmax (peak, 1.0e-6f));
        const float target = juce::jlimit (-23.0f, 4.0f, dbfs - kReferenceDbfs);

        // VU-like ballistics at 30 Hz: ~100 ms rise, ~300 ms fall
        const float coeff = target > displayedVu ? 0.28f : 0.105f;
        const float next  = displayedVu + coeff * (target - displayedVu);
        if (std::abs (next - displayedVu) > 0.02f)
        {
            displayedVu = next;
            repaint();
        }
    }

    void VuMeter::paint (juce::Graphics& g)
    {
        const auto area = getLocalBounds().toFloat();
        const float s = area.getHeight() / 70.0f;

        // bakelite bezel
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (area.translated (0.0f, 2.0f * s), 5.0f * s);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b2826), area.getX(), area.getY(),
                                                 colours::bezel, area.getX(), area.getBottom(), false));
        g.fillRoundedRectangle (area, 5.0f * s);

        // face
        const auto face = area.reduced (5.0f * s, 4.5f * s).withTrimmedBottom (7.0f * s);
        g.setGradientFill (juce::ColourGradient (colours::meterFace.brighter (0.05f), face.getX(), face.getY(),
                                                 colours::meterFace.darker (0.12f), face.getX(), face.getBottom(), false));
        g.fillRoundedRectangle (face, 2.0f * s);

        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (face.toNearestInt());

            const juce::Point<float> pivot (face.getCentreX(), face.getBottom() + face.getHeight() * 0.55f);
            const float arcR = face.getHeight() * 1.22f;

            auto angleFor = [] (float vu) { return -kSweep + 2.0f * kSweep * vuPosition (vu); };

            // red zone
            juce::Path red;
            red.addCentredArc (pivot.x, pivot.y, arcR, arcR, 0.0f, angleFor (0.0f), angleFor (kMaxVu), true);
            g.setColour (colours::redZone);
            g.strokePath (red, juce::PathStrokeType (2.6f * s));

            // main arc
            juce::Path arc;
            arc.addCentredArc (pivot.x, pivot.y, arcR, arcR, 0.0f, angleFor (kMinVu), angleFor (0.0f), true);
            g.setColour (colours::meterInk);
            g.strokePath (arc, juce::PathStrokeType (0.9f * s));

            // ticks + labels
            const int marks[]  = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
            g.setFont (PanelLookAndFeel::font (6.2f * s, true));
            for (int m : marks)
            {
                const float a = angleFor ((float) m);
                g.setColour (m > 0 ? colours::redZone : colours::meterInk);
                g.drawLine ({ polar (pivot, arcR, a), polar (pivot, arcR + 4.0f * s, a) }, 0.9f * s);
                const bool label = m == -20 || m == -10 || m == -5 || m == -3 || m == 0 || m == 3;
                if (label)
                {
                    const auto p = polar (pivot, arcR + 9.0f * s, a);
                    g.drawText (m > 0 ? "+" + juce::String (m) : juce::String (m),
                                juce::Rectangle<float> (18.0f * s, 8.0f * s).withCentre (p), juce::Justification::centred, false);
                }
            }

            g.setColour (colours::meterInk);
            g.setFont (PanelLookAndFeel::font (8.0f * s, true));
            g.drawText ("VU", juce::Rectangle<float> (40.0f * s, 10.0f * s).withCentre ({ face.getCentreX(), face.getBottom() - 15.0f * s }),
                        juce::Justification::centred, false);

            // needle
            const float na = angleFor (juce::jlimit (-23.0f, 4.0f, displayedVu));
            g.setColour (juce::Colours::black.withAlpha (0.18f));
            g.drawLine ({ pivot.translated (1.5f * s, 0.0f), polar (pivot.translated (1.5f * s, 0.0f), arcR + 3.0f * s, na) }, 1.0f * s);
            g.setColour (colours::meterInk);
            g.drawLine ({ pivot, polar (pivot, arcR + 3.0f * s, na) }, 1.1f * s);

            // glass reflection
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.22f), face.getX(), face.getY(),
                                                     juce::Colours::transparentWhite, face.getX(), face.getCentreY(), false));
            g.fillRect (face.withHeight (face.getHeight() * 0.45f));
        }

        // caption on the bezel
        g.setColour (colours::engravingDim);
        g.setFont (PanelLookAndFeel::font (6.0f * s, true));
        g.drawText (caption, area.withTop (area.getBottom() - 8.0f * s), juce::Justification::centred, false);
    }

    // -------------------------------------------------------------------------
    IndicatorLamp::IndicatorLamp (juce::String text, std::function<bool()> src)
        : caption (std::move (text)), source (std::move (src))
    {
        setInterceptsMouseClicks (false, false);
    }

    void IndicatorLamp::tick()
    {
        const float target = (source && source()) ? 1.0f : 0.0f;
        const float next = target > brightness ? target : brightness * 0.82f;   // fast on, soft off
        const float snapped = next < 0.02f ? 0.0f : next;
        if (std::abs (snapped - brightness) > 0.005f)
        {
            brightness = snapped;
            repaint();
        }
    }

    void IndicatorLamp::paint (juce::Graphics& g)
    {
        const auto area = getLocalBounds().toFloat();
        const float h = area.getHeight();
        const float lampD = h * 0.62f;
        PanelLookAndFeel::drawJewel (g, juce::Rectangle<float> (lampD, lampD).withCentre ({ area.getCentreX(), lampD * 0.5f + 1.0f }), brightness);
        g.setColour (colours::engraving);
        g.setFont (PanelLookAndFeel::font (h * 0.22f, true));
        g.drawText (caption, area.withTop (lampD + 2.0f), juce::Justification::centredTop, false);
    }
}
