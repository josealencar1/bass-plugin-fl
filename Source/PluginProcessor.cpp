#include "PluginProcessor.h"
#include "PluginEditor.h"

HazzardBassProcessor::HazzardBassProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HazzardBass", createLayout())
{
    bassParam  = apvts.getRawParameterValue (ParamIDs::bass);
    boostParam = apvts.getRawParameterValue (ParamIDs::boostOn);
    satParam   = apvts.getRawParameterValue (ParamIDs::saturation);
}

juce::AudioProcessorValueTreeState::ParameterLayout HazzardBassProcessor::createLayout()
{
    using namespace juce;

    auto percent = AudioParameterFloatAttributes()
                       .withLabel ("%")
                       .withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v)) + "%"; });

    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::bass, 1 }, "Grave",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, percent));

    params.push_back (std::make_unique<AudioParameterBool> (
        ParameterID { ParamIDs::boostOn, 1 }, "Ganho do Grave", true,
        AudioParameterBoolAttributes().withStringFromValueFunction (
            [] (bool v, int) { return v ? String ("ON") : String ("OFF"); })));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::saturation, 1 }, String (CharPointer_UTF8 ("Satura\xc3\xa7\xc3\xa3o")),
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f, percent));

    return { params.begin(), params.end() };
}

bool HazzardBassProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void HazzardBassProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.setParameters (bassParam->load() * 0.01f, boostParam->load() > 0.5f, satParam->load() * 0.01f);
    engine.prepare (sampleRate, samplesPerBlock, juce::jmax (1, getTotalNumOutputChannels()));
    setLatencySamples (engine.getLatencySamples());
}

void HazzardBassProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    engine.setParameters (bassParam->load() * 0.01f, boostParam->load() > 0.5f, satParam->load() * 0.01f);
    engine.process (buffer);
}

juce::AudioProcessorEditor* HazzardBassProcessor::createEditor()
{
    return new HazzardBassEditor (*this);
}

void HazzardBassProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void HazzardBassProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HazzardBassProcessor();
}
