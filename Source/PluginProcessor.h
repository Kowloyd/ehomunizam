// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/PluginProcessor.h
// =============================================================================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/DrumEchoEngine.h"
#include "params/ParameterLayout.h"
#include "presets/PresetManager.h"

class EhoAudioProcessor final : public juce::AudioProcessor
{
public:
    EhoAudioProcessor();
    ~EhoAudioProcessor() override = default;

    // ---- AudioProcessor ------------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                         { return true; }

    const juce::String getName() const override             { return JucePlugin_Name; }
    bool acceptsMidi() const override                       { return true; }   // Drum Shake / Random triggers (Phase 3+)
    bool producesMidi() const override                      { return false; }  // MIDI out arrives in Phase 5
    bool isMidiEffect() const override                      { return false; }
    double getTailLengthSeconds() const override            { return 8.0; }

    // Factory presets are exposed to the host as its program list.
    int getNumPrograms() override                           { return presetManager.getNumPresets(); }
    int getCurrentProgram() override                        { return juce::jmax (0, presetManager.getCurrentIndex()); }
    void setCurrentProgram (int index) override             { presetManager.load (index); }
    const juce::String getProgramName (int index) override  { return presetManager.getName (index); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- Plugin-specific -----------------------------------------------------
    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
    eho::presets::PresetManager& getPresetManager() noexcept { return presetManager; }
    const eho::dsp::DrumEchoEngine& getEngine() const noexcept { return engine; }

    /** Editor width remembered with the session (message thread only). */
    int  getSavedEditorWidth() const;
    void setSavedEditorWidth (int width);

    /** Version of the saved state format. Increment when the format changes and
        add a migration in setStateInformation. */
    static constexpr int kStateVersion = 1;

private:
    juce::AudioProcessorValueTreeState state;
    eho::ParameterSnapshot snapshot;
    eho::presets::PresetManager presetManager { state };

    eho::dsp::DrumEchoEngine engine;
    eho::dsp::EngineParameters engineParams;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EhoAudioProcessor)
};
