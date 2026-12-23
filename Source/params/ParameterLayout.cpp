// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/params/ParameterLayout.cpp
// =============================================================================
#include "ParameterLayout.h"
#include "ParameterIDs.h"

namespace eho
{
    namespace
    {
        using Attr = juce::AudioParameterFloatAttributes;

        juce::ParameterID pid (const juce::String& id)  { return { id, ids::kPhase1 }; }

        juce::String percent (float v, int)             { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }
        float fromPercent (const juce::String& t)       { return t.getFloatValue() / 100.0f; }

        juce::String milliseconds (float v, int)
        {
            return v < 100.0f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms";
        }

        juce::String decibels (float v, int)
        {
            return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB";
        }

        juce::String panText (float v, int)
        {
            const int p = juce::roundToInt (v);
            if (p == 0) return "C";
            return p < 0 ? "L" + juce::String (-p) : "R" + juce::String (p);
        }

        float panFromText (const juce::String& t)
        {
            const auto s = t.trim().toUpperCase();
            if (s.startsWith ("C")) return 0.0f;
            if (s.startsWith ("L")) return -s.substring (1).getFloatValue();
            if (s.startsWith ("R")) return  s.substring (1).getFloatValue();
            return s.getFloatValue();
        }

        juce::NormalisableRange<float> skewedRange (float lo, float hi, float centre)
        {
            juce::NormalisableRange<float> r (lo, hi);
            r.setSkewForCentre (centre);
            return r;
        }
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        // Default head positions follow the 1 : 2 : 3 : 4 spacing of a classic
        // four-head drum, so the plugin opens with a recognisable echo.
        const float defTime[] = { 75.0f, 150.0f, 225.0f, 300.0f };
        const float defLevel[] = { 0.70f, 0.55f, 0.45f, 0.35f };
        const float defPan[]  = { -30.0f, 30.0f, -60.0f, 60.0f };
        const float defFb[]   = { 0.40f, 0.0f, 0.0f, 0.0f };

        for (int h = 1; h <= dsp::kNumHeads; ++h)
        {
            const auto i = (size_t) (h - 1);
            const auto name = "Head " + juce::String (h) + " ";

            auto group = std::make_unique<juce::AudioProcessorParameterGroup> (
                "head" + juce::String (h), "Head " + juce::String (h), "|");

            group->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid (ids::headTime (h)), name + "Time", skewedRange (1.0f, 2000.0f, 300.0f), defTime[i],
                Attr().withLabel ("ms").withStringFromValueFunction (milliseconds)));

            group->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid (ids::headLevel (h)), name + "Level", juce::NormalisableRange<float> (0.0f, 1.0f), defLevel[i],
                Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));

            group->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid (ids::headPan (h)), name + "Pan", juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), defPan[i],
                Attr().withStringFromValueFunction (panText).withValueFromStringFunction (panFromText)));

            group->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid (ids::headFeedback (h)), name + "Feedback", juce::NormalisableRange<float> (0.0f, 1.0f), defFb[i],
                Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));

            group->addChild (std::make_unique<juce::AudioParameterBool> (
                pid (ids::headEnabled (h)), name + "On", true));

            layout.add (std::move (group));
        }

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pid (ids::drumSpeed), "Drum Speed", skewedRange (0.5f, 2.0f, 1.0f), 1.0f,
            Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pid (ids::feedbackMaster), "Feedback Master", juce::NormalisableRange<float> (0.0f, 1.0f), 0.7f,
            Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            pid (ids::mode), "Mode", juce::StringArray { "Vintage", "Experimental" }, 0));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pid (ids::inputGain), "Input Gain", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
            Attr().withLabel ("dB").withStringFromValueFunction (decibels)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pid (ids::outputGain), "Output Gain", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
            Attr().withLabel ("dB").withStringFromValueFunction (decibels)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pid (ids::mix), "Dry/Wet", juce::NormalisableRange<float> (0.0f, 1.0f), 0.35f,
            Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pid (ids::width), "Stereo Width", juce::NormalisableRange<float> (0.0f, 2.0f), 1.0f,
            Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));

        return layout;
    }

    // -------------------------------------------------------------------------
    ParameterSnapshot::ParameterSnapshot (juce::AudioProcessorValueTreeState& state)
    {
        auto get = [&state] (const juce::String& id)
        {
            auto* p = state.getRawParameterValue (id);
            jassert (p != nullptr);   // unknown parameter ID
            return p;
        };

        for (int h = 1; h <= dsp::kNumHeads; ++h)
            heads[(size_t) (h - 1)] = { get (ids::headTime (h)), get (ids::headLevel (h)), get (ids::headPan (h)),
                                        get (ids::headFeedback (h)), get (ids::headEnabled (h)) };

        drumSpeed = get (ids::drumSpeed);
        fbMaster  = get (ids::feedbackMaster);
        mode      = get (ids::mode);
        inGain    = get (ids::inputGain);
        outGain   = get (ids::outputGain);
        mix       = get (ids::mix);
        width     = get (ids::width);
    }

    void ParameterSnapshot::read (dsp::EngineParameters& p) const noexcept
    {
        for (size_t h = 0; h < (size_t) dsp::kNumHeads; ++h)
        {
            p.headTimeMs[h]   = heads[h].time->load();
            p.headLevel[h]    = heads[h].level->load();
            p.headPan[h]      = heads[h].pan->load() / 100.0f;
            p.headFeedback[h] = heads[h].fb->load();
            p.headEnabled[h]  = heads[h].on->load() >= 0.5f;
        }

        p.drumSpeed      = drumSpeed->load();
        p.feedbackMaster = fbMaster->load();
        p.mode           = mode->load() >= 0.5f ? dsp::OperatingMode::experimental : dsp::OperatingMode::vintage;
        p.inputGainDb    = inGain->load();
        p.outputGainDb   = outGain->load();
        p.mix            = mix->load();
        p.width          = width->load();
    }
}
