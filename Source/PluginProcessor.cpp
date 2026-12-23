// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/PluginProcessor.cpp
// =============================================================================
#include "PluginProcessor.h"
#include "gui/PluginEditor.h"
#include "params/ParameterIDs.h"
#include "params/TempoSync.h"

namespace
{
    const juce::Identifier kStateType       { "EHOMUNIZAM" };
    const juce::Identifier kStateVersionKey { "stateVersion" };
    const juce::Identifier kEditorWidthKey  { "editorWidth" };
    const juce::Identifier kEditorPageKey   { "editorPage" };
    const juce::Identifier kPresetIndexKey  { "presetIndex" };
    const juce::Identifier kMidiMapType     { "MIDI_MAP" };
    const juce::Identifier kRandomType      { "RANDOM" };
}

EhoAudioProcessor::EhoAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, kStateType, eho::createParameterLayout()),
      snapshot (state)
{
    // A new instance starts on factory preset 1 (Classic Echorec), so the
    // program the host shows and the sound always agree.
    presetManager.load (0);

    // Keep the host's program display (VST3 program list / AU factory presets)
    // in step with presets chosen in the editor or restored from a session.
    presetManager.onCurrentPresetChanged = [this]
    {
        updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
    };

    for (auto& t : headTimeInUse) t.store (0.0f);

    // Message-thread worker: performs RANDOM requests coming from MIDI or
    // automation (they must notify the host, so they cannot run on the audio thread).
    startTimerHz (20);
}

EhoAudioProcessor::~EhoAudioProcessor()
{
    stopTimer();
}

// -----------------------------------------------------------------------------
bool EhoAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    const bool inOk  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();

    // Supported: mono→mono, mono→stereo, stereo→stereo.
    return inOk && outOk && in.size() <= out.size();
}

void EhoAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    // All allocation happens here, never in processBlock.
    currentSampleRate = sampleRate;
    engine.prepare (sampleRate, getTotalNumInputChannels(), getTotalNumOutputChannels());
    midiOutput.prepare (sampleRate);
    snapshot.read (engineParams);
    snapshot.read (controls);
    updateTempo (0);
    engine.setParameters (engineParams, true);
    previousShakeButton = controls.shakeButton;
    previousRandomGo = controls.randomGo;
    lastClockTick = -1;
    clockIntervalAverage = 0.0;
    midiClockBpm = 0.0f;
}

void EhoAudioProcessor::reset()
{
    engine.reset();
}

// -----------------------------------------------------------------------------
void EhoAudioProcessor::updateTempo (int numSamples)
{
    double hostBpm = 0.0;
    bool playing = false;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm())
                hostBpm = *bpm;
            playing = pos->getIsPlaying();
        }

    const bool clockFresh = midiClockBpm > 0.0f && lastClockTick >= 0
                         && (sampleCounter + numSamples - lastClockTick) < (juce::int64) (currentSampleRate * 0.5);

    double bpm = controls.tempoBpm;
    TempoOrigin origin = TempoOrigin::internal;
    if (controls.tempoSource == 0 && hostBpm > 0.0)      { bpm = hostBpm;      origin = TempoOrigin::host; }
    else if (controls.tempoSource == 2 && clockFresh)    { bpm = midiClockBpm; origin = TempoOrigin::midiClock; }

    tempoInUse.store ((float) bpm);
    tempoOrigin.store ((int) origin);
    hostPlaying.store (playing);

    for (size_t h = 0; h < (size_t) eho::dsp::kNumHeads; ++h)
    {
        const int division = controls.headSync[h];
        if (division > 0)
            engineParams.headTimeMs[h] = eho::sync::divisionToMs (division, bpm);
        headTimeInUse[h].store (engineParams.headTimeMs[h]);
    }
}

void EhoAudioProcessor::handleIncomingMidi (const juce::MidiBuffer& midi, int numSamples)
{
    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();
        const int position = juce::jlimit (0, juce::jmax (0, numSamples - 1), metadata.samplePosition);
        midiActivity.fetch_add (1);

        // MIDI clock in (24 ppq)
        if (message.isMidiClock())
        {
            const juce::int64 now = sampleCounter + position;
            if (lastClockTick >= 0)
            {
                const double interval = (double) (now - lastClockTick);
                if (interval > 0.0 && interval < currentSampleRate * 0.25)
                {
                    clockIntervalAverage = clockIntervalAverage <= 0.0 ? interval : clockIntervalAverage * 0.9 + interval * 0.1;
                    midiClockBpm = (float) (60.0 * currentSampleRate / (24.0 * clockIntervalAverage));
                }
            }
            lastClockTick = now;
            continue;
        }

        const auto r = midiMapping.handle (message, getParameters());
        if ((r.shakePress || r.shakeRelease) && numShakeEvents < (int) shakeEvents.size())
            shakeEvents[(size_t) numShakeEvents++] = { position, r.shakePress, r.velocity };
        if (r.randomTrigger)
            randomRequested.store (true);
    }
}

void EhoAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn      = getTotalNumInputChannels();
    const int numOut     = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    // Parameters are read every block, even for empty blocks (some hosts send
    // zero-length blocks to flush automation).
    snapshot.read (engineParams);
    snapshot.read (controls);
    updateTempo (numSamples);
    engine.setParameters (engineParams);

    // ---- DRUM SHAKE button / RANDOM button (automatable parameters) --------------
    numShakeEvents = 0;
    if (controls.shakeButton != previousShakeButton)
    {
        shakeEvents[(size_t) numShakeEvents++] = { 0, controls.shakeButton, 1.0f };
        previousShakeButton = controls.shakeButton;
    }
    if (controls.randomGo && ! previousRandomGo)
        randomRequested.store (true);
    previousRandomGo = controls.randomGo;

    // ---- MIDI in ------------------------------------------------------------------------
    handleIncomingMidi (midi, numSamples);

    if (numSamples == 0)
    {
        midi.clear();
        return;
    }

    // Defensive: a host must not change the layout without calling
    // prepareToPlay again, but if it does we output silence instead of crashing.
    if (numIn < 1 || numOut < 1 || numIn != engine.getNumTracks() || buffer.getNumChannels() < numOut)
    {
        buffer.clear();
        midi.clear();
        sampleCounter += numSamples;
        return;
    }

    const float* in[2] = { buffer.getReadPointer (0), buffer.getReadPointer (numIn > 1 ? 1 : 0) };
    float* out[2]      = { buffer.getWritePointer (0), buffer.getWritePointer (numOut > 1 ? 1 : 0) };

    // ---- MIDI out: echo-note onsets are detected on the dry input -------------------
    if (controls.midiOut == eho::midi::MidiOutputGenerator::echoNotes)
    {
        std::array<double, 4> delays {};
        std::array<float, 4> levels {};
        std::array<bool, 4> enabled {};
        for (size_t h = 0; h < 4; ++h)
        {
            delays[h]  = engineParams.headTimeMs[h] * 0.001 * currentSampleRate / juce::jmax (0.5f, engineParams.drumSpeed);
            levels[h]  = engineParams.headLevel[h];
            enabled[h] = engineParams.headEnabled[h];
        }
        midiOutput.detectOnsets (in, numIn, numSamples, delays, levels, enabled);
    }

    // ---- audio: split the block at DRUM SHAKE events (sample-accurate triggers) ---------
    int cursor = 0;
    auto run = [&] (int end)
    {
        if (end <= cursor) return;
        const float* inSub[2]  = { in[0] + cursor, in[1] + cursor };
        float*       outSub[2] = { out[0] + cursor, out[1] + cursor };
        engine.process (inSub, outSub, end - cursor);
        cursor = end;
    };

    for (int i = 0; i < numShakeEvents; ++i)
    {
        const auto& e = shakeEvents[(size_t) i];
        run (juce::jlimit (cursor, numSamples, e.position));
        if (e.press) engine.pressShake (e.velocity);
        else         engine.releaseShake();
    }
    run (numSamples);

    for (int ch = numOut; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    // ---- MIDI out: replace the incoming events with what we generate ---------------------
    midi.clear();
    const bool running = getTempoOrigin() == TempoOrigin::host ? isHostPlaying() : true;
    midiOutput.render (midi, numSamples, controls.midiOut, engine.getShakeLevel() > 0.01f, getTempoInUse(), running);

    sampleCounter += numSamples;
}

// -----------------------------------------------------------------------------
void EhoAudioProcessor::timerCallback()
{
    if (randomRequested.exchange (false))
        triggerRandom();
}

void EhoAudioProcessor::triggerRandom()
{
    const int mode = juce::roundToInt (state.getRawParameterValue (eho::ids::randomMode)->load());
    randomEngine.randomise ((eho::random::Mode) juce::jlimit (0, 4, mode));
}

void EhoAudioProcessor::tapTempo()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (! tapTimes.isEmpty() && now - tapTimes.getLast() > 2000.0)
        tapTimes.clear();                       // a pause starts a new tap sequence
    tapTimes.add (now);
    while (tapTimes.size() > 8) tapTimes.remove (0);

    if (tapTimes.size() < 2)
        return;

    const double interval = (tapTimes.getLast() - tapTimes.getFirst()) / (double) (tapTimes.size() - 1);
    const float bpm = (float) juce::jlimit (40.0, 300.0, 60000.0 / interval);

    auto setParam = [this] (const juce::String& id, float plain)
    {
        if (auto* p = state.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (plain));
            p->endChangeGesture();
        }
    };
    setParam (eho::ids::tempo, bpm);
    setParam (eho::ids::tempoSource, 1.0f);   // Internal
}

// -----------------------------------------------------------------------------
void EhoAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto tree = state.copyState();
    tree.setProperty (kStateVersionKey, kStateVersion, nullptr);
    tree.setProperty (kPresetIndexKey, presetManager.getCurrentIndex(), nullptr);
    tree.appendChild (midiMapping.toValueTree(), nullptr);
    tree.appendChild (randomEngine.toValueTree(), nullptr);

    if (auto xml = tree.createXml())
        copyXmlToBinary (*xml, destData);
}

void EhoAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (kStateType))
        return;   // not our state – keep current settings

    auto tree = juce::ValueTree::fromXml (*xml);
    const int version = tree.getProperty (kStateVersionKey, 1);
    juce::ignoreUnused (version);
    // Version 1 (v0.1/v0.2) → 2 (v1.0): only parameters were added. They are
    // missing from old states and the APVTS gives them their default value.

    // non-parameter data lives in child trees: take it out before replaceState
    const auto map = tree.getChildWithName (kMidiMapType);
    if (map.isValid())
    {
        midiMapping.fromValueTree (map);
        tree.removeChild (map, nullptr);
    }
    const auto rnd = tree.getChildWithName (kRandomType);
    if (rnd.isValid())
    {
        randomEngine.fromValueTree (rnd);
        tree.removeChild (rnd, nullptr);
    }

    state.replaceState (tree);

    // replaceState() skips a parameter whose plain value is already equal, so a
    // switch or selector the host left at an in-between normalised value (e.g.
    // 0.89 for "on") would keep reporting that value. Snap every parameter to
    // the exact normalised value of its plain value.
    for (auto* raw : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (raw))
        {
            const float exact = p->convertTo0to1 (p->convertFrom0to1 (p->getValue()));
            if (std::abs (exact - p->getValue()) > 1.0e-6f)
                p->setValueNotifyingHost (exact);
        }
    presetManager.setCurrentIndexWithoutLoading ((int) tree.getProperty (kPresetIndexKey, -1));
}

int EhoAudioProcessor::getSavedEditorWidth() const        { return (int) state.state.getProperty (kEditorWidthKey, 0); }
void EhoAudioProcessor::setSavedEditorWidth (int width)   { state.state.setProperty (kEditorWidthKey, width, nullptr); }
int EhoAudioProcessor::getSavedEditorPage() const         { return (int) state.state.getProperty (kEditorPageKey, 0); }
void EhoAudioProcessor::setSavedEditorPage (int page)     { state.state.setProperty (kEditorPageKey, page, nullptr); }

juce::AudioProcessorEditor* EhoAudioProcessor::createEditor()
{
    return new eho::gui::EhoEditor (*this);
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EhoAudioProcessor();
}
