// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/PluginProcessor.h
// =============================================================================
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/DrumEchoEngine.h"
#include "params/ParameterLayout.h"
#include "presets/PresetManager.h"
#include "presets/UserPresetStore.h"
#include "random/RandomEngine.h"
#include "midi/MidiMapping.h"
#include "midi/MidiOutput.h"

class EhoAudioProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    EhoAudioProcessor();
    ~EhoAudioProcessor() override;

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
    bool acceptsMidi() const override                       { return true; }
    bool producesMidi() const override                      { return true; }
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

    // ---- Plugin-specific (message thread unless noted) -----------------------
    juce::AudioProcessorValueTreeState& getState() noexcept     { return state; }
    eho::presets::PresetManager& getPresetManager() noexcept    { return presetManager; }
    eho::presets::UserPresetStore& getUserPresets() noexcept    { return userPresets; }
    eho::random::RandomEngine& getRandomEngine() noexcept       { return randomEngine; }
    eho::midi::MidiMapping& getMidiMapping() noexcept           { return midiMapping; }
    const eho::dsp::DrumEchoEngine& getEngine() const noexcept  { return engine; }

    /** RANDOM with the mode currently selected (GUI button, MIDI, automation). */
    void triggerRandom();
    /** Tap tempo: sets the internal tempo and switches the tempo source to Internal. */
    void tapTempo();

    // ---- read-outs for the GUI (lock-free) ----------------------------------------
    enum class TempoOrigin : int { internal = 0, host = 1, midiClock = 2 };
    float getTempoInUse() const noexcept                { return tempoInUse.load(); }
    TempoOrigin getTempoOrigin() const noexcept         { return (TempoOrigin) tempoOrigin.load(); }
    bool  isHostPlaying() const noexcept                { return hostPlaying.load(); }
    float getHeadTimeInUse (int head) const noexcept    { return headTimeInUse[(size_t) head].load(); }
    juce::uint32 getMidiActivity() const noexcept       { return midiActivity.load(); }

    /** Editor width / page remembered with the session (message thread only). */
    int  getSavedEditorWidth() const;
    void setSavedEditorWidth (int width);
    int  getSavedEditorPage() const;
    void setSavedEditorPage (int page);

    /** Version of the saved state format. 1 = v0.1/v0.2, 2 = v1.0. */
    static constexpr int kStateVersion = 2;

private:
    void timerCallback() override;
    void updateTempo (int numSamples);
    void handleIncomingMidi (const juce::MidiBuffer&, int numSamples);

    juce::AudioProcessorValueTreeState state;
    eho::ParameterSnapshot snapshot;
    eho::presets::PresetManager presetManager { state };
    eho::presets::UserPresetStore userPresets { state };
    eho::random::RandomEngine randomEngine { state };
    eho::midi::MidiMapping midiMapping;
    eho::midi::MidiOutputGenerator midiOutput;

    eho::dsp::DrumEchoEngine engine;
    eho::dsp::EngineParameters engineParams;
    eho::ControlValues controls;

    // ---- audio-thread state ---------------------------------------------------------
    struct ShakeEvent { int position = 0; bool press = false; float velocity = 1.0f; };
    std::array<ShakeEvent, 64> shakeEvents {};
    int numShakeEvents = 0;
    bool previousShakeButton = false, previousRandomGo = false;

    double currentSampleRate = 48000.0;
    juce::int64 sampleCounter = 0;
    juce::int64 lastClockTick = -1;
    double clockIntervalAverage = 0.0;   // samples per MIDI clock tick
    float midiClockBpm = 0.0f;

    std::atomic<float> tempoInUse { 120.0f };
    std::atomic<int>   tempoOrigin { 0 };
    std::atomic<bool>  hostPlaying { false };
    std::array<std::atomic<float>, eho::dsp::kNumHeads> headTimeInUse {};
    std::atomic<juce::uint32> midiActivity { 0 };
    std::atomic<bool>  randomRequested { false };

    // ---- message-thread state ------------------------------------------------------------
    juce::Array<double> tapTimes;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EhoAudioProcessor)
};
