#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // name, grave, on, saturacao, tipo, sub, freq, mono, mix, saida
    const FactoryPreset presets[] = {
        { "Padr\xc3\xa3o",           50.0f, true,  25.0f, 0,  0.0f, 110.0f, false, 100.0f,  0.0f },
        { "808 Pesado",       75.0f, true,  35.0f, 0, 30.0f,  90.0f, true,  100.0f, -1.0f },
        { "Funk Pared\xc3\xa3o",     85.0f, true,  45.0f, 0, 25.0f, 100.0f, true,  100.0f, -2.0f },
        { "Trap Sujo",        70.0f, true,  70.0f, 2, 15.0f, 120.0f, true,  100.0f, -2.0f },
        { "Baixo Limpo",      40.0f, true,  10.0f, 1,  0.0f, 100.0f, false, 100.0f,  0.0f },
        { "Baixo Rock",       45.0f, true,  80.0f, 2,  0.0f, 150.0f, false, 100.0f, -2.0f },
        { "Quente (Fita)",    35.0f, true,  50.0f, 1,  0.0f, 120.0f, false, 100.0f,  0.0f },
        { "S\xc3\xb3 Sub",           30.0f, true,   0.0f, 1, 60.0f,  80.0f, true,  100.0f,  0.0f },
        { "Grave Mono (Mix)",  0.0f, true,   0.0f, 0,  0.0f, 120.0f, true,  100.0f,  0.0f },
        { "Neutro",            0.0f, false,  0.0f, 0,  0.0f, 110.0f, false, 100.0f,  0.0f },
    };
    constexpr int numPresets = (int) (sizeof (presets) / sizeof (presets[0]));
}

const juce::StringArray& SubforgeProcessor::satTypeNames()
{
    static const juce::StringArray names { juce::String (juce::CharPointer_UTF8 ("V\xc3\xa1lvula")), "Fita", "Fuzz" };
    return names;
}

SubforgeProcessor::SubforgeProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Subforge", createLayout())
{
    pBass = apvts.getRawParameterValue (ParamIDs::bass);
    pOn   = apvts.getRawParameterValue (ParamIDs::boostOn);
    pSat  = apvts.getRawParameterValue (ParamIDs::saturation);
    pType = apvts.getRawParameterValue (ParamIDs::satType);
    pSub  = apvts.getRawParameterValue (ParamIDs::sub);
    pFreq = apvts.getRawParameterValue (ParamIDs::freq);
    pMono = apvts.getRawParameterValue (ParamIDs::mono);
    pMix  = apvts.getRawParameterValue (ParamIDs::mix);
    pOut  = apvts.getRawParameterValue (ParamIDs::output);
}

juce::AudioProcessorValueTreeState::ParameterLayout SubforgeProcessor::createLayout()
{
    using namespace juce;

    auto percent = AudioParameterFloatAttributes()
                       .withLabel ("%")
                       .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + "%"; })
                       .withValueFromStringFunction ([] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); });

    auto onOff = [] (bool v, int) { return v ? String ("ON") : String ("OFF"); };

    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::bass, 1 }, "Grave", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, percent));

    params.push_back (std::make_unique<AudioParameterBool> (
        ParameterID { ParamIDs::boostOn, 1 }, "Ganho do Grave", true,
        AudioParameterBoolAttributes().withStringFromValueFunction (onOff)));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::saturation, 1 }, String (CharPointer_UTF8 ("Satura\xc3\xa7\xc3\xa3o")),
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f, percent));

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::satType, 1 }, String (CharPointer_UTF8 ("Tipo de Satura\xc3\xa7\xc3\xa3o")),
        satTypeNames(), 0));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::sub, 1 }, "Sub", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, percent));

    NormalisableRange<float> freqRange (60.0f, 250.0f, 1.0f);
    freqRange.setSkewForCentre (120.0f);
    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::freq, 1 }, juce::String (juce::CharPointer_UTF8 ("Frequ\xc3\xaancia")), freqRange, 110.0f,
        AudioParameterFloatAttributes()
            .withLabel ("Hz")
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " Hz"; })
            .withValueFromStringFunction ([] (const String& t) { return t.retainCharacters ("0123456789.").getFloatValue(); })));

    params.push_back (std::make_unique<AudioParameterBool> (
        ParameterID { ParamIDs::mono, 1 }, "Grave Mono", false,
        AudioParameterBoolAttributes().withStringFromValueFunction (onOff)));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::mix, 1 }, "Mix", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, percent));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::output, 1 }, String (CharPointer_UTF8 ("Sa\xc3\xad" "da")),
        NormalisableRange<float> (-18.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes()
            .withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int)
                { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; })
            .withValueFromStringFunction ([] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); })));

    return { params.begin(), params.end() };
}

BassParams SubforgeProcessor::readParams() const noexcept
{
    BassParams p;
    p.bass       = pBass->load() * 0.01f;
    p.boostOn    = pOn->load() > 0.5f;
    p.saturation = pSat->load() * 0.01f;
    p.satType    = juce::jlimit (0, 2, (int) std::lround (pType->load()));
    p.sub        = pSub->load() * 0.01f;
    p.freqHz     = pFreq->load();
    p.mono       = pMono->load() > 0.5f;
    p.mix        = pMix->load() * 0.01f;
    p.outputDb   = pOut->load();
    return p;
}

bool SubforgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void SubforgeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.setParameters (readParams());
    engine.prepare (sampleRate, samplesPerBlock, juce::jmax (1, getTotalNumOutputChannels()));
    setLatencySamples (engine.getLatencySamples());
}

void SubforgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    engine.setParameters (readParams());
    engine.process (buffer);
}

//==============================================================================
int SubforgeProcessor::getNumPrograms() { return numPresets; }

const juce::String SubforgeProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, numPresets) ? juce::String (juce::CharPointer_UTF8 (presets[index].name))
                                                        : juce::String();
}

void SubforgeProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, numPresets))
        return;

    currentProgram = index;
    const auto& p = presets[index];

    auto set = [this] (const char* id, float plainValue)
    {
        if (auto* param = apvts.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
            param->endChangeGesture();
        }
    };

    set (ParamIDs::bass, p.bass);
    set (ParamIDs::boostOn, p.on ? 1.0f : 0.0f);
    set (ParamIDs::saturation, p.sat);
    set (ParamIDs::satType, (float) p.type);
    set (ParamIDs::sub, p.sub);
    set (ParamIDs::freq, p.freq);
    set (ParamIDs::mono, p.mono ? 1.0f : 0.0f);
    set (ParamIDs::mix, p.mix);
    set (ParamIDs::output, p.out);
}

//==============================================================================
juce::AudioProcessorEditor* SubforgeProcessor::createEditor()
{
    return new SubforgeEditor (*this);
}

void SubforgeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SubforgeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, numPresets - 1, (int) tree.getProperty ("preset", 0));
            apvts.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SubforgeProcessor();
}
