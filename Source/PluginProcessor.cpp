#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // categoria, nome, grave, on, saturacao, tipo, sub, freq, mono, mix, saida, harmonicos, punch, duck
    const FactoryPreset presets[] = {
        { "Essenciais", "Padr\xc3\xa3o", 50.0f, true, 25.0f, 0, 0.0f, 110.0f, false, 100.0f, 0.0f, 30.0f, 0.0f, 0.0f },
        { "Essenciais", "Neutro", 0.0f, false, 0.0f, 0, 0.0f, 110.0f, false, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f },
        { "Essenciais", "S\xc3\xb3 Sub", 30.0f, true, 0.0f, 1, 60.0f, 80.0f, true, 100.0f, 0.0f, 0.0f, -10.0f, 0.0f },
        { "Essenciais", "Grave Mono (Mix)", 0.0f, true, 0.0f, 0, 0.0f, 120.0f, true, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f },
        { "Funk", "Funk Pared\xc3\xa3o", 85.0f, true, 45.0f, 0, 25.0f, 100.0f, true, 100.0f, -3.0f, 45.0f, 35.0f, 0.0f },
        { "Funk", "Mandel\xc3\xa3o", 80.0f, true, 65.0f, 2, 20.0f, 115.0f, true, 100.0f, -3.5f, 55.0f, 40.0f, 0.0f },
        { "Funk", "Tamborz\xc3\xa3o Seco", 60.0f, true, 30.0f, 0, 0.0f, 130.0f, true, 100.0f, -2.0f, 35.0f, 55.0f, 0.0f },
        { "Funk", "Funk Melody", 55.0f, true, 30.0f, 0, 10.0f, 110.0f, true, 100.0f, -1.0f, 45.0f, 10.0f, 0.0f },
        { "Funk", "Bruxaria", 70.0f, true, 55.0f, 2, 45.0f, 80.0f, true, 100.0f, -3.0f, 30.0f, -10.0f, 0.0f },
        { "Trap", "808 Pesado", 75.0f, true, 35.0f, 0, 45.0f, 80.0f, true, 100.0f, -2.0f, 30.0f, 0.0f, 0.0f },
        { "Trap", "808 Distorcido", 70.0f, true, 75.0f, 2, 10.0f, 110.0f, true, 100.0f, -3.0f, 55.0f, 10.0f, 0.0f },
        { "Trap", "808 Glide Limpo", 60.0f, true, 10.0f, 1, 20.0f, 90.0f, true, 100.0f, -1.0f, 40.0f, -15.0f, 0.0f },
        { "Trap", "Rage", 85.0f, true, 80.0f, 2, 30.0f, 120.0f, true, 100.0f, -4.5f, 65.0f, 25.0f, 0.0f },
        { "Trap", "Plugg Mel\xc3\xb3""dico", 50.0f, true, 25.0f, 1, 40.0f, 75.0f, true, 100.0f, -1.0f, 20.0f, -30.0f, 0.0f },
        { "Drill", "Drill UK Slide", 65.0f, true, 45.0f, 1, 20.0f, 80.0f, true, 100.0f, -2.0f, 35.0f, -20.0f, 0.0f },
        { "Drill", "Drill BR", 70.0f, true, 50.0f, 0, 5.0f, 120.0f, true, 100.0f, -3.0f, 45.0f, 60.0f, 0.0f },
        { "Drill", "Drill Kick + 808", 70.0f, true, 45.0f, 2, 15.0f, 95.0f, true, 100.0f, -2.0f, 50.0f, 15.0f, 70.0f },
        { "Phonk", "Phonk Cowbell", 85.0f, true, 80.0f, 0, 15.0f, 125.0f, true, 100.0f, -4.0f, 75.0f, 20.0f, 0.0f },
        { "Phonk", "Brazilian Phonk", 90.0f, true, 60.0f, 0, 35.0f, 100.0f, true, 100.0f, -4.5f, 55.0f, 45.0f, 0.0f },
        { "Phonk", "Drift Phonk", 75.0f, true, 85.0f, 2, 0.0f, 130.0f, true, 100.0f, -4.0f, 70.0f, 10.0f, 0.0f },
        { "Brasil", "Pagod\xc3\xa3o Baiano", 70.0f, true, 35.0f, 0, 15.0f, 110.0f, true, 100.0f, -2.0f, 40.0f, 45.0f, 0.0f },
        { "Brasil", "Piseiro", 55.0f, true, 25.0f, 1, 5.0f, 120.0f, true, 100.0f, -1.0f, 45.0f, 25.0f, 0.0f },
        { "Brasil", "Arrocha Grave", 60.0f, true, 30.0f, 1, 30.0f, 90.0f, true, 100.0f, -1.0f, 30.0f, -10.0f, 0.0f },
        { "Brasil", "Sertanejo", 35.0f, true, 20.0f, 0, 10.0f, 95.0f, true, 100.0f, 0.0f, 30.0f, 15.0f, 0.0f },
        { "Brasil", "Pagode Groove", 45.0f, true, 30.0f, 1, 5.0f, 140.0f, false, 100.0f, -1.5f, 40.0f, 30.0f, 0.0f },
        { "Latino", "Dembow", 60.0f, true, 25.0f, 0, 10.0f, 105.0f, true, 100.0f, -2.0f, 35.0f, 40.0f, 25.0f },
        { "Latino", "Perreo Pesado", 70.0f, true, 30.0f, 1, 40.0f, 75.0f, true, 100.0f, -2.0f, 25.0f, -5.0f, 30.0f },
        { "Eletr\xc3\xb4nica", "House", 50.0f, true, 20.0f, 0, 10.0f, 100.0f, true, 100.0f, -1.0f, 30.0f, 15.0f, 40.0f },
        { "Eletr\xc3\xb4nica", "Tech House Rolling", 55.0f, true, 35.0f, 1, 0.0f, 120.0f, true, 100.0f, -1.0f, 40.0f, 20.0f, 50.0f },
        { "Eletr\xc3\xb4nica", "Techno Rumble", 70.0f, true, 45.0f, 1, 20.0f, 85.0f, true, 100.0f, -2.0f, 25.0f, -30.0f, 65.0f },
        { "Eletr\xc3\xb4nica", "Sidechain Pumping", 55.0f, true, 20.0f, 0, 10.0f, 110.0f, true, 100.0f, -1.0f, 30.0f, 0.0f, 85.0f },
        { "Eletr\xc3\xb4nica", "Dubstep / Riddim", 80.0f, true, 95.0f, 2, 20.0f, 160.0f, true, 100.0f, -5.0f, 70.0f, 40.0f, 0.0f },
        { "Eletr\xc3\xb4nica", "Drum & Bass Reese", 65.0f, true, 60.0f, 2, 30.0f, 150.0f, true, 100.0f, -3.0f, 60.0f, 0.0f, 0.0f },
        { "Hip Hop / R&B", "Boom Bap", 50.0f, true, 40.0f, 1, 10.0f, 100.0f, true, 100.0f, -1.0f, 35.0f, 25.0f, 0.0f },
        { "Hip Hop / R&B", "Lo-Fi Quente", 40.0f, true, 55.0f, 1, 15.0f, 100.0f, true, 85.0f, -1.0f, 20.0f, -25.0f, 0.0f },
        { "Hip Hop / R&B", "R&B Suave", 40.0f, true, 10.0f, 0, 15.0f, 95.0f, false, 100.0f, 0.0f, 35.0f, -5.0f, 0.0f },
        { "Baixo El\xc3\xa9trico", "Baixo Limpo", 40.0f, true, 10.0f, 1, 0.0f, 100.0f, false, 100.0f, 0.0f, 15.0f, 0.0f, 0.0f },
        { "Baixo El\xc3\xa9trico", "Baixo Rock", 45.0f, true, 80.0f, 2, 0.0f, 150.0f, false, 100.0f, -2.5f, 35.0f, 25.0f, 0.0f },
        { "Baixo El\xc3\xa9trico", "Metal Moderno", 50.0f, true, 70.0f, 2, 0.0f, 180.0f, true, 100.0f, -3.0f, 45.0f, 35.0f, 0.0f },
        { "Baixo El\xc3\xa9trico", "Slap", 40.0f, true, 15.0f, 0, 0.0f, 160.0f, false, 100.0f, -2.0f, 40.0f, 50.0f, 0.0f },
        { "Baixo El\xc3\xa9trico", "Jazz / Ac\xc3\xbastico", 25.0f, true, 10.0f, 1, 0.0f, 130.0f, false, 100.0f, 0.0f, 15.0f, -15.0f, 0.0f },
        { "Baixo El\xc3\xa9trico", "Fuzz Stoner", 45.0f, true, 90.0f, 2, 10.0f, 200.0f, false, 80.0f, -3.0f, 40.0f, 0.0f, 0.0f },
        { "Mixagem", "Celular / Fone", 30.0f, true, 15.0f, 1, 0.0f, 120.0f, true, 100.0f, 0.0f, 80.0f, 5.0f, 0.0f },
        { "Mixagem", "Som Automotivo", 80.0f, true, 20.0f, 1, 55.0f, 65.0f, true, 100.0f, -3.0f, 10.0f, -15.0f, 0.0f },
        { "Mixagem", "Kick + Baixo (Duck)", 60.0f, true, 30.0f, 0, 10.0f, 110.0f, true, 100.0f, -1.0f, 30.0f, 10.0f, 60.0f },
        { "Mixagem", "Paralelo Sutil", 55.0f, true, 50.0f, 0, 10.0f, 110.0f, true, 40.0f, 0.0f, 40.0f, 10.0f, 0.0f },
        { "Mixagem", "Master Sutil", 25.0f, true, 10.0f, 1, 0.0f, 110.0f, true, 100.0f, 0.0f, 15.0f, 0.0f, 0.0f },
        { "Mixagem", "Quente (Fita)", 35.0f, true, 50.0f, 1, 0.0f, 120.0f, false, 100.0f, 0.0f, 20.0f, -15.0f, 0.0f },
        { "Mixagem", "Resgatar Grave Fraco", 70.0f, true, 20.0f, 1, 40.0f, 90.0f, true, 100.0f, -1.0f, 60.0f, 0.0f, 0.0f },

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
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                          .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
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
    pHarm   = apvts.getRawParameterValue (ParamIDs::harmonics);
    pPunch  = apvts.getRawParameterValue (ParamIDs::punch);
    pDuck   = apvts.getRawParameterValue (ParamIDs::duck);
    pListen = apvts.getRawParameterValue (ParamIDs::listen);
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

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::harmonics, 1 }, String (CharPointer_UTF8 ("Harm\xc3\xb4nicos")),
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f, percent));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::punch, 1 }, "Punch", NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes()
            .withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { const int r = roundToInt (v); return (r > 0 ? "+" : "") + String (r) + "%"; })
            .withValueFromStringFunction ([] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); })));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::duck, 1 }, "Duck (Sidechain)", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, percent));

    params.push_back (std::make_unique<AudioParameterBool> (
        ParameterID { ParamIDs::listen, 1 }, "Ouvir Grave", false,
        AudioParameterBoolAttributes().withStringFromValueFunction (onOff)));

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
    p.harmonics  = pHarm->load() * 0.01f;
    p.punch      = pPunch->load() * 0.01f;
    p.duck       = pDuck->load() * 0.01f;
    p.listen     = pListen->load() > 0.5f;
    return p;
}

bool SubforgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    if (layouts.getMainInputChannelSet() != out)
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
            return false;
    }
    return true;
}

void SubforgeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.setParameters (readParams());
    engine.prepare (sampleRate, samplesPerBlock, juce::jmax (1, getMainBusNumOutputChannels()));
    setLatencySamples (engine.getLatencySamples());
}

void SubforgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int c = getMainBusNumInputChannels(); c < getMainBusNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    auto mainIO = getBusBuffer (buffer, false, 0);

    // sidechain buffer only *refers* to the host's channels: no allocation here
    auto* scBus = getBusCount (true) > 1 ? getBus (true, 1) : nullptr;
    const bool scActive = scBus != nullptr && scBus->isEnabled() && scBus->getNumberOfChannels() > 0;
    const auto sidechain = scActive ? getBusBuffer (buffer, true, 1) : juce::AudioBuffer<float>();
    const juce::AudioBuffer<float>* scPtr = scActive ? &sidechain : nullptr;

    engine.setParameters (readParams());
    engine.process (mainIO, scPtr);
}

//==============================================================================
int SubforgeProcessor::getNumPrograms() { return numPresets; }

const juce::String SubforgeProcessor::getProgramName (int index)
{
    if (! juce::isPositiveAndBelow (index, numPresets))
        return {};
    return juce::String (juce::CharPointer_UTF8 (presets[index].category)) + " - "
         + juce::String (juce::CharPointer_UTF8 (presets[index].name));
}

juce::String SubforgeProcessor::getPresetName (int index)
{
    return juce::isPositiveAndBelow (index, numPresets) ? juce::String (juce::CharPointer_UTF8 (presets[index].name)) : juce::String();
}

juce::String SubforgeProcessor::getPresetCategory (int index)
{
    return juce::isPositiveAndBelow (index, numPresets) ? juce::String (juce::CharPointer_UTF8 (presets[index].category)) : juce::String();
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
    set (ParamIDs::harmonics, p.harm);
    set (ParamIDs::punch, p.punch);
    set (ParamIDs::duck, p.duck);
    set (ParamIDs::listen, 0.0f);
}

//==============================================================================
void SubforgeProcessor::switchAB()
{
    abStore[abSlot] = apvts.copyState();
    abSlot = 1 - abSlot;
    if (abStore[abSlot].isValid())
        apvts.replaceState (abStore[abSlot].createCopy());
}

void SubforgeProcessor::copyCurrentToOther()
{
    abStore[1 - abSlot] = apvts.copyState();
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
    state.setProperty ("uiScale", uiScale, nullptr);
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
            uiScale = juce::jlimit (0.7f, 1.6f, (float) tree.getProperty ("uiScale", 1.0f));
            apvts.replaceState (tree);

            // Switches and choices (MONO, OUVIR GRAVE, ON, tipo) may hold an in-between
            // normalised value; replaceState skips them when the stored value already
            // matches, so snap every parameter to its exact restored value.
            for (auto* p : getParameters())
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                {
                    const float exact = rp->convertTo0to1 (rp->convertFrom0to1 (rp->getValue()));
                    if (std::abs (exact - rp->getValue()) > 1.0e-6f)
                        rp->setValueNotifyingHost (exact);
                }
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SubforgeProcessor();
}
