// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/DrumDisplay.cpp
// =============================================================================
#include "DrumDisplay.h"
#include "PanelLookAndFeel.h"
#include "Palette.h"
#include "../params/ParameterIDs.h"

namespace eho::gui
{
    namespace
    {
        // The record head sits at 7 o'clock; the drum turns clockwise and the
        // playback heads are spread over 300° of the circumference by delay
        // (2000 ms = 300°). The mapping is logarithmic so that typical echo
        // times (50–500 ms) are spread out instead of crowding next to the
        // record head. Angles in radians, 0 = 12 o'clock.
        constexpr float kRecordAngle = juce::MathConstants<float>::pi * (-150.0f / 180.0f);
        constexpr float kSpanAngle   = juce::MathConstants<float>::pi * (300.0f / 180.0f);

        float headFraction (float timeMs)
        {
            constexpr float k = 30.0f;   // ms – controls the log curve
            return std::log1p (juce::jlimit (1.0f, 2000.0f, timeMs) / k) / std::log1p (2000.0f / k);
        }

        juce::Point<float> polar (juce::Point<float> c, float r, float a)
        {
            return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
        }
    }

    DrumDisplay::DrumDisplay (const dsp::DrumEchoEngine& e, juce::AudioProcessorValueTreeState& state)
        : engine (e)
    {
        for (int h = 1; h <= dsp::kNumHeads; ++h)
        {
            headTime[(size_t) (h - 1)] = state.getRawParameterValue (ids::headTime (h));
            headOn[(size_t) (h - 1)]   = state.getRawParameterValue (ids::headEnabled (h));
        }
        setInterceptsMouseClicks (false, false);
        setOpaque (false);
        startTimerHz (30);
    }

    DrumDisplay::~DrumDisplay()
    {
        stopTimer();
    }

    void DrumDisplay::timerCallback()
    {
        bool changed = false;

        const float newPhase = engine.getDrumPhase();
        if (std::abs (newPhase - phase) > 1.0e-4f) { phase = newPhase; changed = true; }

        // DRUM SHAKE: the drawing trembles with the real disturbance level
        const float newShake = engine.getShakeLevel();
        if (newShake > 0.005f || shake > 0.005f) changed = true;
        shake = newShake;

        for (size_t h = 0; h < glow.size(); ++h)
        {
            // fast attack, ~250 ms visual release
            const float target = juce::jlimit (0.0f, 1.0f, engine.getHeadPeak ((int) h) * 2.0f);
            const float next   = target > glow[h] ? target : glow[h] * 0.88f;
            if (std::abs (next - glow[h]) > 0.002f) { glow[h] = next; changed = true; }
        }

        if (changed)
            repaint();
    }

    void DrumDisplay::paint (juce::Graphics& g)
    {
        const auto area = getLocalBounds().toFloat();
        const float size = juce::jmin (area.getWidth(), area.getHeight());
        const auto  c    = area.getCentre();
        const float s    = size / 170.0f;

        const float bezelR   = size * 0.5f - 13.0f * s;   // leave room for head labels
        const float housingR = bezelR * 0.90f;

        // mechanical disturbance: shift the whole mechanism a little
        juce::Graphics::ScopedSaveState saveState (g);
        if (shake > 0.005f)
            g.addTransform (juce::AffineTransform::translation ((jitter.nextFloat() - 0.5f) * 5.0f * s * shake,
                                                                (jitter.nextFloat() - 0.5f) * 5.0f * s * shake));
        const float drumR    = housingR * 0.72f;
        const float headR    = housingR * 0.87f;

        // ---- chrome bezel (porthole) -------------------------------------------------
        const auto bezel = juce::Rectangle<float> (bezelR * 2.0f, bezelR * 2.0f).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (bezel.translated (0.0f, 2.5f * s));
        g.setGradientFill (juce::ColourGradient (colours::chromeLight, bezel.getX(), bezel.getY(),
                                                 colours::chromeDark, bezel.getRight(), bezel.getBottom(), false));
        g.fillEllipse (bezel);

        // ---- housing -----------------------------------------------------------------------
        const auto housing = juce::Rectangle<float> (housingR * 2.0f, housingR * 2.0f).withCentre (c);
        g.setGradientFill (juce::ColourGradient (colours::plateDark.darker (0.3f), c.x, c.y,
                                                 colours::bezel, c.x, housing.getBottom(), true));
        g.fillEllipse (housing);

        // ---- drum surface (oxide-coated copper) ----------------------------------------------
        const auto drum = juce::Rectangle<float> (drumR * 2.0f, drumR * 2.0f).withCentre (c);
        g.setGradientFill (juce::ColourGradient (colours::plateLight.brighter (0.15f), drum.getX(), drum.getY(),
                                                 colours::plateDark, drum.getRight(), drum.getBottom(), false));
        g.fillEllipse (drum);

        // magnetic track texture – rotates with the real drum phase
        const float rot = phase * juce::MathConstants<float>::twoPi;
        for (int i = 0; i < 36; ++i)
        {
            const float a = rot + (float) i * juce::MathConstants<float>::twoPi / 36.0f;
            g.setColour (colours::engraving.withAlpha (i % 6 == 0 ? 0.28f : 0.09f));
            g.drawLine ({ polar (c, drumR * 0.80f, a), polar (c, drumR * 0.97f, a) }, (i % 6 == 0 ? 1.4f : 0.8f) * s);
        }
        // hub (aluminium)
        const auto hub = juce::Rectangle<float> (drumR * 0.55f, drumR * 0.55f).withCentre (c);
        g.setGradientFill (juce::ColourGradient (colours::aluminium, hub.getX(), hub.getY(),
                                                 colours::chromeDark, hub.getRight(), hub.getBottom(), false));
        g.fillEllipse (hub);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawLine ({ polar (c, drumR * 0.05f, rot), polar (c, drumR * 0.26f, rot) }, 1.6f * s);

        // ---- heads ------------------------------------------------------------------------------
        auto drawHead = [&] (float angle, juce::Colour fill, juce::Colour ring, const juce::String& label)
        {
            const auto p = polar (c, headR, angle);
            juce::Path block;
            block.addRoundedRectangle (-6.0f * s, -4.5f * s, 12.0f * s, 9.0f * s, 2.0f * s);
            block.applyTransform (juce::AffineTransform::rotation (angle).translated (p));
            g.setColour (fill);
            g.fillPath (block);
            g.setColour (ring);
            g.strokePath (block, juce::PathStrokeType (1.0f * s));

            const auto lp = polar (c, bezelR + 7.0f * s, angle);
            g.setColour (colours::engraving);
            g.setFont (PanelLookAndFeel::font (9.5f * s, true));
            g.drawText (label, juce::Rectangle<float> (22.0f * s, 12.0f * s).withCentre (lp),
                        juce::Justification::centred, false);
        };

        drawHead (kRecordAngle, colours::redZone, juce::Colours::black, "REC");

        for (size_t h = 0; h < (size_t) dsp::kNumHeads; ++h)
        {
            const float t     = headTime[h]->load();
            const bool  on    = headOn[h]->load() >= 0.5f;
            const float wobble = shake > 0.005f ? (jitter.nextFloat() - 0.5f) * 0.25f * shake : 0.0f;
            const float angle = kRecordAngle + kSpanAngle * headFraction (t) + wobble;
            const float light = juce::jmin (1.0f, glow[h] + 0.6f * shake);
            const auto fill   = on ? colours::amberOff.interpolatedWith (colours::amberLit, light) : colours::bezel;
            drawHead (angle, fill, on ? juce::Colours::black : colours::disabled, juce::String ((int) h + 1));
        }
    }
}
