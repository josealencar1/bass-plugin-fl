#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

//==============================================================================
/** Dark metal knobs with a hot red/orange value ring, styled combo boxes. */
class SubforgeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SubforgeLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle, juce::Slider&) override;

    juce::Label* createSliderTextBox (juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int w, int h, bool isDown, int bx, int by, int bw, int bh,
                       juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
};

//==============================================================================
/** Illuminated push button with an LED (ON / OFF / MONO). */
class PadButton : public juce::Button
{
public:
    PadButton (const juce::String& label, juce::Colour ledColour, float fontSize = 22.0f);
    void paintButton (juce::Graphics&, bool isOver, bool isDown) override;

private:
    juce::Colour led;
    float fontSize;
};

//==============================================================================
/** One segment of a segmented selector (saturation type). */
class SegmentButton : public juce::Button
{
public:
    enum class Edge { left, middle, right };
    SegmentButton (const juce::String& label, Edge edge);
    void paintButton (juce::Graphics&, bool isOver, bool isDown) override;

private:
    Edge edge;
};

//==============================================================================
/** Vertical level meter. GR mode draws downwards from the top. */
class LevelMeter : public juce::Component, public juce::SettableTooltipClient
{
public:
    LevelMeter (const juce::String& label, bool gainReduction);
    void setLevel (float valueDb);
    void paint (juce::Graphics&) override;

private:
    juce::String label;
    bool grMode;
    float displayDb = -100.0f, holdDb = -100.0f;
    int holdFrames = 0;
};

//==============================================================================
class SubforgeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SubforgeEditor (SubforgeProcessor&);
    ~SubforgeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int baseWidth  = 820;
    static constexpr int baseHeight = 540;

private:
    void timerCallback() override;
    void buildBackground();
    void drawPanel (juce::Graphics&, juce::Rectangle<float>, const juce::String& title,
                    const juce::String& subtitle) const;
    void setupKnob (juce::Slider&, const char* paramId, std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>&,
                    const juce::String& tooltip, bool small);

    SubforgeProcessor& processor;
    SubforgeLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 500 };

    // main controls
    juce::Slider bassKnob, satKnob;
    PadButton onButton  { "ON",  juce::Colour (0xffff3b1f) };
    PadButton offButton { "OFF", juce::Colour (0xff9aa3b0) };
    SegmentButton typeButtons[3] { { "", SegmentButton::Edge::left },
                                   { "", SegmentButton::Edge::middle },
                                   { "", SegmentButton::Edge::right } };

    // secondary controls
    juce::Slider subKnob, freqKnob, mixKnob, outKnob;
    PadButton monoButton { "MONO", juce::Colour (0xffffb21a), 17.0f };

    juce::ComboBox presetBox;
    LevelMeter inMeter { "IN", false }, outMeter { "OUT", false }, grMeter { "GR", true };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bassAtt, satAtt, subAtt, freqAtt, mixAtt, outAtt;
    std::unique_ptr<juce::ParameterAttachment> boostAtt, typeAtt, monoAtt;

    juce::Image background;
    juce::Rectangle<float> bassPanel, boostPanel, satPanel, meterPanel, extraPanel;
    juce::Rectangle<float> extraSlots[5];
    int shownPreset = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SubforgeEditor)
};
