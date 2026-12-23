// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/random/RandomEngine.cpp
// =============================================================================
#include "RandomEngine.h"
#include "../params/ParameterIDs.h"
#include "../presets/PresetManager.h"

namespace eho::random
{
    namespace
    {
        const juce::Identifier kTreeType { "RANDOM" };
        const juce::Identifier kSeed     { "lastSeed" };

        enum Section { head1 = 0, head2, head3, head4, drum, mechanics, feedback, shake, master, kNumSections };

        // Sync templates (indices into sync::divisionNames)
        const int kRhythmTemplates[][4] = {
            { 5, 4, 10, 3 },     // 1/16  1/8   1/8D  1/4
            { 4, 3, 9, 2 },      // 1/8   1/4   1/4D  1/2
            { 16, 15, 3, 14 },   // 1/8T  1/4T  1/4   1/2T
            { 11, 4, 10, 9 },    // 1/16D 1/8   1/8D  1/4D
            { 5, 11, 4, 10 },    // 1/16  1/16D 1/8   1/8D
            { 3, 9, 2, 8 },      // 1/4   1/4D  1/2   1/2D
            { 16, 4, 15, 3 },    // 1/8T  1/8   1/4T  1/4
            { 10, 9, 3, 2 }      // 1/8D  1/4D  1/4   1/2
        };
    }

    const juce::StringArray& RandomEngine::sectionNames()
    {
        static const juce::StringArray names { "Head 1", "Head 2", "Head 3", "Head 4", "Drum",
                                               "Mechanics", "Feedback", "Shake", "Master" };
        return names;
    }

    int RandomEngine::sectionOf (const juce::String& id)
    {
        if (presets::PresetManager::isSessionSetting (id))
            return -1;
        if (id == ids::mode || id == ids::freeze || id == ids::outputGain || id == ids::shakeMode || id == ids::shakeRetrigger)
            return -1;   // never randomised (see header)

        if (id.startsWith ("head") && id.length() > 5)
        {
            const int h = id.substring (4, 5).getIntValue();
            if (h >= 1 && h <= 4) return head1 + (h - 1);
        }
        if (id == ids::drumSpeed || id == ids::drive || id == ids::saturation || id == ids::hysteresis
            || id == ids::degradation || id == ids::wear || id == ids::noise)
            return drum;
        if (id == ids::wow || id == ids::flutter || id == ids::drift || id == ids::mechNoise)
            return mechanics;
        if (id == ids::feedbackMaster || id == ids::feedbackTone || id == ids::feedbackDrive || id == ids::reverse)
            return feedback;
        if (id.startsWith ("shake_"))
            return shake;
        if (id == ids::inputGain || id == ids::mix || id == ids::width)
            return master;
        return -1;
    }

    RandomEngine::RandomEngine (juce::AudioProcessorValueTreeState& s) : state (s) {}

    void RandomEngine::setLocked (int section, bool locked)
    {
        if (juce::isPositiveAndBelow (section, (int) kNumSections))
        {
            locks[(size_t) section] = locked;
            sendChangeMessage();
        }
    }

    bool RandomEngine::isLocked (int section) const
    {
        return juce::isPositiveAndBelow (section, (int) kNumSections) && locks[(size_t) section];
    }

    bool RandomEngine::eligible (const juce::String& id) const
    {
        const int s = sectionOf (id);
        return s >= 0 && ! locks[(size_t) s];
    }

    float RandomEngine::currentPlain (const juce::String& id) const
    {
        if (auto* p = state.getParameter (id))
            return p->convertFrom0to1 (p->getValue());
        return 0.0f;
    }

    void RandomEngine::setPlain (const juce::String& id, float plain, Snapshot& out) const
    {
        if (! eligible (id)) return;
        if (auto* p = state.getParameter (id))
        {
            const auto& range = p->getNormalisableRange();
            const float v = juce::jlimit (range.start, range.end, plain);
            for (auto& entry : out)
                if (entry.first == id) { entry.second = p->convertTo0to1 (v); return; }
            out.emplace_back (id, p->convertTo0to1 (v));
        }
    }

    RandomEngine::Snapshot RandomEngine::capture() const
    {
        Snapshot s;
        for (auto* raw : state.processor.getParameters())
            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (raw))
                if (! presets::PresetManager::isSessionSetting (p->getParameterID()))
                    s.emplace_back (p->getParameterID(), p->getValue());
        return s;
    }

    void RandomEngine::apply (const Snapshot& s)
    {
        for (auto& [id, normalised] : s)
            if (auto* p = state.getParameter (id))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (normalised);
                p->endChangeGesture();
            }
        sendChangeMessage();
    }

    // =========================================================================
    juce::uint32 RandomEngine::randomise (Mode mode, juce::uint32 seed)
    {
        if (seed == 0)
            seed = (juce::uint32) juce::Random::getSystemRandom().nextInt() | 1u;

        juce::Random rng ((juce::int64) seed);
        auto r     = [&rng] (float a, float b) { return a + (b - a) * rng.nextFloat(); };
        auto logR  = [&rng] (float a, float b) { return std::exp (std::log (a) + (std::log (b) - std::log (a)) * rng.nextFloat()); };
        auto maybe = [&rng] (float probability) { return rng.nextFloat() < probability; };

        beforeLast = capture();
        hasUndo = true;

        const bool experimentalMode = currentPlain (ids::mode) >= 0.5f;
        Snapshot out;
        auto set = [this, &out] (const juce::String& id, float plain) { setPlain (id, plain, out); };

        switch (mode)
        {
            case Mode::full:
            case Mode::experimental:
            {
                const bool wild = mode == Mode::experimental;
                const float semis[] = { -12.0f, -7.0f, -5.0f, 5.0f, 7.0f, 12.0f };
                for (int h = 1; h <= 4; ++h)
                {
                    set (ids::headTime (h),     logR (wild ? 5.0f : 20.0f, wild ? 2000.0f : 1500.0f));
                    set (ids::headLevel (h),    r (0.2f, 0.8f));
                    set (ids::headPan (h),      r (-100.0f, 100.0f));
                    set (ids::headFeedback (h), r (0.0f, wild ? 0.6f : 0.45f));
                    set (ids::headPitch (h),    maybe (wild ? 0.5f : 0.25f) ? (wild ? semis[rng.nextInt (6)] : r (-12.0f, 12.0f)) : 0.0f);
                    set (ids::headHighPass (h), maybe (0.4f) ? logR (20.0f, 800.0f) : 20.0f);
                    set (ids::headLowPass (h),  maybe (0.4f) ? logR (1500.0f, 16000.0f) : 20000.0f);
                    set (ids::headModDepth (h), r (0.0f, 2.0f));
                    set (ids::headCrossFeed (h), maybe (0.3f) ? r (0.0f, 0.3f) : 0.0f);
                    set (ids::headRoute (h),    maybe (wild ? 0.4f : 0.2f) ? (float) rng.nextInt (5) : 0.0f);
                    set (ids::headSync (h),     0.0f);
                    if (mode == Mode::full) set (ids::headEnabled (h), maybe (0.85f) ? 1.0f : 0.0f);
                }
                set (ids::drumSpeed,   wild ? logR (0.5f, 2.0f) : r (0.6f, 1.6f));
                set (ids::drive,       wild ? r (4.0f, 18.0f) : r (0.0f, 12.0f));
                set (ids::saturation,  wild ? r (0.4f, 1.0f) : r (0.0f, 0.8f));
                set (ids::hysteresis,  wild ? r (0.3f, 1.0f) : r (0.0f, 0.7f));
                set (ids::degradation, r (0.0f, 0.8f));
                set (ids::wear,        wild ? (float) (1 + rng.nextInt (2)) : (float) rng.nextInt (3));
                set (ids::noise,       r (0.0f, 0.4f));
                set (ids::wow,         wild ? r (0.1f, 0.8f) : r (0.0f, 0.5f));
                set (ids::flutter,     wild ? r (0.1f, 0.7f) : r (0.0f, 0.4f));
                set (ids::drift,       r (0.0f, 0.7f));
                set (ids::mechNoise,   r (0.0f, 0.3f));
                set (ids::feedbackMaster, wild ? r (0.6f, 1.0f) : r (0.3f, 0.95f));
                set (ids::feedbackTone,   r (-0.6f, 0.6f));
                set (ids::feedbackDrive,  wild ? r (0.2f, 0.8f) : r (0.0f, 0.6f));
                set (ids::reverse,        maybe (wild ? 0.3f : 0.1f) ? 1.0f : 0.0f);
                set (ids::shakeIntensity, wild ? r (0.6f, 1.0f) : r (0.3f, 1.0f));
                set (ids::shakeSpeed,     r (0.0f, 1.0f));
                set (ids::shakeChaos,     wild ? r (0.5f, 1.0f) : r (0.0f, 1.0f));
                set (ids::shakeDuration,  r (0.2f, 3.0f));
                set (ids::shakeRecovery,  r (0.1f, 3.0f));
                set (ids::shakeResponse,  logR (0.005f, 0.2f));
                set (ids::inputGain,      r (-6.0f, 0.0f));
                set (ids::mix,            r (0.2f, 0.6f));
                set (ids::width,          r (0.6f, 1.6f));
                break;
            }

            case Mode::vintage:
            {
                const float spacings[][4] = { { 1, 2, 3, 4 }, { 1, 1.5f, 2, 3 }, { 1, 2, 4, 6 }, { 1, 3, 4, 6 } };
                const auto& sp = spacings[rng.nextInt (4)];
                const float base = r (55.0f, 200.0f);
                float lvl = r (0.55f, 0.75f);
                const float spread = r (20.0f, 60.0f);
                for (int h = 1; h <= 4; ++h)
                {
                    set (ids::headTime (h),      juce::jmin (2000.0f, base * sp[h - 1]));
                    set (ids::headLevel (h),     lvl);
                    lvl *= r (0.7f, 0.9f);
                    set (ids::headPan (h),       (h % 2 == 1 ? -1.0f : 1.0f) * spread * (h > 2 ? 1.5f : 1.0f));
                    set (ids::headFeedback (h),  h == 1 ? r (0.3f, 0.5f) : (h == 4 && maybe (0.3f) ? r (0.1f, 0.3f) : 0.0f));
                    set (ids::headPitch (h),     0.0f);
                    set (ids::headHighPass (h),  20.0f);
                    set (ids::headLowPass (h),   maybe (0.3f) ? r (5000.0f, 12000.0f) : 20000.0f);
                    set (ids::headModDepth (h),  1.0f);
                    set (ids::headCrossFeed (h), 0.0f);
                    set (ids::headRoute (h),     0.0f);
                    set (ids::headSync (h),      0.0f);
                    set (ids::headEnabled (h),   1.0f);
                }
                set (ids::drumSpeed,   r (0.85f, 1.15f));
                set (ids::drive,       r (2.0f, 7.0f));
                set (ids::saturation,  r (0.2f, 0.5f));
                set (ids::hysteresis,  r (0.15f, 0.4f));
                set (ids::degradation, r (0.3f, 0.6f));
                set (ids::wear,        maybe (0.35f) ? 1.0f : 0.0f);
                set (ids::noise,       r (0.08f, 0.25f));
                set (ids::wow,         r (0.05f, 0.25f));
                set (ids::flutter,     r (0.05f, 0.2f));
                set (ids::drift,       r (0.05f, 0.3f));
                set (ids::mechNoise,   r (0.0f, 0.15f));
                set (ids::feedbackMaster, r (0.55f, 0.85f));
                set (ids::feedbackTone,   r (-0.4f, 0.1f));
                set (ids::feedbackDrive,  r (0.05f, 0.3f));
                set (ids::reverse,        0.0f);
                set (ids::mix,            r (0.25f, 0.45f));
                set (ids::width,          r (0.8f, 1.3f));
                set (ids::inputGain,      0.0f);
                break;
            }

            case Mode::rhythmic:
            {
                const auto& tpl = kRhythmTemplates[rng.nextInt ((int) (sizeof (kRhythmTemplates) / sizeof (kRhythmTemplates[0])))];
                const int feedbackHead = 1 + rng.nextInt (4);
                const float bpm = juce::jmax (40.0f, currentPlain (ids::tempo));
                for (int h = 1; h <= 4; ++h)
                {
                    const int division = tpl[h - 1];
                    set (ids::headSync (h),     (float) division);
                    // fallback time in ms at the internal tempo, used when no tempo is available
                    const float beats[] = { 0, 4, 2, 1, 0.5f, 0.25f, 0.125f, 6, 3, 1.5f, 0.75f, 0.375f, 0.1875f,
                                            8.0f / 3, 4.0f / 3, 2.0f / 3, 1.0f / 3, 1.0f / 6, 1.0f / 12 };
                    set (ids::headTime (h),     juce::jlimit (1.0f, 2000.0f, beats[division] * 60000.0f / bpm));
                    set (ids::headLevel (h),    r (0.4f, 0.7f));
                    set (ids::headPan (h),      (h % 2 == 1 ? -1.0f : 1.0f) * r (30.0f, 90.0f));
                    set (ids::headFeedback (h), h == feedbackHead ? r (0.25f, 0.45f) : 0.0f);
                    set (ids::headEnabled (h),  1.0f);
                    set (ids::headPitch (h),    0.0f);
                }
                set (ids::feedbackMaster, r (0.6f, 0.85f));
                set (ids::drumSpeed, 1.0f);   // synced times only hold at nominal speed
                break;
            }

            case Mode::subtle:
            {
                for (auto& [id, normalised] : capture())
                {
                    if (! eligible (id)) continue;
                    auto* p = state.getParameter (id);
                    if (p == nullptr || dynamic_cast<juce::AudioParameterBool*> (p) != nullptr
                        || dynamic_cast<juce::AudioParameterChoice*> (p) != nullptr)
                        continue;   // switches and selectors stay as they are
                    const float n = juce::jlimit (0.0f, 1.0f, normalised + 0.08f * (rng.nextFloat() * 2.0f - 1.0f));
                    out.emplace_back (id, n);
                }
                break;
            }
        }

        // ---- safety: loop gain, input gain -----------------------------------------
        auto valueAfter = [this, &out] (const juce::String& id)
        {
            auto* p = state.getParameter (id);
            for (auto& [eid, n] : out) if (eid == id) return p->convertFrom0to1 (n);
            return p->convertFrom0to1 (p->getValue());
        };

        float sends = 0.0f;
        for (int h = 1; h <= 4; ++h)
            if (valueAfter (ids::headEnabled (h)) >= 0.5f)
                sends += valueAfter (ids::headFeedback (h)) + valueAfter (ids::headCrossFeed (h));

        const float limit  = experimentalMode ? 1.10f : 0.90f;
        const float master = valueAfter (ids::feedbackMaster);
        if (sends * master > limit)
        {
            if (eligible (ids::feedbackMaster))
            {
                set (ids::feedbackMaster, limit / sends);
            }
            else
            {
                const float k = limit / (sends * master);
                for (int h = 1; h <= 4; ++h)
                {
                    set (ids::headFeedback (h),  valueAfter (ids::headFeedback (h)) * k);
                    set (ids::headCrossFeed (h), valueAfter (ids::headCrossFeed (h)) * k);
                }
            }
        }
        if (valueAfter (ids::inputGain) > 0.0f)
            set (ids::inputGain, 0.0f);

        apply (out);

        // ---- history ------------------------------------------------------------------
        if (position + 1 < (int) history.size())
            history.erase (history.begin() + position + 1, history.end());   // a new branch replaces "next"
        history.push_back (capture());
        if ((int) history.size() > kHistorySize)
            history.erase (history.begin());
        position = (int) history.size() - 1;

        lastSeed = seed;
        sendChangeMessage();
        return seed;
    }

    void RandomEngine::previous()
    {
        if (! canGoBack()) return;
        --position;
        apply (history[(size_t) position]);
    }

    void RandomEngine::next()
    {
        if (! canGoForward()) return;
        ++position;
        apply (history[(size_t) position]);
    }

    void RandomEngine::undo()
    {
        if (! hasUndo) return;
        apply (beforeLast);
        hasUndo = false;
        sendChangeMessage();
    }

    juce::ValueTree RandomEngine::toValueTree() const
    {
        juce::ValueTree t (kTreeType);
        t.setProperty (kSeed, (juce::int64) lastSeed, nullptr);
        for (int i = 0; i < (int) kNumSections; ++i)
            t.setProperty ("lock" + juce::String (i), locks[(size_t) i], nullptr);
        return t;
    }

    void RandomEngine::fromValueTree (const juce::ValueTree& t)
    {
        if (! t.hasType (kTreeType)) return;
        lastSeed = (juce::uint32) (juce::int64) t.getProperty (kSeed, 0);
        for (int i = 0; i < (int) kNumSections; ++i)
            locks[(size_t) i] = (bool) t.getProperty ("lock" + juce::String (i), false);
        sendChangeMessage();
    }
}
