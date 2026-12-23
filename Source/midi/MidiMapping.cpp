// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/midi/MidiMapping.cpp
// =============================================================================
#include "MidiMapping.h"

namespace eho::midi
{
    namespace
    {
        const juce::Identifier kMapType   { "MIDI_MAP" };
        const juce::Identifier kEntryType { "CC" };
        const juce::Identifier kNumber    { "number" };
        const juce::Identifier kParameter { "parameter" };
        const juce::Identifier kShakeNote { "shakeNote" };
        const juce::Identifier kShakeCc   { "shakeCC" };
        const juce::Identifier kRandomNote { "randomNote" };
        const juce::Identifier kRandomCc  { "randomCC" };
    }

    MidiMapping::MidiMapping()
    {
        for (auto& c : ccToParameter) c.store (kNone);
    }

    int MidiMapping::getCcForParameter (int parameterIndex) const noexcept
    {
        for (int cc = 0; cc < 128; ++cc)
            if (ccToParameter[(size_t) cc].load() == parameterIndex)
                return cc;
        return kNone;
    }

    void MidiMapping::forgetParameter (int parameterIndex) noexcept
    {
        for (auto& c : ccToParameter)
            if (c.load() == parameterIndex)
                c.store (kNone);
    }

    juce::String MidiMapping::describe (int note, int cc)
    {
        if (note >= 0) return "Note " + juce::MidiMessage::getMidiNoteName (note, true, true, 3);
        if (cc >= 0)   return "CC " + juce::String (cc);
        return "-";
    }

    juce::ValueTree MidiMapping::toValueTree() const
    {
        juce::ValueTree t (kMapType);
        t.setProperty (kShakeNote,  shakeNote.load(),  nullptr);
        t.setProperty (kShakeCc,    shakeCc.load(),    nullptr);
        t.setProperty (kRandomNote, randomNote.load(), nullptr);
        t.setProperty (kRandomCc,   randomCc.load(),   nullptr);
        for (int cc = 0; cc < 128; ++cc)
        {
            const int p = ccToParameter[(size_t) cc].load();
            if (p >= 0)
            {
                juce::ValueTree e (kEntryType);
                e.setProperty (kNumber, cc, nullptr);
                e.setProperty (kParameter, p, nullptr);
                t.appendChild (e, nullptr);
            }
        }
        return t;
    }

    void MidiMapping::fromValueTree (const juce::ValueTree& t)
    {
        if (! t.hasType (kMapType))
            return;

        shakeNote.store  ((int) t.getProperty (kShakeNote, 36));
        shakeCc.store    ((int) t.getProperty (kShakeCc, kNone));
        randomNote.store ((int) t.getProperty (kRandomNote, 37));
        randomCc.store   ((int) t.getProperty (kRandomCc, kNone));

        for (auto& c : ccToParameter) c.store (kNone);
        for (int i = 0; i < t.getNumChildren(); ++i)
        {
            const auto e = t.getChild (i);
            const int cc = (int) e.getProperty (kNumber, kNone);
            const int p  = (int) e.getProperty (kParameter, kNone);
            if (juce::isPositiveAndBelow (cc, 128) && p >= 0)
                ccToParameter[(size_t) cc].store (p);
        }
    }

    // -------------------------------------------------------------------------
    MidiMapping::Result MidiMapping::handle (const juce::MidiMessage& m,
                                             const juce::Array<juce::AudioProcessorParameter*>& parameters) noexcept
    {
        Result r;
        const int learn = learnTarget.load();

        if (m.isNoteOn())
        {
            const int note = m.getNoteNumber();
            if (learn == kLearnShake)  { shakeNote.store (note);  shakeCc.store (kNone);  learnTarget.store (kNone); r.learned = true; return r; }
            if (learn == kLearnRandom) { randomNote.store (note); randomCc.store (kNone); learnTarget.store (kNone); r.learned = true; return r; }

            if (note == shakeNote.load())  { r.shakePress = true; r.velocity = m.getFloatVelocity(); }
            if (note == randomNote.load()) r.randomTrigger = true;
            return r;
        }

        if (m.isNoteOff())
        {
            if (m.getNoteNumber() == shakeNote.load()) r.shakeRelease = true;
            return r;
        }

        if (m.isController())
        {
            const int cc = m.getControllerNumber();
            const int value = m.getControllerValue();

            if (learn != kNone)
            {
                if (learn == kLearnShake)       { shakeCc.store (cc);  shakeNote.store (kNone); }
                else if (learn == kLearnRandom) { randomCc.store (cc); randomNote.store (kNone); }
                else
                {
                    // one CC controls one parameter: remove older assignments of either
                    for (auto& c : ccToParameter)
                        if (c.load() == learn) c.store (kNone);
                    ccToParameter[(size_t) cc].store (learn);
                }
                learnTarget.store (kNone);
                r.learned = true;
                return r;
            }

            if (cc == shakeCc.load())
            {
                const bool down = value >= 64;
                if (down && ! shakeCcDown) { r.shakePress = true; r.velocity = (float) value / 127.0f; }
                if (! down && shakeCcDown) r.shakeRelease = true;
                shakeCcDown = down;
            }

            if (cc == randomCc.load())
            {
                const bool down = value >= 64;
                if (down && ! randomCcDown) r.randomTrigger = true;
                randomCcDown = down;
            }

            const int p = ccToParameter[(size_t) cc].load();
            if (p >= 0 && p < parameters.size())
                parameters.getUnchecked (p)->setValueNotifyingHost ((float) value / 127.0f);
        }

        return r;
    }
}
