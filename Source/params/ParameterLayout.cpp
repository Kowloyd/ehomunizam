// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/params/ParameterLayout.cpp
// =============================================================================
#include "ParameterLayout.h"
#include "ParameterIDs.h"
#include "TempoSync.h"

namespace eho
{
    namespace
    {
        using Attr = juce::AudioParameterFloatAttributes;
        using Group = juce::AudioProcessorParameterGroup;

        juce::ParameterID pid  (const juce::String& id)  { return { id, ids::kPhase1 }; }
        juce::ParameterID pid2 (const juce::String& id)  { return { id, ids::kV1 }; }

        // ---- text conversions --------------------------------------------------
        juce::String percent (float v, int)             { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }
        float fromPercent (const juce::String& t)       { return t.getFloatValue() / 100.0f; }

        juce::String milliseconds (float v, int)
        {
            return v < 100.0f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms";
        }

        juce::String seconds (float v, int)
        {
            return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
        }

        float fromSeconds (const juce::String& t)
        {
            const auto s = t.trim().toLowerCase();
            return s.endsWith ("ms") ? s.getFloatValue() / 1000.0f : s.getFloatValue();
        }

        juce::String decibels (float v, int)
        {
            return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB";
        }

        juce::String semitones (float v, int)
        {
            return (v > 0.0f ? "+" : "") + juce::String (v, 2) + " st";
        }

        juce::String bpmText (float v, int)             { return juce::String (v, 1) + " BPM"; }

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

        juce::String hertz (float v)
        {
            return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        }

        juce::String highPassText (float v, int)  { return v <= 20.5f ? juce::String ("Off") : hertz (v); }
        juce::String lowPassText  (float v, int)  { return v >= 19950.0f ? juce::String ("Off") : hertz (v); }

        float frequencyFromText (const juce::String& t, float offValue)
        {
            const auto s = t.trim().toLowerCase();
            if (s.startsWith ("off")) return offValue;
            const float v = s.getFloatValue();
            return s.contains ("k") ? v * 1000.0f : v;
        }

        juce::String bipolarPercent (float v, int)
        {
            const int p = juce::roundToInt (v * 100.0f);
            return (p > 0 ? "+" : "") + juce::String (p) + " %";
        }

        juce::NormalisableRange<float> skewedRange (float lo, float hi, float centre)
        {
            juce::NormalisableRange<float> r (lo, hi);
            r.setSkewForCentre (centre);
            return r;
        }

        // ---- builders --------------------------------------------------------------
        std::unique_ptr<juce::AudioParameterFloat> unit (const juce::ParameterID& id, const juce::String& name, float def)
        {
            return std::make_unique<juce::AudioParameterFloat> (id, name, juce::NormalisableRange<float> (0.0f, 1.0f), def,
                Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent));
        }

        std::unique_ptr<juce::AudioParameterFloat> timeSeconds (const juce::ParameterID& id, const juce::String& name,
                                                                float lo, float hi, float centre, float def)
        {
            return std::make_unique<juce::AudioParameterFloat> (id, name, skewedRange (lo, hi, centre), def,
                Attr().withLabel ("s").withStringFromValueFunction (seconds).withValueFromStringFunction (fromSeconds));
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

            auto group = std::make_unique<Group> ("head" + juce::String (h), "Head " + juce::String (h), "|");

            // ---- Phase 1 (do not change) ----------------------------------------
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

            // ---- v1.0 ------------------------------------------------------------
            group->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid2 (ids::headPitch (h)), name + "Pitch", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f,
                Attr().withLabel ("st").withStringFromValueFunction (semitones)));

            group->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid2 (ids::headHighPass (h)), name + "High-Pass", skewedRange (20.0f, 2000.0f, 200.0f), 20.0f,
                Attr().withLabel ("Hz").withStringFromValueFunction (highPassText)
                      .withValueFromStringFunction ([] (const juce::String& t) { return frequencyFromText (t, 20.0f); })));

            group->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid2 (ids::headLowPass (h)), name + "Low-Pass", skewedRange (1000.0f, 20000.0f, 5000.0f), 20000.0f,
                Attr().withLabel ("Hz").withStringFromValueFunction (lowPassText)
                      .withValueFromStringFunction ([] (const juce::String& t) { return frequencyFromText (t, 20000.0f); })));

            group->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid2 (ids::headModDepth (h)), name + "Mod Depth", juce::NormalisableRange<float> (0.0f, 2.0f), 1.0f,
                Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));

            group->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid2 (ids::headCrossFeed (h)), name + "Cross Feedback", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f,
                Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));

            group->addChild (std::make_unique<juce::AudioParameterChoice> (
                pid2 (ids::headRoute (h)), name + "Feedback Route",
                juce::StringArray { "Self", "Head 1", "Head 2", "Head 3", "Head 4" }, 0));

            group->addChild (std::make_unique<juce::AudioParameterChoice> (
                pid2 (ids::headSync (h)), name + "Sync", sync::divisionNames(), 0));

            layout.add (std::move (group));
        }

        // ---- magnetic drum ------------------------------------------------------------
        {
            auto g = std::make_unique<Group> ("drum", "Magnetic Drum", "|");
            g->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid (ids::drumSpeed), "Drum Speed", skewedRange (0.5f, 2.0f, 1.0f), 1.0f,
                Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));
            g->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid2 (ids::drive), "Drive", juce::NormalisableRange<float> (0.0f, 18.0f, 0.1f), 3.0f,
                Attr().withLabel ("dB").withStringFromValueFunction (decibels)));
            g->addChild (unit (pid2 (ids::saturation),  "Saturation",  0.30f));
            g->addChild (unit (pid2 (ids::hysteresis),  "Hysteresis",  0.25f));
            g->addChild (unit (pid2 (ids::degradation), "Degradation", 0.35f));
            g->addChild (std::make_unique<juce::AudioParameterChoice> (
                pid2 (ids::wear), "Wear", juce::StringArray { "New", "Aged", "Worn" }, 0));
            g->addChild (unit (pid2 (ids::noise), "Noise", 0.15f));
            layout.add (std::move (g));
        }

        // ---- mechanics ---------------------------------------------------------------------
        {
            auto g = std::make_unique<Group> ("mechanics", "Mechanics", "|");
            g->addChild (unit (pid2 (ids::wow),       "Wow",              0.12f));
            g->addChild (unit (pid2 (ids::flutter),   "Flutter",          0.10f));
            g->addChild (unit (pid2 (ids::drift),     "Stereo Drift",     0.15f));
            g->addChild (unit (pid2 (ids::mechNoise), "Mechanical Noise", 0.0f));
            layout.add (std::move (g));
        }

        // ---- feedback ------------------------------------------------------------------------
        {
            auto g = std::make_unique<Group> ("feedback", "Feedback", "|");
            g->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid (ids::feedbackMaster), "Feedback Master", juce::NormalisableRange<float> (0.0f, 1.0f), 0.7f,
                Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));
            g->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid2 (ids::feedbackTone), "Feedback Tone", juce::NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
                Attr().withStringFromValueFunction (bipolarPercent).withValueFromStringFunction (fromPercent)));
            g->addChild (unit (pid2 (ids::feedbackDrive), "Feedback Drive", 0.15f));
            g->addChild (std::make_unique<juce::AudioParameterBool> (pid2 (ids::freeze),  "Freeze",  false));
            g->addChild (std::make_unique<juce::AudioParameterBool> (pid2 (ids::reverse), "Reverse", false));
            g->addChild (std::make_unique<juce::AudioParameterChoice> (
                pid (ids::mode), "Mode", juce::StringArray { "Vintage", "Experimental" }, 0));
            layout.add (std::move (g));
        }

        // ---- master -------------------------------------------------------------------------------
        {
            auto g = std::make_unique<Group> ("master", "Master", "|");
            g->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid (ids::inputGain), "Input Gain", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
                Attr().withLabel ("dB").withStringFromValueFunction (decibels)));
            g->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid (ids::outputGain), "Output Gain", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
                Attr().withLabel ("dB").withStringFromValueFunction (decibels)));
            g->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid (ids::mix), "Dry/Wet", juce::NormalisableRange<float> (0.0f, 1.0f), 0.35f,
                Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));
            g->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid (ids::width), "Stereo Width", juce::NormalisableRange<float> (0.0f, 2.0f), 1.0f,
                Attr().withStringFromValueFunction (percent).withValueFromStringFunction (fromPercent)));
            g->addChild (std::make_unique<juce::AudioParameterChoice> (
                pid2 (ids::oversampling), "Oversampling", juce::StringArray { "Off", "2x", "4x" }, 1));
            g->addChild (std::make_unique<juce::AudioParameterBool> (pid2 (ids::limiter), "Output Limiter", true));
            layout.add (std::move (g));
        }

        // ---- DRUM SHAKE --------------------------------------------------------------------------------
        {
            auto g = std::make_unique<Group> ("shake", "Drum Shake", "|");
            g->addChild (std::make_unique<juce::AudioParameterBool> (pid2 (ids::shake), "Drum Shake", false));
            g->addChild (unit (pid2 (ids::shakeIntensity), "Shake Intensity", 0.6f));
            g->addChild (unit (pid2 (ids::shakeSpeed),     "Shake Speed",     0.5f));
            g->addChild (unit (pid2 (ids::shakeChaos),     "Shake Chaos",     0.5f));
            g->addChild (timeSeconds (pid2 (ids::shakeDuration), "Shake Duration", 0.05f, 4.0f, 1.0f, 1.0f));
            g->addChild (timeSeconds (pid2 (ids::shakeRecovery), "Shake Recovery", 0.02f, 5.0f, 0.8f, 0.8f));
            g->addChild (timeSeconds (pid2 (ids::shakeResponse), "Shake Response", 0.002f, 0.5f, 0.05f, 0.02f));
            g->addChild (std::make_unique<juce::AudioParameterChoice> (
                pid2 (ids::shakeMode), "Shake Mode", juce::StringArray { "Momentary", "Toggle", "One-Shot" }, 0));
            g->addChild (std::make_unique<juce::AudioParameterBool> (pid2 (ids::shakeRetrigger), "Shake Retrigger", true));
            g->addChild (unit (pid2 (ids::shakeSensitivity), "Shake MIDI Sensitivity", 0.5f));
            layout.add (std::move (g));
        }

        // ---- tempo / MIDI / RANDOM ------------------------------------------------------------------------
        {
            auto g = std::make_unique<Group> ("control", "Tempo, MIDI and Random", "|");
            g->addChild (std::make_unique<juce::AudioParameterFloat> (
                pid2 (ids::tempo), "Internal Tempo", juce::NormalisableRange<float> (40.0f, 300.0f, 0.1f), 120.0f,
                Attr().withLabel ("BPM").withStringFromValueFunction (bpmText)));
            g->addChild (std::make_unique<juce::AudioParameterChoice> (
                pid2 (ids::tempoSource), "Tempo Source", juce::StringArray { "Host", "Internal", "MIDI Clock" }, 0));
            g->addChild (std::make_unique<juce::AudioParameterChoice> (
                pid2 (ids::midiOut), "MIDI Output", juce::StringArray { "Off", "Echo Notes", "Shake Notes", "MIDI Clock" }, 0));
            g->addChild (std::make_unique<juce::AudioParameterBool> (pid2 (ids::randomGo), "Random", false));
            g->addChild (std::make_unique<juce::AudioParameterChoice> (
                pid2 (ids::randomMode), "Random Mode",
                juce::StringArray { "Full", "Vintage", "Experimental", "Rhythmic", "Subtle" }, 1));
            layout.add (std::move (g));
        }

        return layout;
    }

    // =========================================================================
    ParameterSnapshot::ParameterSnapshot (juce::AudioProcessorValueTreeState& state)
    {
        auto get = [&state] (const juce::String& id)
        {
            auto* p = state.getRawParameterValue (id);
            jassert (p != nullptr);   // unknown parameter ID
            return p;
        };

        for (int h = 1; h <= dsp::kNumHeads; ++h)
        {
            auto& hd = heads[(size_t) (h - 1)];
            hd.time  = get (ids::headTime (h));      hd.level = get (ids::headLevel (h));   hd.pan = get (ids::headPan (h));
            hd.fb    = get (ids::headFeedback (h));  hd.on    = get (ids::headEnabled (h));
            hd.pitch = get (ids::headPitch (h));     hd.hp    = get (ids::headHighPass (h)); hd.lp = get (ids::headLowPass (h));
            hd.mod   = get (ids::headModDepth (h));  hd.xfb   = get (ids::headCrossFeed (h)); hd.route = get (ids::headRoute (h));
            hd.sync  = get (ids::headSync (h));
        }

        drumSpeed   = get (ids::drumSpeed);      fbMaster   = get (ids::feedbackMaster); mode    = get (ids::mode);
        inGain      = get (ids::inputGain);      outGain    = get (ids::outputGain);     mix     = get (ids::mix);
        width       = get (ids::width);
        drive       = get (ids::drive);          saturation = get (ids::saturation);     hysteresis = get (ids::hysteresis);
        degradation = get (ids::degradation);    wear       = get (ids::wear);           noise   = get (ids::noise);
        wow         = get (ids::wow);            flutter    = get (ids::flutter);        drift   = get (ids::drift);
        mechNoise   = get (ids::mechNoise);
        fbTone      = get (ids::feedbackTone);   fbDrive    = get (ids::feedbackDrive);
        freeze      = get (ids::freeze);         reverse    = get (ids::reverse);
        oversampling = get (ids::oversampling);  limiter    = get (ids::limiter);
        shake       = get (ids::shake);          shakeIntensity = get (ids::shakeIntensity);
        shakeSpeed  = get (ids::shakeSpeed);     shakeChaos = get (ids::shakeChaos);
        shakeDuration = get (ids::shakeDuration); shakeRecovery = get (ids::shakeRecovery);
        shakeResponse = get (ids::shakeResponse); shakeMode = get (ids::shakeMode);
        shakeRetrigger = get (ids::shakeRetrigger); shakeSensitivity = get (ids::shakeSensitivity);
        tempo       = get (ids::tempo);          tempoSource = get (ids::tempoSource);   midiOut = get (ids::midiOut);
        randomGo    = get (ids::randomGo);
    }

    void ParameterSnapshot::read (dsp::EngineParameters& p) const noexcept
    {
        auto choice = [] (const std::atomic<float>* v) { return juce::roundToInt (v->load()); };
        auto flag   = [] (const std::atomic<float>* v) { return v->load() >= 0.5f; };

        for (size_t h = 0; h < (size_t) dsp::kNumHeads; ++h)
        {
            const auto& hd = heads[h];
            p.headTimeMs[h]        = hd.time->load();
            p.headLevel[h]         = hd.level->load();
            p.headPan[h]           = hd.pan->load() / 100.0f;
            p.headFeedback[h]      = hd.fb->load();
            p.headEnabled[h]       = flag (hd.on);
            p.headPitch[h]         = hd.pitch->load();
            p.headHighPassHz[h]    = hd.hp->load();
            p.headLowPassHz[h]     = hd.lp->load();
            p.headModDepth[h]      = hd.mod->load();
            p.headCrossFeedback[h] = hd.xfb->load();
            const int r            = choice (hd.route);               // 0 = Self, 1..4 = Head n
            p.headRoute[h]         = r <= 0 ? (int) h : juce::jlimit (0, dsp::kNumHeads - 1, r - 1);
        }

        p.drumSpeed      = drumSpeed->load();
        p.feedbackMaster = fbMaster->load();
        p.mode           = flag (mode) ? dsp::OperatingMode::experimental : dsp::OperatingMode::vintage;
        p.inputGainDb    = inGain->load();
        p.outputGainDb   = outGain->load();
        p.mix            = mix->load();
        p.width          = width->load();

        p.driveDb     = drive->load();
        p.saturation  = saturation->load();
        p.hysteresis  = hysteresis->load();
        p.degradation = degradation->load();
        p.noise       = noise->load();
        p.wear        = (dsp::Wear) juce::jlimit (0, 2, choice (wear));

        p.wow             = wow->load();
        p.flutter         = flutter->load();
        p.drift           = drift->load();
        p.mechanicalNoise = mechNoise->load();

        p.feedbackTone  = fbTone->load();
        p.feedbackDrive = fbDrive->load();
        p.freeze        = flag (freeze);
        p.reverse       = flag (reverse);

        const int os   = choice (oversampling);
        p.oversampling = os >= 2 ? 4 : (os == 1 ? 2 : 1);
        p.limiter      = flag (limiter);

        p.shakeIntensity     = shakeIntensity->load();
        p.shakeSpeed         = shakeSpeed->load();
        p.shakeChaos         = shakeChaos->load();
        p.shake.mode         = (dsp::ShakeMode) juce::jlimit (0, 2, choice (shakeMode));
        p.shake.retrigger    = flag (shakeRetrigger);
        p.shake.sensitivity  = shakeSensitivity->load();
        p.shake.responseS    = shakeResponse->load();
        p.shake.durationS    = shakeDuration->load();
        p.shake.recoveryS    = shakeRecovery->load();
    }

    void ParameterSnapshot::read (ControlValues& c) const noexcept
    {
        for (size_t h = 0; h < (size_t) dsp::kNumHeads; ++h)
            c.headSync[h] = juce::roundToInt (heads[h].sync->load());
        c.tempoBpm    = tempo->load();
        c.tempoSource = juce::roundToInt (tempoSource->load());
        c.midiOut     = juce::roundToInt (midiOut->load());
        c.shakeButton = shake->load() >= 0.5f;
        c.randomGo    = randomGo->load() >= 0.5f;
    }
}
