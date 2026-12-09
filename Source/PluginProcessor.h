#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "BassEngine.h"

namespace ParamIDs
{
    inline constexpr auto bass       = "bass";
    inline constexpr auto boostOn    = "boostOn";
    inline constexpr auto saturation = "saturation";
}

class HazzardBassProcessor : public juce::AudioProcessor
{
public:
    HazzardBassProcessor();
    ~HazzardBassProcessor() override = default;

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

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    BassEngine engine;
    std::atomic<float>* bassParam = nullptr;
    std::atomic<float>* boostParam = nullptr;
    std::atomic<float>* satParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HazzardBassProcessor)
};
