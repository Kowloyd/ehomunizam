// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/presets/UserPresetStore.h
//
//  Exactly 20 user preset memory slots (Phase 6).
//
//  * Stored in one XML file shared by all instances:
//      Windows: %APPDATA%\EHOMUNIZAM\UserPresets.xml
//      macOS:   ~/Library/Application Support/EHOMUNIZAM/UserPresets.xml
//  * Written atomically (temporary file, then replace), versioned format.
//  * A slot holds a name, a time stamp and every plugin parameter. Factory
//    presets are never touched.
//  * Message thread only.
// =============================================================================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace eho::presets
{
    class UserPresetStore final : public juce::ChangeBroadcaster
    {
    public:
        static constexpr int kNumSlots = 20;
        static constexpr int kFormatVersion = 1;

        explicit UserPresetStore (juce::AudioProcessorValueTreeState& state);

        /** Re-reads the file (another plugin instance may have saved). */
        void reload();

        bool isOccupied (int slot) const;
        juce::String getName (int slot) const;
        juce::String getTimeStamp (int slot) const;

        /** Saves the current plugin state into a slot (overwrites). */
        bool save (int slot, const juce::String& name);
        bool load (int slot);
        bool rename (int slot, const juce::String& newName);
        bool clear (int slot);

        /** Slot loaded or saved last (−1 = none). */
        int getCurrentSlot() const noexcept { return current; }

        static juce::File getFile();

    private:
        bool write();
        juce::ValueTree slotTree (int slot) const;

        juce::AudioProcessorValueTreeState& state;
        juce::ValueTree root;
        int current = -1;
    };
}
