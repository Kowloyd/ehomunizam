// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/HeadModule.cpp
// =============================================================================
#include "HeadModule.h"
#include "../params/ParameterIDs.h"
#include "../params/TempoSync.h"

namespace eho::gui
{
    HeadModule::HeadModule (juce::AudioProcessorValueTreeState& state, const dsp::DrumEchoEngine& engine, int headNumber)
        : meter    ("HEAD " + juce::String (headNumber) + " OUTPUT", [&engine, headNumber] { return engine.getHeadPeak (headNumber - 1); }),
          time     (state, ids::headTime (headNumber),     "Time",     KnobScale::zeroToTen),
          level    (state, ids::headLevel (headNumber),    "Level",    KnobScale::zeroToTen),
          pan      (state, ids::headPan (headNumber),      "Pan",      KnobScale::pan),
          feedback (state, ids::headFeedback (headNumber), "Feedback", KnobScale::zeroToTen)
    {
        onButton.setComponentID (ids::headEnabled (headNumber));
        onButton.setTooltip ("Head " + juce::String (headNumber) + " on / off");
        addAndMakeVisible (onButton);
        onAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            state, ids::headEnabled (headNumber), onButton);
        onButton.onStateChange = [this] { updateEnabledLook(); };

        addAndMakeVisible (meter);
        for (auto* k : { &time, &level, &pan, &feedback })
            addAndMakeVisible (k);

        syncParam = state.getRawParameterValue (ids::headSync (headNumber));
        updateEnabledLook();
    }

    void HeadModule::tick()
    {
        meter.tick();

        // A synced head shows its division instead of "TIME"; the time knob is
        // then only the fallback and is dimmed.
        const int sync = syncParam != nullptr ? juce::roundToInt (syncParam->load()) : 0;
        if (sync != lastSync)
        {
            lastSync = sync;
            time.setOverrideText (sync > 0 ? "SYNC " + sync::divisionNames()[sync] : juce::String());
            time.getSlider().setAlpha (sync > 0 ? 0.45f : 1.0f);
            time.getSlider().setTooltip (sync > 0 ? "Synced to tempo (set on the HEADS page). The knob is the fallback time."
                                      : juce::String());
        }
    }

    void HeadModule::updateEnabledLook()
    {
        // A switched-off head stays editable but is visibly dimmed.
        const float a = onButton.getToggleState() ? 1.0f : 0.5f;
        for (juce::Component* c : { (juce::Component*) &time, (juce::Component*) &level,
                                    (juce::Component*) &pan,  (juce::Component*) &feedback, (juce::Component*) &meter })
            c->setAlpha (a);
    }

    void HeadModule::resized()
    {
        const float s = (float) getWidth() / 192.0f;   // design width of a module
        auto R = [s] (float x, float y, float w, float h)
        {
            return juce::Rectangle<float> (x * s, y * s, w * s, h * s).toNearestInt();
        };

        onButton.setBounds (R (124.0f, 5.0f, 50.0f, 16.0f));
        meter.setBounds    (R (18.0f, 25.0f, 156.0f, 62.0f));
        time.setBounds     (R (4.0f,  90.0f, 92.0f, 81.0f));
        level.setBounds    (R (96.0f, 90.0f, 92.0f, 81.0f));
        pan.setBounds      (R (4.0f,  171.0f, 92.0f, 81.0f));
        feedback.setBounds (R (96.0f, 171.0f, 92.0f, 81.0f));
    }

    // =========================================================================
    HeadDetailModule::HeadDetailModule (juce::AudioProcessorValueTreeState& state, int h)
        : pitch     (state, ids::headPitch (h),     "Pitch",    KnobScale::none),
          modDepth  (state, ids::headModDepth (h),  "Mod",      KnobScale::none),
          highPass  (state, ids::headHighPass (h),  "Low Cut",  KnobScale::none),
          lowPass   (state, ids::headLowPass (h),   "High Cut", KnobScale::none),
          crossFeed (state, ids::headCrossFeed (h), "X-Feed",   KnobScale::none)
    {
        syncBox.setComponentID (ids::headSync (h));
        syncBox.addItemList (sync::divisionNames(), 1);
        syncBox.setTooltip ("Head " + juce::String (h) + " time: free (ms) or a musical division of the tempo");
        addAndMakeVisible (syncBox);
        syncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, ids::headSync (h), syncBox);

        routeBox.setComponentID (ids::headRoute (h));
        routeBox.addItemList ({ "Self", "Head 1", "Head 2", "Head 3", "Head 4" }, 1);
        routeBox.setTooltip ("Whose feedback path (filters) this head's feedback runs through");
        addAndMakeVisible (routeBox);
        routeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, ids::headRoute (h), routeBox);

        for (auto* k : { &pitch, &modDepth, &highPass, &lowPass, &crossFeed })
            addAndMakeVisible (k);
    }

    void HeadDetailModule::resized()
    {
        const float s = (float) getWidth() / 192.0f;
        auto R = [s] (float x, float y, float w, float h)
        {
            return juce::Rectangle<float> (x * s, y * s, w * s, h * s).toNearestInt();
        };

        syncBox.setBounds   (R (62.0f, 26.0f, 118.0f, 20.0f));
        routeBox.setBounds  (R (62.0f, 50.0f, 118.0f, 20.0f));
        pitch.setBounds     (R (4.0f,  76.0f, 92.0f, 60.0f));
        modDepth.setBounds  (R (96.0f, 76.0f, 92.0f, 60.0f));
        highPass.setBounds  (R (4.0f,  134.0f, 92.0f, 60.0f));
        lowPass.setBounds   (R (96.0f, 134.0f, 92.0f, 60.0f));
        crossFeed.setBounds (R (50.0f, 192.0f, 92.0f, 60.0f));
    }
}
