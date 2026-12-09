#include "PluginEditor.h"

namespace Palette
{
    const juce::Colour bgTop      { 0xff17131a };
    const juce::Colour bgBottom   { 0xff09080b };
    const juce::Colour panel      { 0xff121116 };
    const juce::Colour panelEdge  { 0xff2c2a33 };
    const juce::Colour hot        { 0xffff3b1f };
    const juce::Colour hotLight   { 0xffff8a1f };
    const juce::Colour text       { 0xffece8f0 };
    const juce::Colour textDim    { 0xff8d8896 };
    const juce::Colour hazardYel  { 0xffffc21a };
}

static juce::Font makeFont (float size, int style = juce::Font::bold)
{
    return juce::Font (juce::FontOptions (size, style));
}

static const juce::String tSaturacao = juce::String (juce::CharPointer_UTF8 ("SATURA\xc3\x87\xc3\x83O"));

//==============================================================================
HazzardLookAndFeel::HazzardLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId,       Palette::text);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId,  Palette::hot.withAlpha (0.4f));
    setColour (juce::TextEditor::focusedOutlineColourId, Palette::hot);
    setColour (juce::Label::textWhenEditingColourId,     Palette::text);
}

juce::Label* HazzardLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (makeFont (17.0f));
    l->setJustificationType (juce::Justification::centred);
    return l;
}

void HazzardLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                           float pos, float startAngle, float endAngle, juce::Slider& s)
{
    using namespace juce;

    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto  c      = bounds.getCentre();
    const float angle  = startAngle + pos * (endAngle - startAngle);
    const float alpha  = s.isEnabled() ? 1.0f : 0.4f;

    // tick marks
    constexpr int numTicks = 21;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t  = (float) i / (float) (numTicks - 1);
        const float a  = startAngle + t * (endAngle - startAngle);
        const bool big = (i % 5) == 0;
        const float r1 = radius - (big ? 9.0f : 6.0f);
        const float r2 = radius - 1.0f;
        const auto col = (t <= pos + 0.001f) ? Palette::hotLight.interpolatedWith (Palette::hot, t)
                                             : Colour (0xff3a3742);
        g.setColour (col.withMultipliedAlpha (alpha));
        g.drawLine (Line<float> (c.getPointOnCircumference (r1, a), c.getPointOnCircumference (r2, a)),
                    big ? 2.0f : 1.2f);
    }

    // track + value arc
    const float arcR = radius - 15.0f;
    Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (Colour (0xff24222a).withMultipliedAlpha (alpha));
    g.strokePath (track, PathStrokeType (6.0f, PathStrokeType::curved, PathStrokeType::rounded));

    if (pos > 0.0f)
    {
        Path value;
        value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);

        g.setColour (Palette::hot.withAlpha (0.18f * alpha)); // glow
        g.strokePath (value, PathStrokeType (14.0f, PathStrokeType::curved, PathStrokeType::rounded));

        ColourGradient grad (Palette::hotLight, c.x - arcR, c.y + arcR,
                             Palette::hot,      c.x + arcR, c.y - arcR, false);
        g.setGradientFill (grad);
        g.setOpacity (alpha);
        g.strokePath (value, PathStrokeType (6.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setOpacity (1.0f);
    }

    // knob body
    const float bodyR = arcR - 11.0f;
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - bodyR, c.y - bodyR + 4.0f, bodyR * 2.0f, bodyR * 2.0f); // drop shadow

    ColourGradient body (Colour (0xff4a4752), c.x, c.y - bodyR,
                         Colour (0xff141318), c.x, c.y + bodyR, false);
    g.setGradientFill (body);
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    g.setColour (Colour (0xff5d5a66));
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

    // brushed cap
    const float capR = bodyR * 0.74f;
    ColourGradient cap (Colour (0xff2e2c35), c.x - capR, c.y - capR,
                        Colour (0xff1a191f), c.x + capR, c.y + capR, false);
    g.setGradientFill (cap);
    g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);
    g.setColour (Colours::white.withAlpha (0.035f));
    for (float r = capR * 0.25f; r < capR; r += 2.5f)
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 0.6f);

    // pointer
    const auto p1 = c.getPointOnCircumference (bodyR * 0.25f, angle);
    const auto p2 = c.getPointOnCircumference (bodyR * 0.88f, angle);
    g.setColour (Palette::hot.withAlpha (0.35f * alpha));
    g.drawLine (Line<float> (p1, p2), 7.0f);
    g.setColour (Colour (0xfffff1e6).withMultipliedAlpha (alpha));
    g.drawLine (Line<float> (p1, p2), 3.0f);
}

//==============================================================================
HazzardPadButton::HazzardPadButton (const juce::String& label, juce::Colour ledColour)
    : juce::Button (label), led (ledColour)
{
    setClickingTogglesState (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void HazzardPadButton::paintButton (juce::Graphics& g, bool isOver, bool isDown)
{
    using namespace juce;

    const bool active = getToggleState();
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    constexpr float corner = 10.0f;

    // shadow
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), corner);

    Colour top    = active ? led.withMultipliedBrightness (0.55f) : Colour (0xff2a2830);
    Colour bottom = active ? led.withMultipliedBrightness (0.25f) : Colour (0xff141318);
    if (isOver) { top = top.brighter (0.15f); bottom = bottom.brighter (0.1f); }
    if (isDown) { std::swap (top, bottom); }

    g.setGradientFill (ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);

    if (active)
    {
        g.setColour (led.withAlpha (0.25f));
        g.drawRoundedRectangle (r.expanded (1.5f), corner + 1.5f, 4.0f);
    }
    g.setColour (active ? led : Colour (0xff3d3a45));
    g.drawRoundedRectangle (r, corner, 1.6f);

    // LED
    const float ledD = 12.0f;
    auto ledArea = Rectangle<float> (ledD, ledD).withCentre ({ r.getX() + 24.0f, r.getCentreY() });
    if (active)
    {
        g.setColour (led.withAlpha (0.35f));
        g.fillEllipse (ledArea.expanded (5.0f));
        g.setColour (led.brighter (0.6f));
    }
    else
    {
        g.setColour (Colour (0xff0b0a0d));
    }
    g.fillEllipse (ledArea);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (ledArea, 1.0f);

    g.setColour (active ? Colours::white : Palette::textDim);
    g.setFont (makeFont (22.0f));
    g.drawText (getButtonText(), r.withTrimmedLeft (30.0f), Justification::centred);
}

//==============================================================================
HazzardBassEditor::HazzardBassEditor (HazzardBassProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);

    for (auto* k : { &bassKnob, &satKnob })
    {
        k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 26);
        k->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                juce::MathConstants<float>::pi * 2.75f, true);
        k->setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
        k->setDoubleClickReturnValue (true, 50.0);
        k->setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
        k->setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        k->setColour (juce::Slider::textBoxTextColourId,       Palette::text);
        addAndMakeVisible (*k);
    }
    satKnob.setDoubleClickReturnValue (true, 25.0);

    bassAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, ParamIDs::bass, bassKnob);
    satAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, ParamIDs::saturation, satKnob);

    // Show whole percentages, accept typed values like "70" or "70%".
    for (auto* k : { &bassKnob, &satKnob })
    {
        k->textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + "%"; };
        k->valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789.").getDoubleValue(); };
        k->updateText();
    }

    auto* boostParam = processor.apvts.getParameter (ParamIDs::boostOn);
    boostAtt = std::make_unique<juce::ParameterAttachment> (*boostParam,
                                                            [this] (float v) { updateBoostButtons (v); });

    onButton.onClick  = [this] { boostAtt->setValueAsCompleteGesture (1.0f); };
    offButton.onClick = [this] { boostAtt->setValueAsCompleteGesture (0.0f); };
    addAndMakeVisible (onButton);
    addAndMakeVisible (offButton);

    boostAtt->sendInitialUpdate();

    setSize (baseWidth, baseHeight);
}

HazzardBassEditor::~HazzardBassEditor()
{
    setLookAndFeel (nullptr);
}

void HazzardBassEditor::updateBoostButtons (float value)
{
    const bool on = value > 0.5f;
    onButton.setToggleState (on, juce::dontSendNotification);
    offButton.setToggleState (! on, juce::dontSendNotification);
    bassKnob.setAlpha (on ? 1.0f : 0.45f);
    repaint();
}

//==============================================================================
void HazzardBassEditor::buildBackground()
{
    using namespace juce;

    const float scale = 2.0f; // render at 2x so it stays crisp on HiDPI screens
    const int W = getWidth(), H = getHeight();
    background = Image (Image::ARGB, roundToInt (W * scale), roundToInt (H * scale), true);

    Graphics g (background);
    g.addTransform (AffineTransform::scale (scale));

    auto area = getLocalBounds().toFloat();

    // base gradient
    g.setGradientFill (ColourGradient (Palette::bgTop, 0.0f, 0.0f, Palette::bgBottom, 0.0f, (float) H, false));
    g.fillAll();

    // red glow behind the logo
    g.setGradientFill (ColourGradient (Palette::hot.withAlpha (0.20f), 90.0f, 20.0f,
                                       Colours::transparentBlack, 420.0f, 220.0f, true));
    g.fillRect (area);

    // brushed-metal diagonal lines
    g.setColour (Colours::white.withAlpha (0.018f));
    for (int i = -H; i < W; i += 4)
        g.drawLine ((float) i, (float) H, (float) (i + H), 0.0f, 0.7f);

    // giant faint watermark
    {
        Graphics::ScopedSaveState s (g);
        g.addTransform (AffineTransform::rotation (-0.18f, area.getCentreX(), area.getCentreY()));
        g.setColour (Colours::white.withAlpha (0.03f));
        g.setFont (makeFont (170.0f));
        g.drawText ("HAZZARD", area.expanded (120.0f, 0.0f).translated (0.0f, 20.0f), Justification::centred);
    }

    // film grain
    {
        Image::BitmapData bd (background, Image::BitmapData::readWrite);
        Random rng (0x48a2);
        for (int y = 0; y < bd.height; ++y)
            for (int x = 0; x < bd.width; ++x)
            {
                const float n = rng.nextFloat();
                if (n < 0.08f || n > 0.92f)
                {
                    auto col = bd.getPixelColour (x, y);
                    col = n < 0.5f ? col.darker (0.25f) : col.brighter (0.12f);
                    bd.setPixelColour (x, y, col);
                }
            }
    }

    // hazard stripes along the bottom
    {
        auto strip = area.removeFromBottom (10.0f);
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (strip.toNearestInt());
        g.setColour (Colour (0xff0d0c0f));
        g.fillRect (strip);
        g.setColour (Palette::hazardYel.withAlpha (0.85f));
        for (float x0 = -20.0f; x0 < (float) W + 20.0f; x0 += 22.0f)
        {
            Path p;
            p.startNewSubPath (x0, strip.getBottom());
            p.lineTo (x0 + 10.0f, strip.getBottom());
            p.lineTo (x0 + 20.0f, strip.getY());
            p.lineTo (x0 + 10.0f, strip.getY());
            p.closeSubPath();
            g.fillPath (p);
        }
    }

    // ---- header -----------------------------------------------------------
    g.setFont (makeFont (44.0f));
    const String logo = "HAZZARD";
    const float logoW = GlyphArrangement::getStringWidth (g.getCurrentFont(), logo);
    g.setGradientFill (ColourGradient (Palette::hotLight, 28.0f, 18.0f, Palette::hot, 28.0f, 62.0f, false));
    g.drawText (logo, Rectangle<float> (28.0f, 14.0f, logoW + 4.0f, 52.0f), Justification::centredLeft);

    g.setColour (Palette::text);
    g.setFont (makeFont (44.0f, Font::plain));
    g.drawText ("BASS", Rectangle<float> (36.0f + logoW, 14.0f, 200.0f, 52.0f), Justification::centredLeft);

    g.setColour (Palette::textDim);
    g.setFont (makeFont (12.0f));
    g.drawText ("BASS ENHANCER  /  SATURATOR", Rectangle<float> ((float) W - 260.0f, 22.0f, 232.0f, 16.0f),
                Justification::centredRight);
    g.setColour (Palette::hot);
    g.drawText ("v" JucePlugin_VersionString, Rectangle<float> ((float) W - 260.0f, 40.0f, 232.0f, 16.0f),
                Justification::centredRight);

    g.setColour (Palette::panelEdge);
    g.drawLine (28.0f, 76.0f, (float) W - 28.0f, 76.0f, 1.0f);

    // ---- panels -----------------------------------------------------------
    drawKnobPanel (g, bassPanel, "GRAVE", "agressivo & controlado");
    drawKnobPanel (g, boostPanel, "GANHO DO GRAVE", "liga / desliga");
    drawKnobPanel (g, satPanel, tSaturacao, "calor & sujeira");

    // ---- footer signature -------------------------------------------------
    const float fy = (float) H - 44.0f;
    g.setFont (makeFont (18.0f, Font::italic));
    const String madeBy = "made by ";
    const float mw = GlyphArrangement::getStringWidth (g.getCurrentFont(), madeBy);
    g.setFont (makeFont (20.0f, Font::bold | Font::italic));
    const float hw = GlyphArrangement::getStringWidth (g.getCurrentFont(), "Hazzard");
    const float sx = (float) W - 28.0f - mw - hw;

    g.setColour (Palette::textDim);
    g.setFont (makeFont (18.0f, Font::italic));
    g.drawText (madeBy, Rectangle<float> (sx, fy, mw + 2.0f, 26.0f), Justification::centredLeft);
    g.setGradientFill (ColourGradient (Palette::hotLight, sx + mw, fy, Palette::hot, sx + mw + hw, fy + 26.0f, false));
    g.setFont (makeFont (20.0f, Font::bold | Font::italic));
    g.drawText ("Hazzard", Rectangle<float> (sx + mw, fy, hw + 6.0f, 26.0f), Justification::centredLeft);

    g.setColour (Palette::textDim.withAlpha (0.7f));
    g.setFont (makeFont (11.0f, Font::plain));
    g.drawText ("4x oversampling  -  auto level", Rectangle<float> (28.0f, fy, 260.0f, 26.0f),
                Justification::centredLeft);

    // outer frame
    g.setColour (Colour (0xff302d36));
    g.drawRect (getLocalBounds().toFloat(), 1.0f);
}

void HazzardBassEditor::drawKnobPanel (juce::Graphics& g, juce::Rectangle<float> r,
                                       const juce::String& title, const juce::String& subtitle) const
{
    using namespace juce;

    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r.translated (0.0f, 4.0f), 14.0f);

    g.setGradientFill (ColourGradient (Colour (0xf01b1a21), r.getX(), r.getY(),
                                       Colour (0xf00e0d11), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 14.0f);
    g.setColour (Palette::panelEdge);
    g.drawRoundedRectangle (r, 14.0f, 1.2f);

    // accent bar
    g.setColour (Palette::hot);
    g.fillRoundedRectangle (Rectangle<float> (r.getCentreX() - 18.0f, r.getY() + 10.0f, 36.0f, 3.0f), 1.5f);

    g.setColour (Palette::text);
    g.setFont (makeFont (17.0f));
    g.drawText (title, Rectangle<float> (r.getX(), r.getY() + 18.0f, r.getWidth(), 22.0f), Justification::centred);

    g.setColour (Palette::textDim);
    g.setFont (makeFont (11.5f, Font::plain));
    g.drawText (subtitle, Rectangle<float> (r.getX(), r.getY() + 39.0f, r.getWidth(), 16.0f), Justification::centred);
}

void HazzardBassEditor::paint (juce::Graphics& g)
{
    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat());
    else
        g.fillAll (Palette::bgBottom);
}

void HazzardBassEditor::resized()
{
    const float top = 94.0f, h = 248.0f;
    bassPanel  = { 24.0f,  top, 204.0f, h };
    boostPanel = { 244.0f, top, 152.0f, h };
    satPanel   = { 412.0f, top, 204.0f, h };

    auto knobArea = [] (juce::Rectangle<float> p)
    {
        return p.withTrimmedTop (58.0f).reduced (14.0f, 6.0f).toNearestInt();
    };
    bassKnob.setBounds (knobArea (bassPanel));
    satKnob.setBounds (knobArea (satPanel));

    auto b = boostPanel.withTrimmedTop (70.0f).reduced (16.0f, 0.0f);
    onButton.setBounds (b.removeFromTop (70.0f).toNearestInt());
    b.removeFromTop (16.0f);
    offButton.setBounds (b.removeFromTop (70.0f).toNearestInt());

    buildBackground();
}
