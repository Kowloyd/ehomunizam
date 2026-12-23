// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/presets/PresetManager.h
//
//  Loads factory presets by changing the REAL plugin parameters, each wrapped
//  in a begin/end change gesture, so the host records it like a user edit and
//  automation/undo stay correct. Also backs the host's program list.
// =============================================================================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "FactoryPresets.h"

namespace eho::presets
{
    class PresetManager final : public juce::ChangeBroadcaster
    {
    public:
        explicit PresetManager (juce::AudioProcessorValueTreeState& state);

        int getNumPresets() const noexcept                 { return kNumFactoryPresets; }
        juce::String getName (int index) const;
        juce::String getCategory (int index) const;
        juce::StringArray getCategories() const;

        /** Applies a preset to the plugin parameters. */
        void load (int index);
        void next();
        void previous();

        /** Index of the last loaded preset (−1 = none / initial state). */
        int  getCurrentIndex() const noexcept              { return current.load(); }
        void setCurrentIndexWithoutLoading (int index)
        {
            current.store (juce::jlimit (-1, kNumFactoryPresets - 1, index));
            sendChangeMessage();
            if (onCurrentPresetChanged) onCurrentPresetChanged();
        }

        /** Called synchronously whenever the current preset changes (the
            processor uses it to update the host's program display). */
        std::function<void()> onCurrentPresetChanged;

        /** Parameter ID → plain value pairs of a preset (used by load and by tests). */
        static std::vector<std::pair<juce::String, float>> getPlainValues (int index);

        /** Parameters that belong to the session / environment, not to a sound:
            presets and RANDOM never change them (oversampling, limiter, tempo,
            MIDI output, the DRUM SHAKE and RANDOM buttons, RANDOM mode, MIDI
            sensitivity). */
        static bool isSessionSetting (const juce::String& parameterId);

    private:
        juce::AudioProcessorValueTreeState& state;
        std::atomic<int> current { -1 };
    };
}
