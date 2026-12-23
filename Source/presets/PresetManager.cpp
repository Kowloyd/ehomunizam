// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/presets/PresetManager.cpp
// =============================================================================
#include "PresetManager.h"
#include "../params/ParameterIDs.h"
#include <algorithm>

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

        // v1.0 parameters: "id=value;id=value"
        for (auto& token : juce::StringArray::fromTokens (juce::String (p.extras), ";", ""))
        {
            const auto id = token.upToFirstOccurrenceOf ("=", false, false).trim();
            if (id.isNotEmpty())
                v.emplace_back (id, token.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
        }
        return v;
    }

    bool PresetManager::isSessionSetting (const juce::String& id)
    {
        static const juce::StringArray session { ids::oversampling, ids::limiter, ids::tempo, ids::tempoSource,
                                                 ids::midiOut, ids::shake, ids::randomGo, ids::randomMode,
                                                 ids::shakeSensitivity };
        return session.contains (id);
    }

    void PresetManager::load (int index)
    {
        if (! juce::isPositiveAndBelow (index, kNumFactoryPresets)) return;

        const auto values = getPlainValues (index);

        // Every sound parameter the preset does not mention returns to its
        // default, so a preset always sounds the same, whatever was set before.
        for (auto* raw : state.processor.getParameters())
        {
            auto* param = dynamic_cast<juce::RangedAudioParameter*> (raw);
            if (param == nullptr || isSessionSetting (param->getParameterID()))
                continue;
            const auto id = param->getParameterID();
            const bool mentioned = std::any_of (values.begin(), values.end(), [&id] (const auto& v) { return v.first == id; });
            if (! mentioned && std::abs (param->getValue() - param->getDefaultValue()) > 1.0e-6f)
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->getDefaultValue());
                param->endChangeGesture();
            }
        }

        for (auto& [id, plain] : values)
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
