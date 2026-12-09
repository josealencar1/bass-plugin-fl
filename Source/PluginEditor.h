#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

//==============================================================================
/** Custom look: dark metal knobs with a hot red/orange value ring. */
class HazzardLookAndFeel : public juce::LookAndFeel_V4
{
public:
    HazzardLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle, juce::Slider&) override;

    juce::Label* createSliderTextBox (juce::Slider&) override;
};

//==============================================================================
/** Big illuminated push button used for ON / OFF. */
class HazzardPadButton : public juce::Button
{
public:
    HazzardPadButton (const juce::String& label, juce::Colour ledColour);
    void paintButton (juce::Graphics&, bool isOver, bool isDown) override;

private:
    juce::Colour led;
};

//==============================================================================
class HazzardBassEditor : public juce::AudioProcessorEditor
{
public:
    explicit HazzardBassEditor (HazzardBassProcessor&);
    ~HazzardBassEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int baseWidth  = 640;
    static constexpr int baseHeight = 400;

private:
    void buildBackground();
    void updateBoostButtons (float value);
    void drawKnobPanel (juce::Graphics&, juce::Rectangle<float>, const juce::String& title,
                        const juce::String& subtitle) const;

    HazzardBassProcessor& processor;
    HazzardLookAndFeel lnf;

    juce::Slider bassKnob, satKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bassAtt, satAtt;

    HazzardPadButton onButton  { "ON",  juce::Colour (0xffff3b1f) };
    HazzardPadButton offButton { "OFF", juce::Colour (0xff8a8f99) };
    std::unique_ptr<juce::ParameterAttachment> boostAtt;

    juce::Image background;
    juce::Rectangle<float> bassPanel, satPanel, boostPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HazzardBassEditor)
};
