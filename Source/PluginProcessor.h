#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "BassEngine.h"

namespace ParamIDs
{
    inline constexpr auto bass       = "bass";
    inline constexpr auto boostOn    = "boostOn";
    inline constexpr auto saturation = "saturation";
    inline constexpr auto satType    = "satType";
    inline constexpr auto sub        = "sub";
    inline constexpr auto freq       = "freq";
    inline constexpr auto mono       = "mono";
    inline constexpr auto mix        = "mix";
    inline constexpr auto output     = "output";
    inline constexpr auto harmonics  = "harmonics";
    inline constexpr auto harmColor  = "harmColor";
    inline constexpr auto punch      = "punch";
    inline constexpr auto duck       = "duck";
    inline constexpr auto listen     = "listen";
}

struct FactoryPreset
{
    const char* category;
    const char* name;
    const char* hint;
    float bass; bool on; float sat; int type; float sub; float freq; bool mono; float mix; float out;
    float harm; float punch; float duck; float color;
};

class SubforgeProcessor : public juce::AudioProcessor
{
public:
    SubforgeProcessor();
    ~SubforgeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    static juce::String getPresetName (int index);
    static juce::String getPresetCategory (int index);
    static juce::String getPresetHint (int index);
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    BassEngine& getEngine() noexcept { return engine; }

    static const juce::StringArray& satTypeNames();

    // A/B comparison (message thread only)
    void switchAB();
    static juce::File userPresetFolder();
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    void copyCurrentToOther();
    int getABSlot() const noexcept { return abSlot; }

    // window size (saved with the project)
    float uiScale = 1.0f;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    BassParams readParams() const noexcept;

    BassEngine engine;
    int currentProgram = 0;
    int abSlot = 0;
    juce::ValueTree abStore[2];

    std::atomic<float>* pBass = nullptr;
    std::atomic<float>* pOn = nullptr;
    std::atomic<float>* pSat = nullptr;
    std::atomic<float>* pType = nullptr;
    std::atomic<float>* pSub = nullptr;
    std::atomic<float>* pFreq = nullptr;
    std::atomic<float>* pMono = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pOut = nullptr;
    std::atomic<float>* pHarm = nullptr;
    std::atomic<float>* pColor = nullptr;
    std::atomic<float>* pPunch = nullptr;
    std::atomic<float>* pDuck = nullptr;
    std::atomic<float>* pListen = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SubforgeProcessor)
};
