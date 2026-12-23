// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/random/RandomEngine.h
//
//  RANDOM (Phase 6) – generates a new configuration by changing the REAL
//  plugin parameters (each change wrapped in a host gesture, so automation and
//  undo see it). Completely separate from DRUM SHAKE: RANDOM rewrites the
//  configuration, DRUM SHAKE disturbs the mechanism while playing.
//
//  Modes:   Full · Vintage · Experimental · Rhythmic · Subtle
//  Locks:   per section (Head 1–4, Drum, Mechanics, Feedback, Shake, Master);
//           locked parameters are never changed.
//  Safety:  never touches session settings (oversampling, limiter, tempo,
//           MIDI out, buttons), never raises the output gain, never the input
//           gain above 0 dB, never changes the Vintage/Experimental mode, and
//           keeps the loop gain ≤ 0.90 (Vintage) or ≤ 1.10 (Experimental).
//  History: the last 16 results; Previous / Next / Undo. Each entry keeps its
//           seed, so a result is reproducible from (mode, seed, start state).
//  Message thread only.
// =============================================================================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace eho::random
{
    enum class Mode : int { full = 0, vintage = 1, experimental = 2, rhythmic = 3, subtle = 4 };

    class RandomEngine final : public juce::ChangeBroadcaster
    {
    public:
        static constexpr int kHistorySize = 16;

        static const juce::StringArray& sectionNames();   // "Head 1" … "Master"
        /** Section a parameter belongs to (index into sectionNames), −1 = never randomised. */
        static int sectionOf (const juce::String& parameterId);

        explicit RandomEngine (juce::AudioProcessorValueTreeState& state);

        /** New random configuration. seed 0 = pick a new seed. Returns the seed used. */
        juce::uint32 randomise (Mode mode, juce::uint32 seed = 0);

        bool canGoBack() const noexcept      { return position > 0; }
        bool canGoForward() const noexcept   { return position + 1 < (int) history.size(); }
        bool canUndo() const noexcept        { return hasUndo; }
        void previous();
        void next();
        void undo();

        juce::uint32 getLastSeed() const noexcept { return lastSeed; }
        int getHistoryPosition() const noexcept   { return position; }
        int getHistorySize() const noexcept       { return (int) history.size(); }

        void setLocked (int section, bool locked);
        bool isLocked (int section) const;

        juce::ValueTree toValueTree() const;          // locks + last seed (saved with the session)
        void fromValueTree (const juce::ValueTree&);

    private:
        using Snapshot = std::vector<std::pair<juce::String, float>>;   // id → normalised value

        Snapshot capture() const;
        void apply (const Snapshot&);
        void setPlain (const juce::String& id, float plain, Snapshot& out) const;
        float currentPlain (const juce::String& id) const;
        bool eligible (const juce::String& id) const;

        juce::AudioProcessorValueTreeState& state;
        std::vector<Snapshot> history;
        int position = -1;
        Snapshot beforeLast;
        bool hasUndo = false;
        juce::uint32 lastSeed = 0;
        std::array<bool, 10> locks {};
    };
}
