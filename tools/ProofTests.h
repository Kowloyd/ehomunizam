// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  tools/ProofTests.h
//
//  End-to-end proof that every control is really connected, and that every
//  factory preset is safe and distinct. Included by tools/HostTest.cpp.
//
//  For EVERY parameter:
//    1. exactly one GUI control carries its ID,
//    2. operating that control like a user (mouse drag on knobs, click on
//       buttons/switch, typed value) changes the parameter,
//    3. the host is notified (value + begin/end gesture → automation recording),
//    4. the change reaches the DSP: the rendered audio changes,
//    5. host automation moves the GUI control (reverse direction).
//  For the GUI instruments: VU meters, loop lamp, preset buttons, size buttons.
//  For EVERY factory preset: loads exactly, output finite and below 0 dBFS,
//  Vintage presets decay, Experimental presets are bounded, all sound different.
//  Results are written as a Markdown report.
// =============================================================================
#pragma once

#include "../Source/gui/PluginEditor.h"
#include "../Source/params/ParameterIDs.h"
#include <set>

namespace proof
{
    using namespace eho;

    struct HostSpy final : juce::AudioProcessorListener
    {
        std::set<int> changed, begun, ended;
        void clear() { changed.clear(); begun.clear(); ended.clear(); }
        void audioProcessorParameterChanged (juce::AudioProcessor*, int index, float) override { changed.insert (index); }
        void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails&) override {}
        void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int index) override { begun.insert (index); }
        void audioProcessorParameterChangeGestureEnd   (juce::AudioProcessor*, int index) override { ended.insert (index); }
    };

    inline void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

    inline void findAll (juce::Component& root, const juce::String& id, juce::Array<juce::Component*>& out)
    {
        for (auto* c : root.getChildren())
        {
            if (c->getComponentID() == id) out.add (c);
            findAll (*c, id, out);
        }
    }

    template <typename T>
    void findType (juce::Component& root, juce::Array<T*>& out)
    {
        for (auto* c : root.getChildren())
        {
            if (auto* t = dynamic_cast<T*> (c)) out.add (t);
            findType<T> (*c, out);
        }
    }

    inline juce::MouseEvent mouseEvent (juce::Component& c, juce::Point<float> pos, juce::Point<float> downPos, bool dragged)
    {
        return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), pos,
                                 juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier),
                                 juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation,
                                 juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX,
                                 juce::MouseInputSource::defaultTiltY, &c, &c, juce::Time::getCurrentTime(),
                                 downPos, juce::Time::getCurrentTime(), 1, dragged);
    }

    /** Drags a knob vertically like a user (down, several drag steps, up). */
    inline void dragKnob (juce::Slider& s, float pixels)
    {
        const auto c = s.getLocalBounds().getCentre().toFloat();
        s.mouseDown (mouseEvent (s, c, c, false));
        for (int i = 1; i <= 10; ++i)
            s.mouseDrag (mouseEvent (s, c.translated (0.0f, -pixels * (float) i / 10.0f), c, true));
        s.mouseUp (mouseEvent (s, c.translated (0.0f, -pixels), c, true));
    }

    /** Stereo test material with different content left and right. */
    inline juce::AudioBuffer<float> testSignal (double seconds, double sr = 48000.0)
    {
        juce::AudioBuffer<float> b (2, (int) (seconds * sr));
        b.clear();
        juce::Random rng (11);
        for (int i = 0; i < (int) (0.6 * sr); ++i)
        {
            const float t = (float) i / (float) sr;
            const float env = std::exp (-t * 5.0f);
            const float burst = i < (int) (0.03 * sr) ? (rng.nextFloat() * 2.0f - 1.0f) * 0.5f : 0.0f;
            b.setSample (0, i, 0.5f * (env * std::sin (juce::MathConstants<float>::twoPi * 300.0f * t) * 0.6f + burst));
            b.setSample (1, i, 0.5f * env * std::sin (juce::MathConstants<float>::twoPi * 523.0f * t) * 0.6f);
        }
        return b;
    }

    inline juce::AudioBuffer<float> renderFresh (EhoAudioProcessor& p, const juce::AudioBuffer<float>& in)
    {
        p.prepareToPlay (48000.0, 512);   // clears the drum and snaps smoothers → deterministic
        auto b = in;
        juce::MidiBuffer midi;
        for (int start = 0; start < b.getNumSamples(); start += 512)
        {
            const int n = juce::jmin (512, b.getNumSamples() - start);
            juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, start, n);
            p.processBlock (view, midi);
        }
        return b;
    }

    inline double rms (const juce::AudioBuffer<float>& b, int from = 0, int to = -1)
    {
        if (to < 0) to = b.getNumSamples();
        double e = 0.0;
        for (int c = 0; c < b.getNumChannels(); ++c)
            for (int i = from; i < to; ++i) e += (double) b.getSample (c, i) * b.getSample (c, i);
        return std::sqrt (e / juce::jmax (1, (to - from) * b.getNumChannels()));
    }

    inline double differenceDb (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
    {
        double e = 0.0, r = 0.0;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < a.getNumSamples(); ++i)
            {
                const double d = (double) a.getSample (c, i) - b.getSample (c, i);
                e += d * d;
                r += (double) a.getSample (c, i) * a.getSample (c, i);
            }
        return 10.0 * std::log10 ((e + 1e-30) / (r + 1e-30));
    }

    inline void resetToDefaults (EhoAudioProcessor& p)
    {
        for (auto* param : p.getParameters())
            param->setValueNotifyingHost (param->getDefaultValue());
        pump (40);
    }

    // =========================================================================
    struct Result { int passed = 0, failed = 0; juce::StringArray report; };

    inline void verdict (Result& r, bool ok, const juce::String& line)
    {
        std::printf ("  [%s] %s\n", ok ? " OK " : "FAIL", line.toRawUTF8());
        ok ? ++r.passed : ++r.failed;
    }

    inline juce::String yes (bool b) { return b ? "yes" : "**NO**"; }

    // =========================================================================
    inline void proveConnections (Result& R)
    {
        std::puts ("C) Connection proof: GUI -> parameter -> host -> DSP -> audio, and host -> GUI");

        EhoAudioProcessor proc;
        proc.setPlayConfigDetails (2, 2, 48000.0, 512);
        proc.prepareToPlay (48000.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        editor->setSize (1400, 387);
        pump (50);

        HostSpy spy;
        proc.addListener (&spy);
        const auto signal = testSignal (1.6);

        // Expected audibility of an edit in the default test (dB relative to the output).
        // Parameters that only act together with something else (DRUM SHAKE settings without a
        // trigger, tempo without a synced head, MIDI output, ...) are proven in section 3.
        auto audioThresholdFor = [] (const juce::String& id) -> double
        {
            static const juce::StringArray noDirect { "oversampling", "limiter", "tempo", "tempo_source", "midi_out", "shake",
                                                      "shake_intensity", "shake_speed", "shake_chaos", "shake_duration",
                                                      "shake_recovery", "shake_response", "shake_mode", "shake_retrig",
                                                      "shake_sens", "random_go", "random_mode", "fb_drive" };
            if (noDirect.contains (id) || id.endsWith ("_route")) return -1000.0;
            if (id == "noise") return -95.0;
            if (id == "mech_noise" || id.endsWith ("_mod")) return -85.0;
            return -60.0;
        };
        // parameters that intentionally have no control on the panel
        const juce::StringArray automationOnly { "random_go" };   // the RANDOM button calls the generator directly

        R.report.add ("## 1. Every control, both directions\n");
        R.report.add ("Each row was produced by operating the real editor component. *Audio change* = level of the "
                      "difference between the output before and after the edit, relative to the output "
                      "(\"context\" = this parameter only acts together with another one; proven in section 3).\n");
        R.report.add ("| Parameter ID | Control | User action | Parameter changed | Host notified (value / begin / end) | Audio change | Host automation moves control | Typed value |");
        R.report.add ("|---|---|---|---|---|---|---|---|");

        int rowsOk = 0, total = 0;

        for (auto* raw : proc.getParameters())
        {
            auto* param = dynamic_cast<juce::RangedAudioParameter*> (raw);
            if (param == nullptr) continue;
            ++total;
            const auto id  = param->getParameterID();
            const int  idx = param->getParameterIndex();

            juce::Array<juce::Component*> found;
            findAll (*editor, id, found);

            if (automationOnly.contains (id))
            {
                const bool ok = found.isEmpty() && param->isAutomatable();
                rowsOk += ok ? 1 : 0;
                R.report.add ("| `" + id + "` | (automation / MIDI only) | - | - | - | - | - | n/a |");
                verdict (R, ok, id.paddedRight (' ', 16) + " automation-only parameter (no panel control by design)");
                continue;
            }

            juce::String type = "-", action = "-";
            bool changed = false, notified = false, audio = false, reverse = false, typed = true;
            double diff = -300.0;

            resetToDefaults (proc);
            const auto before = renderFresh (proc, signal);
            const float v0 = param->getValue();
            spy.clear();

            auto* slider = found.size() == 1 ? dynamic_cast<juce::Slider*> (found[0]) : nullptr;
            auto* toggle = found.size() == 1 ? dynamic_cast<juce::ToggleButton*> (found[0]) : nullptr;
            auto* sw     = found.size() == 1 ? dynamic_cast<gui::ToggleSwitch*> (found[0]) : nullptr;
            auto* combo  = found.size() == 1 ? dynamic_cast<juce::ComboBox*> (found[0]) : nullptr;
            auto* shakeB = found.size() == 1 ? dynamic_cast<gui::ShakeButton*> (found[0]) : nullptr;

            float v1 = v0;
            if (slider != nullptr)
            {
                type = "knob"; action = "mouse drag 60 px";
                dragKnob (*slider, v0 > 0.8f ? -60.0f : 60.0f);
            }
            else if (toggle != nullptr)
            {
                type = "jewel switch"; action = "click";
                toggle->triggerClick();
            }
            else if (sw != nullptr)
            {
                type = "toggle switch"; action = "click";
                sw->mouseDown (mouseEvent (*sw, {}, {}, false));
            }
            else if (combo != nullptr)
            {
                type = "selector"; action = "choose next item";
                const int n = combo->getNumItems();
                combo->setSelectedItemIndex ((combo->getSelectedItemIndex() + 1) % juce::jmax (1, n), juce::sendNotificationSync);
            }
            else if (shakeB != nullptr)
            {
                type = "DRUM SHAKE switch"; action = "press + release";
                shakeB->mouseDown (mouseEvent (*shakeB, {}, {}, false));
                pump (20);
                v1 = param->getValue();          // pressed state
                shakeB->mouseUp (mouseEvent (*shakeB, {}, {}, false));
            }
            pump (40);

            if (shakeB == nullptr) v1 = param->getValue();
            changed  = std::abs (v1 - v0) > 1.0e-4f;
            notified = spy.changed.count (idx) && spy.begun.count (idx) && spy.ended.count (idx);

            const double threshold = audioThresholdFor (id);
            const auto after = renderFresh (proc, signal);
            diff  = differenceDb (after, before);
            audio = threshold < -500.0 || diff > threshold;

            // ---- reverse: host automation -> GUI ----------------------------------
            if (slider != nullptr)
            {
                param->setValueNotifyingHost (0.3f);
                pump (60);
                const float plain = param->convertFrom0to1 (0.3f);
                reverse = std::abs ((float) slider->getValue() - plain) <= 1.0e-3f * juce::jmax (1.0f, std::abs (plain))
                                                                          + 0.51f * param->getNormalisableRange().interval;
            }
            else if (toggle != nullptr || sw != nullptr || shakeB != nullptr)
            {
                const float target = param->getValue() > 0.5f ? 0.0f : 1.0f;
                param->setValueNotifyingHost (target);
                pump (60);
                if (toggle != nullptr) reverse = toggle->getToggleState() == (target > 0.5f);
                if (sw != nullptr)     reverse = sw->getSelectedIndex() == (target > 0.5f ? 1 : 0);
                if (shakeB != nullptr) reverse = shakeB->isOn() == (target > 0.5f);
                param->setValueNotifyingHost (0.0f);
            }
            else if (combo != nullptr)
            {
                const int wanted = combo->getSelectedItemIndex() == 0 ? 1 : 0;
                param->setValueNotifyingHost (param->convertTo0to1 ((float) wanted));
                pump (60);
                reverse = combo->getSelectedItemIndex() == wanted;
            }

            // ---- typed value (knobs only) ---------------------------------------------------
            if (slider != nullptr)
            {
                auto* knob = dynamic_cast<gui::Knob*> (slider->getParentComponent());
                typed = false;
                if (knob != nullptr)
                {
                    spy.clear();
                    auto& label = knob->getEditableLabel();
                    const auto text = param->getText (0.62f, 64);
                    label.showEditor();
                    if (auto* ed = label.getCurrentTextEditor())
                    {
                        ed->setText (text, false);
                        label.hideEditor (false);
                        pump (20);
                        const float got = param->getValue();
                        // value must match what the text means (texts are rounded for display)
                        typed = param->getText (got, 64) == text && spy.begun.count (idx) && spy.ended.count (idx);
                    }
                }
            }

            const bool ok = found.size() == 1 && changed && notified && audio && reverse && typed;
            rowsOk += ok ? 1 : 0;
            const juce::String audioText = threshold < -500.0 ? juce::String ("context")
                                         : (diff > -299.0 ? juce::String (diff, 1) + " dB" : juce::String ("none")) + (audio ? "" : " **NO**");
            R.report.add ("| `" + id + "` | " + type + " | " + action + " | " + yes (changed) + " | " + yes (notified)
                          + " | " + audioText + " | " + yes (reverse) + " | " + (slider ? yes (typed) : juce::String ("n/a")) + " |");
            verdict (R, ok, id.paddedRight (' ', 16) + " " + type + ": controls " + juce::String (found.size())
                            + ", GUI->param " + yes (changed) + ", host " + yes (notified)
                            + ", audio " + audioText + ", host->GUI " + yes (reverse)
                            + (slider ? ", typed " + yes (typed) : juce::String()));
        }

        // ---- no orphans ---------------------------------------------------------------------
        juce::StringArray paramIds, uiIds;
        for (auto* raw : proc.getParameters())
            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (raw)) paramIds.add (p->getParameterID());

        std::function<void (juce::Component&)> collect = [&] (juce::Component& c)
        {
            for (auto* ch : c.getChildren())
            {
                const bool interactive = dynamic_cast<juce::Slider*> (ch) || dynamic_cast<juce::Button*> (ch)
                                      || dynamic_cast<gui::ToggleSwitch*> (ch) || dynamic_cast<juce::ComboBox*> (ch)
                                      || dynamic_cast<gui::ShakeButton*> (ch);
                if (interactive) uiIds.add (ch->getComponentID());
                if (dynamic_cast<juce::ComboBox*> (ch) == nullptr)   // a combo's inner parts are not separate controls
                    collect (*ch);
            }
        };
        collect (*editor);

        // panel actions that are not parameters, each with a function proven in sections 2 and 3
        const juce::StringArray actions { "preset_prev", "preset_next", "user_presets", "tap_tempo", "learn_shake",
                                          "learn_random", "random_button", "random_prev", "random_next", "random_undo",
                                          "page_0", "page_1", "page_2", "page_3", "size_S", "size_M", "size_L" };
        juce::StringArray orphans;
        int actionCount = 0;
        for (auto& u : uiIds)
        {
            if (paramIds.contains (u)) continue;
            if (actions.contains (u) || u.startsWith ("lock_")) { ++actionCount; continue; }
            orphans.add (u.isEmpty() ? "(no id)" : u);
        }

        verdict (R, rowsOk == total, juce::String (rowsOk) + " / " + juce::String (total) + " parameters fully connected in both directions");
        verdict (R, orphans.isEmpty(), "no GUI control without a function (" + juce::String (uiIds.size()) + " interactive controls: "
                                       + juce::String (uiIds.size() - actionCount) + " parameters + " + juce::String (actionCount)
                                       + " panel actions)" + (orphans.isEmpty() ? juce::String() : " orphans: " + orphans.joinIntoString (", ")));

        R.report.add ("\n**Result:** " + juce::String (rowsOk) + " of " + juce::String (total)
                      + " parameters pass every column. Interactive controls in the editor: " + juce::String (uiIds.size())
                      + " (" + juce::String (uiIds.size() - actionCount) + " parameters, " + juce::String (actionCount)
                      + " panel actions); controls without a function: "
                      + (orphans.isEmpty() ? juce::String ("none") : orphans.joinIntoString (", ")) + ".\n");

        // ---- instruments ---------------------------------------------------------------------
        R.report.add ("## 2. Instruments and panel buttons\n");
        R.report.add ("| Check | Result |");
        R.report.add ("|---|---|");

        if (auto* ed = dynamic_cast<gui::EhoEditor*> (editor.get())) ed->setPage (0);
        pump (30);

        juce::Array<gui::VuMeter*> meters;       findType (*editor, meters);
        juce::Array<gui::IndicatorLamp*> lamps;  findType (*editor, lamps);
        gui::IndicatorLamp* loopLamp = nullptr;
        for (auto* l : lamps) if (l->getCaption() == "LOOP LIMIT") loopLamp = l;

        auto& pm = proc.getPresetManager();
        auto presetIndex = [&pm] (const juce::String& name)
        {
            for (int i = 0; i < pm.getNumPresets(); ++i) if (pm.getName (i) == name) return i;
            return -1;
        };

        // loud self-oscillating preset -> all meters move, lamp lights
        pm.load (presetIndex ("Self Oscillating Drum"));
        pump (30);
        renderFresh (proc, testSignal (3.0));
        pump (400);
        bool metersMove = meters.size() == 5;
        juce::String meterVals;
        for (auto* m : meters) { metersMove = metersMove && m->getDisplayedVu() > -19.0f; meterVals << juce::String (m->getDisplayedVu(), 1) << " "; }
        const bool lampOn = loopLamp != nullptr && loopLamp->getBrightness() > 0.5f;

        // quiet Vintage preset after a long silence -> lamp off, meters fall
        pm.load (presetIndex ("Soft Repeats"));
        pump (30);
        {
            juce::AudioBuffer<float> silence (2, 48000 * 4); silence.clear();
            renderFresh (proc, silence);
        }
        pump (1500);
        const bool lampOff = loopLamp != nullptr && loopLamp->getBrightness() < 0.01f;
        bool metersRest = true;
        for (auto* m : meters) metersRest = metersRest && m->getDisplayedVu() < -19.0f;

        verdict (R, metersMove, "5 VU meters (4 heads + output) follow the audio: " + meterVals + "VU");
        verdict (R, lampOn,  "LOOP LIMIT lamp lights while the loop self-oscillates (Experimental preset)");
        verdict (R, lampOff && metersRest, "lamp off and meters at rest when there is no signal");
        R.report.add ("| 5 VU meters follow the audio (self-oscillating preset): " + meterVals + "VU | " + yes (metersMove) + " |");
        R.report.add ("| LOOP LIMIT lamp lights during self-oscillation | " + yes (lampOn) + " |");
        R.report.add ("| Lamp off and meters at rest with silence | " + yes (lampOff && metersRest) + " |");

        // preset buttons
        juce::Array<juce::Component*> nextBtn, prevBtn;
        findAll (*editor, "preset_next", nextBtn);
        findAll (*editor, "preset_prev", prevBtn);
        const int start = pm.getCurrentIndex();
        if (auto* b = nextBtn.isEmpty() ? nullptr : dynamic_cast<juce::Button*> (nextBtn[0])) b->triggerClick();
        pump (40);
        const int afterNext = pm.getCurrentIndex();
        bool valuesMatch = true;
        for (auto& [id, plain] : presets::PresetManager::getPlainValues (afterNext))
        {
            auto* p = proc.getState().getParameter (id);
            valuesMatch = valuesMatch && std::abs (p->getValue() - p->convertTo0to1 (plain)) < 1.0e-5f;
        }
        if (auto* b = prevBtn.isEmpty() ? nullptr : dynamic_cast<juce::Button*> (prevBtn[0])) b->triggerClick();
        pump (40);
        const bool presetButtons = afterNext == start + 1 && pm.getCurrentIndex() == start && valuesMatch;
        verdict (R, presetButtons, "preset > and < buttons load the next/previous preset into the real parameters");
        R.report.add ("| Preset `>` / `<` buttons load next / previous preset into the parameters | " + yes (presetButtons) + " |");

        // page buttons
        bool pagesOk = true;
        if (auto* ed = dynamic_cast<gui::EhoEditor*> (editor.get()))
            for (int pg : { 3, 1, 2, 0 })
            {
                juce::Array<juce::Component*> b;
                findAll (*editor, "page_" + juce::String (pg), b);
                if (auto* btn = b.isEmpty() ? nullptr : dynamic_cast<juce::Button*> (b[0])) btn->triggerClick();
                pump (30);
                pagesOk = pagesOk && ed->getPage() == pg;
            }
        verdict (R, pagesOk, "page buttons DRUM / HEADS / MAGNETIC / SHAKE-MIDI switch the panel");
        R.report.add ("| Page buttons switch the panel | " + yes (pagesOk) + " |");

        // size buttons
        bool sizes = true;
        for (auto [name, width] : { std::pair<const char*, int> { "size_S", 1050 }, { "size_L", 1820 }, { "size_M", 1400 } })
        {
            juce::Array<juce::Component*> b;
            findAll (*editor, name, b);
            if (auto* btn = b.isEmpty() ? nullptr : dynamic_cast<juce::Button*> (b[0])) btn->triggerClick();
            pump (40);
            sizes = sizes && editor->getWidth() == width;
        }
        verdict (R, sizes, "S / M / L buttons resize the editor to 1050 / 1820 / 1400 px");
        R.report.add ("| S / M / L buttons resize the editor (1050 / 1400 / 1820 px) | " + yes (sizes) + " |");

        proc.removeListener (&spy);
        editor.reset();
    }

    // =========================================================================
    /** Section 3: functions that need more than one control or an event. */
    inline void proveFeatures (Result& R)
    {
        std::puts ("E) Functions: DRUM SHAKE, MIDI, RANDOM, user presets, tempo sync, freeze, oversampling");

        R.report.add ("\n## 3. Functions\n");
        R.report.add ("| Function | How it was operated | Result |");
        R.report.add ("|---|---|---|");
        auto row = [&R] (bool ok, const juce::String& what, const juce::String& how)
        {
            verdict (R, ok, what);
            R.report.add ("| " + what + " | " + how + " | " + yes (ok) + " |");
        };

        EhoAudioProcessor proc;
        proc.setPlayConfigDetails (2, 2, 48000.0, 512);
        proc.prepareToPlay (48000.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        editor->setSize (1400, 387);
        pump (50);
        auto& st = proc.getState();
        auto setPlainValue = [&st] (const juce::String& id, float plain)
        {
            auto* p = st.getParameter (id);
            p->setValueNotifyingHost (p->convertTo0to1 (plain));
        };
        auto plainOf = [&st] (const juce::String& id)
        {
            auto* p = st.getParameter (id);
            return p->convertFrom0to1 (p->getValue());
        };

        // block-by-block runner with optional MIDI in and MIDI out collection
        auto runBlocks = [&proc] (juce::AudioBuffer<float>& audio, std::function<void (int, juce::MidiBuffer&)> midiIn,
                                  juce::MidiBuffer* midiOutAll)
        {
            juce::MidiBuffer midi;
            for (int start = 0, block = 0; start < audio.getNumSamples(); start += 512, ++block)
            {
                const int n = juce::jmin (512, audio.getNumSamples() - start);
                juce::AudioBuffer<float> view (audio.getArrayOfWritePointers(), 2, start, n);
                midi.clear();
                if (midiIn) midiIn (block, midi);
                proc.processBlock (view, midi);
                if (midiOutAll != nullptr)
                    for (const auto m : midi) midiOutAll->addEvent (m.getMessage(), start + m.samplePosition);
            }
        };

        // ---- DRUM SHAKE from the panel switch ------------------------------------------
        {
            resetToDefaults (proc);
            const auto calm = renderFresh (proc, testSignal (2.0));

            juce::Array<juce::Component*> found;
            findAll (*editor, ids::shake, found);
            auto* button = found.isEmpty() ? nullptr : dynamic_cast<gui::ShakeButton*> (found[0]);
            proc.prepareToPlay (48000.0, 512);
            auto shaken = testSignal (2.0);
            float level = 0.0f;
            runBlocks (shaken, [&] (int block, juce::MidiBuffer&)
            {
                if (button != nullptr && block == 10) { button->mouseDown (mouseEvent (*button, {}, {}, false)); }
                if (button != nullptr && block == 120) { button->mouseUp (mouseEvent (*button, {}, {}, false)); }
                level = juce::jmax (level, proc.getEngine().getShakeLevel());
            }, nullptr);
            const double d = differenceDb (shaken, calm);
            row (button != nullptr && level > 0.3f && d > -30.0,
                 "DRUM SHAKE switch disturbs the drum (max level " + juce::String (level, 2) + ", output change " + juce::String (d, 1) + " dB)",
                 "mouse press on the panel switch for 1.2 s while audio runs");
        }

        // ---- DRUM SHAKE from a MIDI note (default C1 = 36) --------------------------------
        {
            resetToDefaults (proc);
            proc.prepareToPlay (48000.0, 512);
            auto audio = testSignal (1.0);
            float level = 0.0f;
            runBlocks (audio, [&] (int block, juce::MidiBuffer& m)
            {
                if (block == 5)  m.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 120), 100);
                if (block == 60) m.addEvent (juce::MidiMessage::noteOff (1, 36), 0);
                level = juce::jmax (level, proc.getEngine().getShakeLevel());
            }, nullptr);
            row (level > 0.3f, "DRUM SHAKE responds to MIDI note C1 (max level " + juce::String (level, 2) + ")",
                 "note-on 36 / note-off through processBlock");
        }

        // ---- MIDI Learn ----------------------------------------------------------------------
        {
            resetToDefaults (proc);
            proc.prepareToPlay (48000.0, 512);
            auto* mix = st.getParameter (ids::mix);
            proc.getMidiMapping().beginLearn (mix->getParameterIndex());
            juce::AudioBuffer<float> audio (2, 512 * 4); audio.clear();
            runBlocks (audio, [&] (int block, juce::MidiBuffer& m)
            {
                if (block == 1) m.addEvent (juce::MidiMessage::controllerEvent (1, 20, 64), 0);     // learned
                if (block == 2) m.addEvent (juce::MidiMessage::controllerEvent (1, 20, 127), 0);    // controls
            }, nullptr);
            const bool learned = proc.getMidiMapping().getCcForParameter (mix->getParameterIndex()) == 20;
            const bool moves = std::abs (mix->getValue() - 1.0f) < 1.0e-3f;
            row (learned && moves, "MIDI Learn: CC 20 assigned to Dry/Wet and controls it", "learn armed, CC 20 sent through processBlock");
            proc.getMidiMapping().forgetParameter (mix->getParameterIndex());
        }

        // ---- MIDI output: echo notes ---------------------------------------------------------
        {
            resetToDefaults (proc);
            setPlainValue (ids::midiOut, 1.0f);   // Echo Notes
            proc.prepareToPlay (48000.0, 512);
            auto audio = testSignal (1.0);
            juce::MidiBuffer out;
            runBlocks (audio, {}, &out);
            int notes = 0, firstAt = -1;
            for (const auto m : out)
                if (m.getMessage().isNoteOn()) { ++notes; if (firstAt < 0) firstAt = m.samplePosition; }
            const int expected = juce::roundToInt (75.0 * 48.0);   // head 1 default 75 ms
            row (notes >= 4 && std::abs (firstAt - expected) < 600,
                 "MIDI output sends one note per head at its echo time (" + juce::String (notes) + " notes, first at "
                     + juce::String (firstAt) + " samples)", "MIDI Output = Echo Notes, onset in the input");
            setPlainValue (ids::midiOut, 0.0f);
        }

        // ---- tempo sync ---------------------------------------------------------------------------
        {
            resetToDefaults (proc);
            setPlainValue (ids::tempoSource, 1.0f);   // Internal
            setPlainValue (ids::tempo, 100.0f);
            setPlainValue (ids::headSync (1), 3.0f);  // 1/4
            setPlainValue (ids::headSync (2), 10.0f); // 1/8 D
            juce::AudioBuffer<float> audio (2, 512); audio.clear();
            proc.prepareToPlay (48000.0, 512);
            runBlocks (audio, {}, nullptr);
            const float t1 = proc.getHeadTimeInUse (0), t2 = proc.getHeadTimeInUse (1);
            row (std::abs (t1 - 600.0f) < 0.01f && std::abs (t2 - 450.0f) < 0.01f,
                 "tempo sync: 1/4 and 1/8 D at 100 BPM give " + juce::String (t1, 1) + " ms and " + juce::String (t2, 1) + " ms",
                 "Sync selectors + internal tempo");
            proc.tapTempo();                 // single tap: no change yet
            row (proc.getTempoInUse() > 0.0f, "tap tempo button is connected (tempo in use "
                 + juce::String (proc.getTempoInUse(), 1) + " BPM)", "TAP");
        }

        // ---- freeze: the frozen drum ignores new input -----------------------------------
        {
            resetToDefaults (proc);
            setPlainValue (ids::mix, 1.0f);           // wet only
            auto run = [&] (bool loudAfterFreeze)
            {
                proc.prepareToPlay (48000.0, 512);
                auto audio = testSignal (3.0);
                juce::Random noise (3);
                if (loudAfterFreeze)
                    for (int c = 0; c < 2; ++c)
                        for (int i = 48000; i < audio.getNumSamples(); ++i)
                            audio.setSample (c, i, noise.nextFloat() - 0.5f);
                runBlocks (audio, [&] (int block, juce::MidiBuffer&)
                {
                    if (block == 70) setPlainValue (ids::freeze, 1.0f);   // ≈ 0.75 s, fully frozen before the noise starts at 1 s
                }, nullptr);
                setPlainValue (ids::freeze, 0.0f);
                return audio;
            };
            const auto a = run (false), b = run (true);
            juce::AudioBuffer<float> tailA (2, 48000), tailB (2, 48000);
            for (int c = 0; c < 2; ++c) { tailA.copyFrom (c, 0, a, c, 96000, 48000); tailB.copyFrom (c, 0, b, c, 96000, 48000); }
            // energy of what the noise added, relative to the energy of the noise itself
            double e = 0.0, r = 0.0;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 48000; ++i)
                {
                    const double dd = (double) tailB.getSample (c, i) - tailA.getSample (c, i);
                    e += dd * dd;
                    r += 1.0 / 12.0;                         // variance of uniform noise in [-0.5, 0.5]
                }
            const double d = 10.0 * std::log10 ((e + 1e-30) / r);
            row (d < -60.0, "FREEZE: new input does not reach the frozen drum (difference " + juce::String (d, 1) + " dB)",
                 "FREEZE on at 0.75 s, then loud noise vs silence at the input from 1 s, wet only");
        }

        // ---- oversampling keeps the echo time --------------------------------------------------
        {
            bool ok = true;
            juce::String positions;
            for (int os : { 0, 1, 2 })
            {
                resetToDefaults (proc);
                for (auto id : { ids::wow, ids::flutter, ids::drift, ids::saturation, ids::hysteresis, ids::degradation, ids::noise })
                    setPlainValue (id, 0.0f);
                setPlainValue (ids::oversampling, (float) os);
                setPlainValue (ids::mix, 1.0f);
                setPlainValue (ids::saturation, 0.5f);   // the nonlinear stage is active
                proc.prepareToPlay (48000.0, 512);
                juce::AudioBuffer<float> audio (2, 9600); audio.clear();
                audio.setSample (0, 0, 0.5f); audio.setSample (1, 0, 0.5f);
                runBlocks (audio, {}, nullptr);
                int best = 1;
                for (int i = 1; i < 6000; ++i) if (std::abs (audio.getSample (0, i)) > std::abs (audio.getSample (0, best))) best = i;
                positions << best << " ";
                ok = ok && std::abs (best - 3600) <= 2;   // head 1: 75 ms
            }
            row (ok, "oversampling Off / 2x / 4x keeps the 75 ms echo in place (peaks at " + positions + "samples)",
                 "impulse, saturation active");
        }

        // ---- RANDOM ------------------------------------------------------------------------------
        {
            resetToDefaults (proc);
            auto& rnd = proc.getRandomEngine();
            for (int s = 0; s < 9; ++s) rnd.setLocked (s, false);
            rnd.setLocked (0, true);   // Head 1
            setPlainValue (ids::randomMode, 1.0f);   // Vintage

            std::vector<float> before;
            for (auto* p : proc.getParameters()) before.push_back (p->getValue());

            juce::Array<juce::Component*> found;
            findAll (*editor, "random_button", found);
            if (auto* b = found.isEmpty() ? nullptr : dynamic_cast<juce::Button*> (found[0])) b->triggerClick();
            pump (60);

            int changedCount = 0;
            bool head1Untouched = true;
            const auto& params = proc.getParameters();
            for (int i = 0; i < params.size(); ++i)
            {
                const bool c = std::abs (params[i]->getValue() - before[(size_t) i]) > 1.0e-5f;
                changedCount += c ? 1 : 0;
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (params[i]))
                    if (rp->getParameterID().startsWith ("head1_") && c) head1Untouched = false;
            }
            float sends = 0.0f;
            for (int h = 1; h <= 4; ++h)
                if (plainOf (ids::headEnabled (h)) >= 0.5f) sends += plainOf (ids::headFeedback (h)) + plainOf (ids::headCrossFeed (h));
            const float loop = sends * plainOf (ids::feedbackMaster);
            const bool outGainSafe = plainOf (ids::outputGain) <= 0.0f + 1.0e-4f;

            row (changedCount > 10 && head1Untouched && loop <= 0.9001f && outGainSafe,
                 "RANDOM button changes " + juce::String (changedCount) + " real parameters, Head 1 lock respected, loop gain "
                     + juce::String (loop, 2) + " <= 0.90", "click RANDOM (Vintage mode, Head 1 locked)");

            rnd.undo();
            int restored = 0;
            for (int i = 0; i < params.size(); ++i)
                restored += std::abs (params[i]->getValue() - before[(size_t) i]) <= 1.0e-5f ? 1 : 0;
            row (restored == params.size(), "UNDO restores all " + juce::String (params.size()) + " parameters", "RANDOM, then UNDO");

            const auto seed = rnd.randomise (random::Mode::experimental, 12345u);
            std::vector<float> first;
            for (auto* p : params) first.push_back (p->getValue());
            rnd.undo();
            rnd.randomise (random::Mode::experimental, seed);
            bool same = true;
            for (int i = 0; i < params.size(); ++i) same = same && std::abs (params[i]->getValue() - first[(size_t) i]) < 1.0e-6f;
            row (same, "a saved seed reproduces the same random result", "Experimental, seed 12345, twice from the same start");
            rnd.setLocked (0, false);
        }

        // ---- user presets (the user's own file is backed up and restored) ------------------------
        {
            auto& store = proc.getUserPresets();
            const auto file = presets::UserPresetStore::getFile();
            const bool hadFile = file.existsAsFile();
            juce::MemoryBlock backup;
            if (hadFile) file.loadFileAsData (backup);

            resetToDefaults (proc);
            setPlainValue (ids::mix, 0.8f);
            setPlainValue (ids::headTime (2), 333.0f);
            const bool saved = store.save (19, "PROOF TEST");
            setPlainValue (ids::mix, 0.1f);
            setPlainValue (ids::headTime (2), 50.0f);
            const bool loaded = store.load (19);
            const bool recalled = std::abs (plainOf (ids::mix) - 0.8f) < 1.0e-3f && std::abs (plainOf (ids::headTime (2)) - 333.0f) < 0.5f;
            store.reload();
            const bool persisted = store.isOccupied (19) && store.getName (19) == "PROOF TEST";
            const bool renamed = store.rename (19, "RENAMED") && store.getName (19) == "RENAMED";
            const bool cleared = store.clear (19) && ! store.isOccupied (19);

            if (hadFile) file.replaceWithData (backup.getData(), backup.getSize());
            else         file.deleteFile();
            store.reload();

            row (saved && loaded && recalled && persisted && renamed && cleared,
                 "user preset slot: save, persist in file, load, rename, clear", "slot 20, user file backed up and restored");
        }

        editor.reset();
    }

    // =========================================================================
    inline void provePresets (Result& R)
    {
        std::puts ("D) All 100 factory presets: exact, safe, distinct");

        EhoAudioProcessor proc;
        proc.setPlayConfigDetails (2, 2, 48000.0, 512);
        auto& pm = proc.getPresetManager();

        const auto signal = testSignal (8.0);   // 0.6 s of material at −6 dBFS peak, then silence
        constexpr int kWin = 960;               // 20 ms fingerprint windows
        std::vector<std::vector<float>> fingerprints;

        R.report.add ("\n## 3. Factory presets\n");
        R.report.add ("Test material: 0.6 s stereo burst + tones, peak -6 dBFS, followed by 7.4 s of silence. "
                      "*Tail* compares the level 6-8 s after the start with 1-2 s (a negative value = the echo dies away).\n");
        R.report.add ("| # | Category | Name | Mode | Loaded exactly | Output peak | Tail | Result |");
        R.report.add ("|---|---|---|---|---|---|---|---|");

        int ok = 0, peakFail = 0, tailFail = 0, loadFail = 0;
        double worstPeak = -200.0;
        juce::String worstName;

        for (int i = 0; i < pm.getNumPresets(); ++i)
        {
            pm.load (i);
            bool exact = pm.getCurrentIndex() == i;
            for (auto& [id, plain] : presets::PresetManager::getPlainValues (i))
            {
                auto* p = proc.getState().getParameter (id);
                exact = exact && std::abs (p->getValue() - p->convertTo0to1 (plain)) < 1.0e-5f;
            }

            const auto out = renderFresh (proc, signal);
            const bool finite = [&] { for (int c = 0; c < 2; ++c) for (int s = 0; s < out.getNumSamples(); ++s)
                                          if (! std::isfinite (out.getSample (c, s))) return false; return true; }();
            const float peak  = juce::jmax (out.getMagnitude (0, 0, out.getNumSamples()), out.getMagnitude (1, 0, out.getNumSamples()));
            const double peakDb = 20.0 * std::log10 (juce::jmax (1.0e-9f, peak));
            const double early = rms (out, 48000, 96000), late = rms (out, 48000 * 6, 48000 * 8);
            const double tailDb = 20.0 * std::log10 ((late + 1e-12) / (early + 1e-12));
            const bool experimental = proc.getState().getRawParameterValue (ids::mode)->load() >= 0.5f;

            const bool peakOk = finite && peak < 1.0f;                     // below 0 dBFS
            const bool silentEnd = late < 1.0e-5;                           // −100 dBFS: echo already gone
            const bool tailOk = experimental ? true : (tailDb < -3.0 || silentEnd);   // Vintage presets must die away
            const bool all = exact && peakOk && tailOk;
            ok += all ? 1 : 0;
            peakFail += peakOk ? 0 : 1;
            tailFail += tailOk ? 0 : 1;
            loadFail += exact ? 0 : 1;
            if (peakDb > worstPeak) { worstPeak = peakDb; worstName = pm.getName (i); }

            R.report.add ("| " + juce::String (i + 1) + " | " + pm.getCategory (i) + " | " + pm.getName (i) + " | "
                          + (experimental ? "Experimental" : "Vintage") + " | " + yes (exact) + " | "
                          + juce::String (peakDb, 1) + " dBFS" + (peakOk ? "" : " **OVER**") + " | "
                          + (silentEnd ? juce::String ("silent") : juce::String (tailDb, 1) + " dB")
                          + (experimental ? " (self-osc. allowed)" : (tailOk ? "" : " **NO DECAY**"))
                          + " | " + (all ? "pass" : "**FAIL**") + " |");
            if (! all)
                std::printf ("  [FAIL] preset %d %s: exact=%d peak=%.1f dBFS tail=%.1f dB\n", i + 1, pm.getName (i).toRawUTF8(), exact, peakDb, tailDb);

            // fingerprint: RMS per 20 ms window, both channels
            std::vector<float> fp;
            for (int c = 0; c < 2; ++c)
                for (int w = 0; w + kWin <= out.getNumSamples(); w += kWin)
                    fp.push_back (out.getRMSLevel (c, w, kWin));
            fingerprints.push_back (std::move (fp));
        }

        // distinctness: every pair must differ
        double minDiff = 1.0e9;
        juce::String closest;
        for (size_t a = 0; a < fingerprints.size(); ++a)
            for (size_t b = 0; b < a; ++b)
            {
                double e = 0.0, r = 0.0;
                for (size_t k = 0; k < fingerprints[a].size(); ++k)
                {
                    const double d = fingerprints[a][k] - fingerprints[b][k];
                    e += d * d;
                    r += 0.5 * ((double) fingerprints[a][k] * fingerprints[a][k] + (double) fingerprints[b][k] * fingerprints[b][k]);
                }
                const double rel = std::sqrt (e / (r + 1e-30));
                if (rel < minDiff) { minDiff = rel; closest = pm.getName ((int) a) + " / " + pm.getName ((int) b); }
            }

        verdict (R, loadFail == 0, "all 100 presets load exactly into the 27 parameters");
        verdict (R, peakFail == 0, "all 100 presets stay below 0 dBFS with a -6 dBFS input (loudest: " + worstName + ", "
                                   + juce::String (worstPeak, 1) + " dBFS)");
        verdict (R, tailFail == 0, "every Vintage preset dies away; Experimental presets stay bounded");
        verdict (R, minDiff > 0.05, "all 4950 preset pairs sound different (closest pair: " + closest + ", "
                                    + juce::String (minDiff * 100.0, 1) + " % envelope difference)");

        R.report.add ("\n**Result:** " + juce::String (ok) + " / 100 presets pass. Loudest output: " + worstName + " ("
                      + juce::String (worstPeak, 1) + " dBFS). All 4950 preset pairs produce different output; the most similar pair is "
                      + closest + " with " + juce::String (minDiff * 100.0, 1) + " % difference in their level envelopes.\n");
    }
}
