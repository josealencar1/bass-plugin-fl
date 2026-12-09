#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "PluginProcessor.h"
#include "UpdateInfo.h"

//==============================================================================
/** Embedded Montserrat typefaces (OFL), identical on every machine. */
namespace Fonts
{
    enum class Weight { regular, semibold, extrabold };
    juce::Font get (float height, Weight w = Weight::semibold, float kerning = 0.0f);
}

//==============================================================================
class SubforgeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SubforgeLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int w, int h, bool isDown, int bx, int by, int bw, int bh,
                       juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;

    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
};

//==============================================================================
/** Illuminated pad with an LED (ON / OFF / MONO / OUVIR). */
class PadButton : public juce::Button
{
public:
    PadButton (const juce::String& label, juce::Colour ledColour, float fontSize = 20.0f);
    void paintButton (juce::Graphics&, bool isOver, bool isDown) override;

private:
    juce::Colour led;
    float fontSize;
};

//==============================================================================
/** Segment of a segmented selector (horizontal or vertical). */
class SegmentButton : public juce::Button
{
public:
    enum class Edge { first, middle, last, single };
    SegmentButton (const juce::String& label = {}, Edge edge = Edge::single, bool vertical = false);
    void setEdge (Edge e, bool isVertical) { edge = e; vertical = isVertical; repaint(); }
    void paintButton (juce::Graphics&, bool isOver, bool isDown) override;

private:
    Edge edge;
    bool vertical;
};

//==============================================================================
/** Small arrow button for the preset browser. */
class ArrowButton : public juce::Button
{
public:
    explicit ArrowButton (bool pointsRight);
    void paintButton (juce::Graphics&, bool isOver, bool isDown) override;

private:
    bool right;
};

//==============================================================================
/** Vertical level meter with dB scale. GR mode fills from the top. */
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
/** Live low-end spectrum (input vs output) with a draggable FREQ handle. */
class SpectrumView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit SpectrumView (SubforgeProcessor&);
    void update();   // call from a timer (GUI thread)

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    static constexpr int fftOrder = 13;
    static constexpr int fftSize  = 1 << fftOrder;
    static constexpr float minHz = 20.0f, maxHz = 2000.0f, minDb = -78.0f, maxDb = 0.0f;

    struct Curve
    {
        std::vector<float> ring = std::vector<float> ((size_t) fftSize, 0.0f);
        int writePos = 0;
        std::vector<float> db = std::vector<float> ((size_t) fftSize / 2, -100.0f);
    };

    void analyse (Curve&);
    juce::Path makePath (const Curve&, juce::Rectangle<float> area, bool closed) const;
    float freqToX (float f, juce::Rectangle<float> r) const;
    float xToFreq (float x, juce::Rectangle<float> r) const;
    float dbToY (float db, juce::Rectangle<float> r) const;
    juce::Rectangle<float> plotArea() const;
    bool nearHandle (juce::Point<float>) const;
    void setFreqFromX (float x);

    SubforgeProcessor& processor;
    juce::RangedAudioParameter& freqParam;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::vector<float> fftData = std::vector<float> ((size_t) fftSize * 2, 0.0f);
    std::vector<float> scratch = std::vector<float> ((size_t) fftSize, 0.0f);
    Curve input, output;
    bool dragging = false, hover = false;
};

//==============================================================================
/** Small footer pill shown when Subforge Manager has found a newer version.
    Reads a text file written by the Manager: no network access inside the DAW. */
class UpdatePill : public juce::Component, public juce::SettableTooltipClient
{
public:
    UpdatePill();
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { repaint(); }
    void mouseUp (const juce::MouseEvent&) override;
    bool hasUpdate() const { return newVersion.isNotEmpty(); }

private:
    juce::String newVersion;
};

//==============================================================================
/** The whole plugin UI, laid out at a fixed base size (scaled by the editor). */
class SubforgeView : public juce::Component, private juce::Timer
{
public:
    explicit SubforgeView (SubforgeProcessor&);
    ~SubforgeView() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int baseWidth  = 960;
    static constexpr int baseHeight = 640;

    /** Runs the GUI refresh manually (used by the preview tool). */
    void pumpForPreview (int frames);

private:
    void timerCallback() override;
    void buildBackground();
    void drawGlassPanel (juce::Graphics&, juce::Rectangle<float>, const juce::String& title,
                         const juce::String& subtitle) const;
    void setupKnob (juce::Slider&, const char* paramId,
                    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>&,
                    const juce::String& tooltip, bool small, double defaultValue);
    void stepPreset (int delta);
    void rebuildPresetMenu();
    void onPresetChosen (int id);
    void showPresetName();
    void askToSaveUserPreset();

    SubforgeProcessor& processor;

    juce::Slider bassKnob, satKnob;
    PadButton onButton  { "ON",  juce::Colour (0xffff5a1f) };
    PadButton offButton { "OFF", juce::Colour (0xffb8c0cc) };
    SegmentButton typeButtons[3];

    juce::Slider subKnob, harmKnob, colorKnob, punchKnob, duckKnob, freqKnob, mixKnob, outKnob;
    PadButton monoButton   { "MONO", juce::Colour (0xffffb21a), 13.0f };
    PadButton listenButton { "OUVIR GRAVE", juce::Colour (0xff3fc7ff), 12.0f };

    juce::ComboBox presetBox;
    ArrowButton prevPreset { false }, nextPreset { true };
    SegmentButton abButtons[2];
    SegmentButton copyButton { utf8Copy(), SegmentButton::Edge::single };
    SegmentButton saveButton { "SALVAR", SegmentButton::Edge::single };
    juce::Array<juce::File> userPresetFiles;
    juce::String userPresetName;
    static constexpr int openFolderId = 9999, userPresetBaseId = 10000;

    SpectrumView spectrum;
    UpdatePill updatePill;
    LevelMeter inMeter { "IN", false }, outMeter { "OUT", false }, grMeter { "GR", true };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
        bassAtt, satAtt, subAtt, harmAtt, colorAtt, punchAtt, duckAtt, freqAtt, mixAtt, outAtt;
    std::unique_ptr<juce::ParameterAttachment> boostAtt, typeAtt, monoAtt, listenAtt;

    juce::Image background;
    juce::Rectangle<float> bassPanel, boostPanel, satPanel, meterPanel, stripPanel, spectrumPanel;
    juce::Rectangle<float> stripSlots[9];
    int shownPreset = -1, shownAB = -1;

    static juce::String utf8Copy() { return "COPIAR"; }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SubforgeView)
};

//==============================================================================
class SubforgeEditor : public juce::AudioProcessorEditor
{
public:
    explicit SubforgeEditor (SubforgeProcessor&);
    ~SubforgeEditor() override;

    void resized() override;
    void pumpForPreview (int frames);

private:
    SubforgeProcessor& processor;
    SubforgeLookAndFeel lnf;
    SubforgeView view;
    juce::TooltipWindow tooltips { this, 450 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SubforgeEditor)
};
