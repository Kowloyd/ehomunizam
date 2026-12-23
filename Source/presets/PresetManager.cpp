// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/presets/PresetManager.cpp
// =============================================================================
#include "PresetManager.h"
#include "../params/ParameterIDs.h"

namespace eho::presets
{
    PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s) : state (s) {}

    juce::String PresetManager::getName (int index) const
    {
        if (! juce::isPositiveAndBelow (index, kNumFactoryPresets)) return "Init";
        return getFactoryPresets()[(size_t) index].name;
    }

    juce::String PresetManager::getCategory (int index) const
    {
        if (! juce::isPositiveAndBelow (index, kNumFactoryPresets)) return {};
        return getFactoryPresets()[(size_t) index].category;
    }

    juce::StringArray PresetManager::getCategories() const
    {
        juce::StringArray cats;
        for (auto& p : getFactoryPresets())
            cats.addIfNotAlreadyThere (p.category);
        return cats;
    }

    std::vector<std::pair<juce::String, float>> PresetManager::getPlainValues (int index)
    {
        std::vector<std::pair<juce::String, float>> v;
        if (! juce::isPositiveAndBelow (index, kNumFactoryPresets)) return v;

        const auto& p = getFactoryPresets()[(size_t) index];
        for (int h = 1; h <= 4; ++h)
        {
            const auto i = (size_t) (h - 1);
            v.emplace_back (ids::headTime (h),     p.timeMs[i]);
            v.emplace_back (ids::headLevel (h),    p.levelPercent[i] / 100.0f);
            v.emplace_back (ids::headPan (h),      p.pan[i]);
            v.emplace_back (ids::headFeedback (h), p.feedbackPercent[i] / 100.0f);
            v.emplace_back (ids::headEnabled (h),  p.headOn[i] != 0 ? 1.0f : 0.0f);
        }
        v.emplace_back (ids::drumSpeed,      p.drumSpeedPercent / 100.0f);
        v.emplace_back (ids::feedbackMaster, p.feedbackMasterPercent / 100.0f);
        v.emplace_back (ids::mode,           (float) p.mode);
        v.emplace_back (ids::inputGain,      p.inputDb);
        v.emplace_back (ids::outputGain,     p.outputDb);
        v.emplace_back (ids::mix,            p.mixPercent / 100.0f);
        v.emplace_back (ids::width,          p.widthPercent / 100.0f);
        return v;
    }

    void PresetManager::load (int index)
    {
        if (! juce::isPositiveAndBelow (index, kNumFactoryPresets)) return;

        for (auto& [id, plain] : getPlainValues (index))
        {
            if (auto* param = state.getParameter (id))
            {
                const float normalised = param->convertTo0to1 (plain);
                param->beginChangeGesture();
                param->setValueNotifyingHost (normalised);
                param->endChangeGesture();
            }
            else
            {
                jassertfalse;   // preset refers to an unknown parameter ID
            }
        }

        current.store (index);
        sendChangeMessage();
        if (onCurrentPresetChanged) onCurrentPresetChanged();
    }

    void PresetManager::next()     { load ((getCurrentIndex() + 1 + kNumFactoryPresets) % kNumFactoryPresets); }
    void PresetManager::previous()
    {
        const int c = juce::jmax (0, getCurrentIndex());
        load ((c - 1 + kNumFactoryPresets) % kNumFactoryPresets);
    }
}
