// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  tools/HostTest.cpp
//
//  Console "mini DAW" used to verify every build:
//    A) loads the BUILT VST3 binary through JUCE's VST3 hosting code (the same
//       path a DAW takes) and checks parameters, bus layouts, audio, automation
//       stress, sample-rate changes and state save/restore;
//    B) instantiates the processor directly and renders the editor at S/M/L
//       sizes to PNG files, so the GUI can be inspected without a DAW.
//
//  Usage: EhoHostTest <path-to-EHOMUNIZAM.vst3> [snapshot-output-dir]
//  Exit code 0 = all checks passed.
// =============================================================================
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/PluginProcessor.h"
#include "ProofTests.h"
#include <map>

namespace
{
    int failures = 0;

    void check (bool ok, const juce::String& what)
    {
        std::printf ("  [%s] %s\n", ok ? " OK " : "FAIL", what.toRawUTF8());
        if (! ok) ++failures;
    }

    /** Through VST3 a host sees numeric parameter IDs, so hosted parameters are
        found by their display name, taken from a reference instance. */
    /** Created on first use, destroyed explicitly before JUCE shuts down. */
    std::unique_ptr<EhoAudioProcessor>& reference()
    {
        static std::unique_ptr<EhoAudioProcessor> instance;
        if (instance == nullptr) instance = std::make_unique<EhoAudioProcessor>();
        return instance;
    }

    juce::String displayNameFor (const juce::String& id)
    {
        if (auto* p = reference()->getState().getParameter (id))
            return p->getName (64);
        return {};
    }

    int expectedParameterCount()
    {
        return reference()->getParameters().size();
    }

    bool isOurs (juce::AudioProcessorParameter* p)
    {
        const auto n = p->getName (64);
        return ! n.startsWith ("MIDI CC")    // JUCE's VST3 MIDI-CC emulation parameters
            && n != "Bypass"                 // host bypass added by the VST3 wrapper
            && n != "Program";               // program-change parameter added by the VST3 wrapper
    }

    juce::AudioProcessorParameter* findParam (juce::AudioProcessor& p, const juce::String& id)
    {
        const auto name = displayNameFor (id);
        for (auto* param : p.getParameters())
            if (param->getName (64) == name)
                return param;
        return nullptr;
    }

    void setPlain (juce::AudioProcessor& p, const juce::String& id, float plainValue)
    {
        auto* param = findParam (p, id);
        if (param == nullptr) { check (false, "parameter exists: " + id); return; }

        // Map a plain value through the parameter's own text conversion so the
        // test does not depend on internal ranges.
        float best = 0.0f, bestErr = 1.0e9f;
        for (int i = 0; i <= 4000; ++i)
        {
            const float n = (float) i / 4000.0f;
            const float v = param->getText (n, 64).retainCharacters ("-0123456789.").getFloatValue();
            if (std::abs (v - plainValue) < bestErr) { bestErr = std::abs (v - plainValue); best = n; }
        }
        param->setValueNotifyingHost (best);
    }

    juce::AudioBuffer<float> render (juce::AudioProcessor& p, juce::AudioBuffer<float> input, int block)
    {
        juce::MidiBuffer midi;
        for (int start = 0; start < input.getNumSamples(); start += block)
        {
            const int n = juce::jmin (block, input.getNumSamples() - start);
            juce::AudioBuffer<float> view (input.getArrayOfWritePointers(), input.getNumChannels(), start, n);
            p.processBlock (view, midi);
        }
        return input;
    }

    float maxAbs (const juce::AudioBuffer<float>& b, int from = 0, int to = -1)
    {
        if (to < 0) to = b.getNumSamples();
        float m = 0.0f;
        for (int c = 0; c < b.getNumChannels(); ++c)
            m = juce::jmax (m, b.getMagnitude (c, from, to - from));
        return m;
    }

    bool allFinite (const juce::AudioBuffer<float>& b)
    {
        for (int c = 0; c < b.getNumChannels(); ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
                if (! std::isfinite (b.getSample (c, i))) return false;
        return true;
    }

    // -------------------------------------------------------------------------
    void testHostedVST3 (const juce::File& pluginFile)
    {
        std::puts ("A) Hosted VST3 binary");

        juce::VST3PluginFormat format;
        juce::OwnedArray<juce::PluginDescription> found;
        format.findAllTypesForFile (found, pluginFile.getFullPathName());
        check (found.size() == 1, "VST3 scanned: " + juce::String (found.size()) + " plugin(s) in " + pluginFile.getFileName());
        if (found.isEmpty()) return;

        const auto& desc = *found[0];
        std::printf ("     name=%s  manufacturer=%s  category=%s  version=%s\n",
                     desc.name.toRawUTF8(), desc.manufacturerName.toRawUTF8(),
                     desc.category.toRawUTF8(), desc.version.toRawUTF8());

        juce::String error;
        auto plugin = format.createInstanceFromDescription (desc, 48000.0, 512, error);
        check (plugin != nullptr, "instance created " + error);
        if (plugin == nullptr) return;

        // ---- parameters -------------------------------------------------------
        const juce::StringArray expected { "head1_time", "head1_level", "head1_pan", "head1_fb", "head1_on",
                                           "head4_time", "head4_on", "drum_speed", "fb_master", "mode",
                                           "in_gain", "out_gain", "mix", "width" };
        bool allThere = true;
        for (auto& id : expected)
            allThere = allThere && findParam (*plugin, id) != nullptr;
        check (allThere, "stable parameter IDs exposed to host (" + juce::String (plugin->getParameters().size()) + " parameters)");
        bool hasBypass = false;
        for (auto* p : plugin->getParameters()) hasBypass = hasBypass || p->getName (64) == "Bypass";
        check (hasBypass, "VST3 host bypass parameter present");

        int ours = 0, midiCC = 0;
        bool automatable = true;
        for (auto* p : plugin->getParameters())
        {
            if (isOurs (p)) { ++ours; automatable = automatable && p->isAutomatable(); }
            else if (p->getName (64).startsWith ("MIDI CC")) { ++midiCC; }
        }
        check (ours == expectedParameterCount(), "plugin parameters: " + juce::String (ours) + " (expected "
               + juce::String (expectedParameterCount()) + "); plus "
               + juce::String (midiCC) + " hidden MIDI-CC parameters added by JUCE for VST3 MIDI input");
        check (automatable, "all plugin parameters automatable");

        // ---- bus layouts ----------------------------------------------------------
        auto layoutOk = [&] (juce::AudioChannelSet in, juce::AudioChannelSet out)
        {
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses.add (in);
            l.outputBuses.add (out);
            return plugin->checkBusesLayoutSupported (l);
        };
        check (layoutOk (juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo()), "layout stereo -> stereo");
        check (layoutOk (juce::AudioChannelSet::mono(),   juce::AudioChannelSet::stereo()), "layout mono -> stereo");
        check (layoutOk (juce::AudioChannelSet::mono(),   juce::AudioChannelSet::mono()),   "layout mono -> mono");
        check (! layoutOk (juce::AudioChannelSet::stereo(), juce::AudioChannelSet::mono()), "layout stereo -> mono rejected");
        check (plugin->acceptsMidi(), "accepts MIDI input (for Drum Shake / Random triggers)");

        // ---- factory presets as the host's program list --------------------------------
        check (plugin->getNumPrograms() == 100, "host program list: " + juce::String (plugin->getNumPrograms()) + " factory presets");
        check (plugin->getProgramName (0) == "Classic Echorec" && plugin->getProgramName (99) == "Oscillator Bank",
               "program names visible to host: 1 = '" + plugin->getProgramName (0) + "', 100 = '" + plugin->getProgramName (99) + "'");
        {
            EhoAudioProcessor reference;   // only used to convert plain preset values to normalised ones
            int mismatches = 0, values = 0;
            for (int i = 0; i < 100; ++i)
            {
                plugin->setCurrentProgram (i);
                for (auto& [id, plain] : eho::presets::PresetManager::getPlainValues (i))
                {
                    ++values;
                    const float expected = reference.getState().getParameter (id)->convertTo0to1 (plain);
                    auto* hosted = findParam (*plugin, id);
                    if (hosted == nullptr || std::abs (hosted->getValue() - expected) > 1.0e-4f)
                    {
                        if (++mismatches <= 12)
                            std::printf ("     preset %d '%s': %s expected %.5f, host has %.5f\n", i + 1,
                                         plugin->getProgramName (i).toRawUTF8(), id.toRawUTF8(), expected,
                                         hosted != nullptr ? hosted->getValue() : -1.0f);
                    }
                }
            }
            check (mismatches == 0, "all 100 presets selected through the VST3 program list set their parameters exactly ("
                   + juce::String (mismatches) + " mismatches in " + juce::String (values) + " values)");
        }

        // ---- echo timing through the real binary --------------------------------------
        plugin->setPlayConfigDetails (2, 2, 48000.0, 512);
        for (auto* p : plugin->getParameters())          // start from defaults (the program test changed everything)
            if (isOurs (p)) p->setValueNotifyingHost (p->getDefaultValue());
        // bare drum for an exact timing measurement: no modulation, no coloration
        for (auto id : { "wow", "flutter", "drift", "saturation", "hysteresis", "degradation", "noise", "mech_noise",
                         "drive", "oversampling", "wear" })
            if (auto* p = findParam (*plugin, id)) p->setValueNotifyingHost (0.0f);
        setPlain (*plugin, "mix", 100.0f);
        setPlain (*plugin, "fb_master", 0.0f);
        for (int h = 1; h <= 4; ++h)
        {
            juce::NormalisableRange<float> timeRange (1.0f, 2000.0f);   // same as ParameterLayout.cpp
            timeRange.setSkewForCentre (300.0f);
            findParam (*plugin, "head" + juce::String (h) + "_time")->setValueNotifyingHost (timeRange.convertTo0to1 (100.0f * (float) h));
            setPlain (*plugin, "head" + juce::String (h) + "_pan", 0.0f);
            setPlain (*plugin, "head" + juce::String (h) + "_level", 50.0f);
        }
        plugin->prepareToPlay (48000.0, 512);

        juce::AudioBuffer<float> impulse (2, 48000);
        impulse.clear();
        impulse.setSample (0, 0, 1.0f);
        impulse.setSample (1, 0, 1.0f);
        auto out = render (*plugin, impulse, 512);

        bool timing = true;
        for (int h = 1; h <= 4; ++h)
        {
            // find the peak in a ±50-sample window around the expected position
            const int expectedPos = 4800 * h;
            int best = expectedPos - 50;
            for (int i = expectedPos - 50; i <= expectedPos + 50; ++i)
                if (std::abs (out.getSample (0, i)) > std::abs (out.getSample (0, best))) best = i;
            std::printf ("     head %d echo at sample %d (expected ~%d), level %.3f\n", h, best, expectedPos, out.getSample (0, best));
            timing = timing && std::abs (best - expectedPos) <= 3 && out.getSample (0, best) > 0.45f;
        }
        check (timing, "four echoes from one drum at 100/200/300/400 ms (within 3 samples; host values are float-quantised)");

        // ---- automation stress at tiny buffers ------------------------------------------------
        juce::Random rng (42);
        juce::AudioBuffer<float> noise (2, 48000 * 10);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < noise.getNumSamples(); ++i)
                noise.setSample (c, i, (rng.nextFloat() * 2.0f - 1.0f) * 0.5f);

        plugin->releaseResources();
        plugin->prepareToPlay (48000.0, 32);
        juce::MidiBuffer midi;
        auto params = plugin->getParameters();
        for (int start = 0; start < noise.getNumSamples(); start += 32)
        {
            if ((start / 32) % 8 == 0)
                for (auto* p : params)
                    p->setValueNotifyingHost (rng.nextFloat());

            juce::AudioBuffer<float> view (noise.getArrayOfWritePointers(), 2, start, 32);
            plugin->processBlock (view, midi);
        }
        check (allFinite (noise) && maxAbs (noise) <= 4.0f,
               "10 s random automation of ALL parameters every 256 samples at 32-sample blocks: finite, peak "
               + juce::String (maxAbs (noise), 3));

        // ---- sample-rate changes -----------------------------------------------------------------
        bool srOk = true;
        for (double sr : { 44100.0, 88200.0, 96000.0, 192000.0, 48000.0 })
        {
            plugin->releaseResources();
            plugin->setPlayConfigDetails (2, 2, sr, 256);
            plugin->prepareToPlay (sr, 256);
            juce::AudioBuffer<float> b (2, (int) sr / 2);
            b.clear();
            b.setSample (0, 0, 1.0f);
            auto r = render (*plugin, b, 256);
            srOk = srOk && allFinite (r);
        }
        check (srOk, "prepare/process at 44.1, 88.2, 96, 192, 48 kHz");

        // ---- state save / restore into a NEW instance ---------------------------------------------
        setPlain (*plugin, "head2_time", 437.0f);
        setPlain (*plugin, "mode", 1.0f);
        if (auto* p = findParam (*plugin, "mode")) p->setValueNotifyingHost (1.0f);
        if (auto* p = findParam (*plugin, "head3_on")) p->setValueNotifyingHost (0.0f);

        juce::MemoryBlock state;
        plugin->getStateInformation (state);

        auto second = format.createInstanceFromDescription (desc, 48000.0, 512, error);
        second->setStateInformation (state.getData(), (int) state.getSize());

        // Compare the displayed values: stepped parameters (pan, on/off, mode)
        // legitimately snap the raw host value to their grid.
        bool same = true;
        int compared = 0;
        for (int i = 0; i < params.size(); ++i)
        {
            if (! isOurs (params[i])) continue;
            ++compared;
            const auto a = params[i]->getCurrentValueAsText();
            const auto b = second->getParameters()[i]->getCurrentValueAsText();
            if (a != b)
            {
                same = false;
                std::printf ("     mismatch %s: %s vs %s\n", params[i]->getName (64).toRawUTF8(), a.toRawUTF8(), b.toRawUTF8());
            }
        }
        check (second->getCurrentProgram() == plugin->getCurrentProgram(),
               "current preset restored with the session (" + plugin->getProgramName (plugin->getCurrentProgram()) + ")");
        check (same && compared == expectedParameterCount(), "state restored into a new instance: all " + juce::String (compared) + " parameters identical ("
               + juce::String ((int) state.getSize()) + " bytes)");

        plugin->releaseResources();
    }

    // -------------------------------------------------------------------------
    void snapshotEditor (const juce::File& outDir)
    {
        std::puts ("B) Editor rendering");
        EhoAudioProcessor processor;
        processor.setPlayConfigDetails (2, 2, 48000.0, 512);
        processor.getPresetManager().load (0);   // "Classic Echorec"
        processor.prepareToPlay (48000.0, 512);

        // feed some audio so head indicators and drum position are live
        juce::AudioBuffer<float> b (2, 48000);
        juce::Random rng (3);
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (0, i, i < 24000 ? 0.4f * std::sin ((float) i * 0.04f) * std::exp (-(float) (i % 6000) / 2500.0f) : 0.0f), b.setSample (1, i, b.getSample (0, i));
        b.setSize (2, 24000, true);
        render (processor, b, 512);

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
        check (editor != nullptr, "editor created");
        if (editor == nullptr) return;

        check (editor->isResizable(), "editor is resizable");

        struct Size { const char* name; int w; };
        for (auto s : { Size { "S", 1050 }, Size { "M", 1400 }, Size { "L", 1820 } })
        {
            editor->setSize (s.w, juce::roundToInt ((float) s.w * 387.0f / 1400.0f));
            // let timers (drum display) tick once
            juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
            auto img = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
            auto file = outDir.getChildFile (juce::String ("gui_") + s.name + ".png");
            file.deleteFile();
            juce::FileOutputStream os (file);
            juce::PNGImageFormat().writeImageToStream (img, os);
            check (img.getWidth() == s.w, juce::String ("snapshot ") + s.name + " " + juce::String (img.getWidth()) + "x"
                   + juce::String (img.getHeight()) + " -> " + file.getFileName());
        }

        // every page at the medium size
        if (auto* ed = dynamic_cast<eho::gui::EhoEditor*> (editor.get()))
        {
            editor->setSize (1400, 387);
            for (int page = 0; page < eho::gui::EhoEditor::kNumPages; ++page)
            {
                ed->setPage (page);
                juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
                auto img = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
                auto file = outDir.getChildFile ("gui_page" + juce::String (page + 1) + ".png");
                file.deleteFile();
                juce::FileOutputStream os (file);
                juce::PNGImageFormat().writeImageToStream (img, os);
                check (img.isValid(), "snapshot of page " + juce::String (page + 1) + " -> " + file.getFileName());
            }
            ed->setPage (0);
        }

        // state remembers the editor size
        editor->setSize (1820, juce::roundToInt (1820.0f * 387.0f / 1400.0f));
        check (processor.getSavedEditorWidth() == 1820, "editor size stored in plugin state");
        editor.reset();
        processor.releaseResources();
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;

    if (argc < 2)
    {
        std::puts ("Usage: EhoHostTest <path-to-EHOMUNIZAM.vst3> [snapshot-dir]");
        return 2;
    }

    testHostedVST3 (juce::File (juce::String (argv[1])));

    const juce::File outDir (argc > 2 ? juce::String (argv[2]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();
    snapshotEditor (outDir);

    proof::Result R;
    proof::proveConnections (R);
    proof::proveFeatures (R);
    proof::provePresets (R);
    failures += R.failed;

    juce::StringArray report;
    report.add ("# EHOMUNIZAM - Verification report");
    report.add ("");
    report.add ("Generated automatically by `EhoHostTest` on " + juce::Time::getCurrentTime().toString (true, true, false, true)
                + " (plugin version " + juce::String (JucePlugin_VersionString) + ", JUCE " + juce::SystemStats::getJUCEVersion().fromFirstOccurrenceOf ("v", false, false) + ").");
    report.add ("Nothing in this file is written by hand: every line is the outcome of a test that operates the real "
                "editor components and the real processor.");
    report.add ("");
    report.add ("**Summary: " + juce::String (R.passed) + " proof checks passed, " + juce::String (R.failed) + " failed.**");
    report.add ("");
    report.addArray (R.report);
    const auto reportFile = outDir.getChildFile ("VERIFICATION_REPORT.md");
    reportFile.replaceWithText (report.joinIntoString ("\n") + "\n");
    std::printf ("\nReport written to %s\n", reportFile.getFullPathName().toRawUTF8());

    reference().reset();

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL HOST TESTS PASSED" : "HOST TESTS FAILED",
                 failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
