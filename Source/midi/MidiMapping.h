// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/midi/MidiMapping.h
//
//  MIDI input routing (Phase 5).
//
//  * CC → parameter map with MIDI Learn (any automatable parameter).
//  * DRUM SHAKE trigger: a note (default C1 = 36) or a CC (≥ 64 = pressed).
//  * RANDOM trigger: a note (default C#1 = 37) or a CC (rising edge ≥ 64).
//  * MIDI Learn: the GUI arms a target; the next CC (or note, for the two
//    triggers) received on the audio thread is assigned to it.
//
//  Threading: every table entry is a std::atomic<int>. The audio thread reads
//  and (during learn) writes them; the message thread reads them to save the
//  state and writes them when the user forgets a mapping. No locks.
// =============================================================================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace eho::midi
{
    class MidiMapping
    {
    public:
        static constexpr int kNone = -1;
        static constexpr int kLearnShake  = -2;
        static constexpr int kLearnRandom = -3;

        MidiMapping();

        // ---- message thread ---------------------------------------------------
        /** Arms MIDI Learn: parameterIndex ≥ 0, or kLearnShake / kLearnRandom. */
        void beginLearn (int target) noexcept           { learnTarget.store (target); }
        void cancelLearn() noexcept                     { learnTarget.store (kNone); }
        int  getLearnTarget() const noexcept            { return learnTarget.load(); }

        /** CC number mapped to a parameter, or −1. */
        int  getCcForParameter (int parameterIndex) const noexcept;
        void forgetParameter (int parameterIndex) noexcept;

        int getShakeNote() const noexcept               { return shakeNote.load(); }
        int getShakeCc() const noexcept                 { return shakeCc.load(); }
        int getRandomNote() const noexcept              { return randomNote.load(); }
        int getRandomCc() const noexcept                { return randomCc.load(); }

        juce::ValueTree toValueTree() const;
        void fromValueTree (const juce::ValueTree&);

        /** Short description for the GUI, e.g. "Note C1" or "CC 64". */
        static juce::String describe (int note, int cc);

        // ---- audio thread --------------------------------------------------------
        struct Result
        {
            bool shakePress = false, shakeRelease = false, randomTrigger = false, learned = false;
            float velocity = 1.0f;
        };

        /** Handles one incoming message. CC values for mapped parameters are
            applied to `parameters` directly (setValueNotifyingHost). */
        Result handle (const juce::MidiMessage& m, const juce::Array<juce::AudioProcessorParameter*>& parameters) noexcept;

    private:
        std::array<std::atomic<int>, 128> ccToParameter;
        std::atomic<int> shakeNote { 36 }, shakeCc { kNone }, randomNote { 37 }, randomCc { kNone };
        std::atomic<int> learnTarget { kNone };
        bool shakeCcDown = false, randomCcDown = false;   // audio thread only
    };
}
