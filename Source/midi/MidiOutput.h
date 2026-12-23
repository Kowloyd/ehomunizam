// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/midi/MidiOutput.h
//
//  Explicitly generated MIDI output (Phase 5). Selected by the MIDI Output
//  parameter:
//    Echo Notes  – each input onset produces one note per active head, timed
//                  at that head's delay (C3, D3, E3, G3 for heads 1–4),
//                  velocity from the onset strength × head level. Only the
//                  first pass is sent (feedback repeats are not).
//    Shake Notes – note C1 on while DRUM SHAKE is active, off when it ends.
//    MIDI Clock  – 24 ppq clock with Start/Stop, following the tempo in use.
//
//  Host support for MIDI output from audio effects varies; see README.
//  Everything here is allocation-free (fixed event queue).
// =============================================================================
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

namespace eho::midi
{
    class MidiOutputGenerator
    {
    public:
        enum Mode { off = 0, echoNotes = 1, shakeNotes = 2, clock = 3 };

        void prepare (double sr) noexcept
        {
            sampleRate = sr;
            envelope = 0.0f;
            holdOff = 0;
            for (auto& e : queue) e.active = false;
            shakeNoteOn = false;
            clockRunning = false;
            clockPhase = 0.0;
        }

        /** Echo notes: analyse the input block BEFORE the engine processes it.
            delaySamples / levels / enabled describe the four heads. */
        void detectOnsets (const float* const* input, int numChannels, int numSamples,
                           const std::array<double, 4>& delaySamples,
                           const std::array<float, 4>& levels,
                           const std::array<bool, 4>& enabled) noexcept
        {
            const float attack  = 0.5f;
            const float release = (float) (1.0 - std::exp (-1.0 / (0.05 * sampleRate)));
            for (int n = 0; n < numSamples; ++n)
            {
                float peak = 0.0f;
                for (int c = 0; c < numChannels; ++c)
                    peak = std::max (peak, std::abs (input[c][n]));

                const float previous = envelope;
                envelope += (peak > envelope ? attack : release) * (peak - envelope);

                if (holdOff > 0) { --holdOff; continue; }

                // onset: the envelope crosses −30 dBFS and rises quickly
                if (envelope > 0.0316f && envelope > previous * 1.5f + 0.01f)
                {
                    holdOff = (int) (0.06 * sampleRate);
                    const float strength = juce::jlimit (0.1f, 1.0f, envelope * 2.0f);
                    for (int h = 0; h < 4; ++h)
                    {
                        if (! enabled[(size_t) h] || levels[(size_t) h] <= 0.01f) continue;
                        const int when = n + (int) delaySamples[(size_t) h];
                        const auto vel = (juce::uint8) juce::jlimit (1, 127, (int) (127.0f * strength * levels[(size_t) h]));
                        schedule (when, kHeadNotes[h], vel, true);
                        schedule (when + (int) (0.08 * sampleRate), kHeadNotes[h], 0, false);
                    }
                }
            }
        }

        /** Emits everything that falls into this block and advances the queue. */
        void render (juce::MidiBuffer& out, int numSamples, int mode, bool shakeActive,
                     double bpm, bool transportRunning) noexcept
        {
            // ---- echo note queue ------------------------------------------------------
            for (auto& e : queue)
            {
                if (! e.active) continue;
                if (e.samplesLeft < numSamples)
                {
                    if (mode == echoNotes)
                        out.addEvent (e.on ? juce::MidiMessage::noteOn (1, e.note, e.velocity)
                                           : juce::MidiMessage::noteOff (1, e.note), juce::jmax (0, e.samplesLeft));
                    e.active = false;
                }
                else
                {
                    e.samplesLeft -= numSamples;
                }
            }

            // ---- shake notes -------------------------------------------------------------
            if (mode == shakeNotes && shakeActive != shakeNoteOn)
            {
                out.addEvent (shakeActive ? juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100)
                                          : juce::MidiMessage::noteOff (1, 36), 0);
                shakeNoteOn = shakeActive;
            }
            else if (mode != shakeNotes && shakeNoteOn)
            {
                out.addEvent (juce::MidiMessage::noteOff (1, 36), 0);
                shakeNoteOn = false;
            }

            // ---- clock -------------------------------------------------------------------------
            const bool clockWanted = mode == clock && transportRunning && bpm > 0.0;
            if (clockWanted != clockRunning)
            {
                out.addEvent (clockWanted ? juce::MidiMessage::midiStart() : juce::MidiMessage::midiStop(), 0);
                clockRunning = clockWanted;
                clockPhase = 0.0;
            }
            if (clockRunning)
            {
                const double ticksPerSample = bpm / 60.0 * 24.0 / sampleRate;
                for (int n = 0; n < numSamples; ++n)
                {
                    clockPhase += ticksPerSample;
                    if (clockPhase >= 1.0)
                    {
                        clockPhase -= 1.0;
                        out.addEvent (juce::MidiMessage::midiClock(), n);
                    }
                }
            }
        }

    private:
        static constexpr int kHeadNotes[4] = { 48, 50, 52, 55 };

        struct Event { int samplesLeft = 0; int note = 0; juce::uint8 velocity = 0; bool on = false; bool active = false; };

        void schedule (int when, int note, juce::uint8 velocity, bool on) noexcept
        {
            for (auto& e : queue)
                if (! e.active)
                {
                    e = { when, note, velocity, on, true };
                    return;
                }
            // queue full: drop the event (never allocate on the audio thread)
        }

        double sampleRate = 48000.0;
        std::array<Event, 256> queue {};
        float envelope = 0.0f;
        int holdOff = 0;
        bool shakeNoteOn = false, clockRunning = false;
        double clockPhase = 0.0;
    };
}
