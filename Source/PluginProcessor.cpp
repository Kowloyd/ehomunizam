// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/PluginProcessor.cpp
// =============================================================================
#include "PluginProcessor.h"
#include "gui/PluginEditor.h"

namespace
{
    const juce::Identifier kStateType       { "EHOMUNIZAM" };
    const juce::Identifier kStateVersionKey { "stateVersion" };
    const juce::Identifier kEditorWidthKey  { "editorWidth" };
    const juce::Identifier kPresetIndexKey  { "presetIndex" };
}

EhoAudioProcessor::EhoAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, kStateType, eho::createParameterLayout()),
      snapshot (state)
{
    // Keep the host's program display (VST3 program list / AU factory presets)
    // in step with presets chosen in the editor or restored from a session.
    presetManager.onCurrentPresetChanged = [this]
    {
        updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
    };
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
    engine.prepare (sampleRate, getTotalNumInputChannels(), getTotalNumOutputChannels());
    snapshot.read (engineParams);
    engine.setParameters (engineParams, true);
}

void EhoAudioProcessor::reset()
{
    engine.reset();
}

void EhoAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midi*/)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn      = getTotalNumInputChannels();
    const int numOut     = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    // Parameters are read every block, even for empty blocks (some hosts send
    // zero-length blocks to flush automation).
    snapshot.read (engineParams);
    engine.setParameters (engineParams);

    if (numSamples == 0)
        return;

    // Defensive: a host must not change the layout without calling
    // prepareToPlay again, but if it does we output silence instead of crashing.
    if (numIn < 1 || numOut < 1 || numIn != engine.getNumTracks() || buffer.getNumChannels() < numOut)
    {
        buffer.clear();
        return;
    }

    const float* in[2] = { buffer.getReadPointer (0), buffer.getReadPointer (numIn > 1 ? 1 : 0) };
    float* out[2]      = { buffer.getWritePointer (0), buffer.getWritePointer (numOut > 1 ? 1 : 0) };

    engine.process (in, out, numSamples);

    for (int ch = numOut; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);
}

// -----------------------------------------------------------------------------
void EhoAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto tree = state.copyState();
    tree.setProperty (kStateVersionKey, kStateVersion, nullptr);
    tree.setProperty (kPresetIndexKey, presetManager.getCurrentIndex(), nullptr);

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
    juce::ignoreUnused (version);   // migrations for future state versions go here

    // Parameters missing from an older state (introduced in a later phase) are
    // set to their default value by the APVTS, so old sessions stay loadable.
    state.replaceState (tree);
    presetManager.setCurrentIndexWithoutLoading ((int) tree.getProperty (kPresetIndexKey, -1));
}

int EhoAudioProcessor::getSavedEditorWidth() const
{
    return (int) state.state.getProperty (kEditorWidthKey, 0);
}

void EhoAudioProcessor::setSavedEditorWidth (int width)
{
    state.state.setProperty (kEditorWidthKey, width, nullptr);
}

juce::AudioProcessorEditor* EhoAudioProcessor::createEditor()
{
    return new eho::gui::EhoEditor (*this);
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EhoAudioProcessor();
}
