// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/HeadModule.cpp
// =============================================================================
#include "HeadModule.h"
#include "../params/ParameterIDs.h"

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

        updateEnabledLook();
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
}
