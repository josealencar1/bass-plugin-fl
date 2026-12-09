#include "PluginEditor.h"

namespace Palette
{
    const juce::Colour bgTop      { 0xff17131a };
    const juce::Colour bgBottom   { 0xff09080b };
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

static juce::String utf8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

//==============================================================================
SubforgeLookAndFeel::SubforgeLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId,       Palette::text);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId,  Palette::hot.withAlpha (0.4f));
    setColour (juce::TextEditor::focusedOutlineColourId, Palette::hot);
    setColour (juce::Label::textWhenEditingColourId,     Palette::text);

    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1a1920));
    setColour (juce::ComboBox::outlineColourId,    Palette::panelEdge);
    setColour (juce::ComboBox::textColourId,       Palette::text);
    setColour (juce::ComboBox::arrowColourId,      Palette::hot);
    setColour (juce::PopupMenu::backgroundColourId,            juce::Colour (0xff17161c));
    setColour (juce::PopupMenu::textColourId,                  Palette::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette::hot.withAlpha (0.85f));
    setColour (juce::PopupMenu::highlightedTextColourId,       juce::Colours::white);

    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf01c1b22));
    setColour (juce::TooltipWindow::textColourId,       Palette::text);
    setColour (juce::TooltipWindow::outlineColourId,    Palette::hot.withAlpha (0.6f));
}

juce::Label* SubforgeLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    const bool small = s.getProperties().getWithDefault ("small", false);
    l->setFont (makeFont (small ? 14.0f : 17.0f));
    l->setJustificationType (juce::Justification::centred);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    return l;
}

void SubforgeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                            float pos, float startAngle, float endAngle, juce::Slider& s)
{
    using namespace juce;

    const auto bounds  = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto  c      = bounds.getCentre();
    const float angle  = startAngle + pos * (endAngle - startAngle);
    const float alpha  = s.isEnabled() ? 1.0f : 0.4f;
    const bool  bipolar = s.getProperties().getWithDefault ("bipolar", false);

    // tick marks
    const int numTicks = radius > 50.0f ? 21 : 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t  = (float) i / (float) (numTicks - 1);
        const float a  = startAngle + t * (endAngle - startAngle);
        const bool big = (i % 5) == 0;
        const float r1 = radius * (big ? 0.88f : 0.92f);
        const float r2 = radius - 1.0f;
        const bool lit = bipolar ? ((t >= 0.5f && t <= pos + 0.001f) || (t <= 0.5f && t >= pos - 0.001f))
                                 : (t <= pos + 0.001f);
        const auto col = lit ? Palette::hotLight.interpolatedWith (Palette::hot, t) : Colour (0xff3a3742);
        g.setColour (col.withMultipliedAlpha (alpha));
        g.drawLine (Line<float> (c.getPointOnCircumference (r1, a), c.getPointOnCircumference (r2, a)),
                    big ? jmax (1.2f, radius * 0.025f) : jmax (1.0f, radius * 0.015f));
    }

    // track + value arc
    const float arcR  = radius * 0.80f;
    const float thick = jmax (3.0f, radius * 0.075f);
    Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (Colour (0xff24222a).withMultipliedAlpha (alpha));
    g.strokePath (track, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.01f)
    {
        Path value;
        value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, jmin (from, angle), jmax (from, angle), true);

        g.setColour (Palette::hot.withAlpha (0.18f * alpha)); // glow
        g.strokePath (value, PathStrokeType (thick * 2.3f, PathStrokeType::curved, PathStrokeType::rounded));

        g.setGradientFill (ColourGradient (Palette::hotLight, c.x - arcR, c.y + arcR,
                                           Palette::hot,      c.x + arcR, c.y - arcR, false));
        g.setOpacity (alpha);
        g.strokePath (value, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));
        g.setOpacity (1.0f);
    }

    // knob body
    const float bodyR = radius * 0.64f;
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - bodyR, c.y - bodyR + radius * 0.05f, bodyR * 2.0f, bodyR * 2.0f);

    g.setGradientFill (ColourGradient (Colour (0xff4a4752), c.x, c.y - bodyR,
                                       Colour (0xff141318), c.x, c.y + bodyR, false));
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (Colour (0xff5d5a66));
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

    // brushed cap
    const float capR = bodyR * 0.74f;
    g.setGradientFill (ColourGradient (Colour (0xff2e2c35), c.x - capR, c.y - capR,
                                       Colour (0xff1a191f), c.x + capR, c.y + capR, false));
    g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);
    g.setColour (Colours::white.withAlpha (0.035f));
    for (float r = capR * 0.25f; r < capR; r += 2.5f)
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 0.6f);

    // pointer
    const auto p1 = c.getPointOnCircumference (bodyR * 0.25f, angle);
    const auto p2 = c.getPointOnCircumference (bodyR * 0.88f, angle);
    const float pw = jmax (2.0f, radius * 0.04f);
    g.setColour (Palette::hot.withAlpha (0.35f * alpha));
    g.drawLine (Line<float> (p1, p2), pw * 2.4f);
    g.setColour (Colour (0xfffff1e6).withMultipliedAlpha (alpha));
    g.drawLine (Line<float> (p1, p2), pw);
}

void SubforgeLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    using namespace juce;
    auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setGradientFill (ColourGradient (Colour (0xff24222a), 0.0f, 0.0f, Colour (0xff141318), 0.0f, (float) h, false));
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (box.hasKeyboardFocus (true) || box.isMouseOver (true) ? Palette::hot.withAlpha (0.7f) : Palette::panelEdge);
    g.drawRoundedRectangle (r, 7.0f, 1.2f);

    Path arrow;
    const float ax = (float) w - 20.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 5.0f, ay - 3.0f, ax + 5.0f, ay - 3.0f, ax, ay + 4.0f);
    g.setColour (Palette::hot);
    g.fillPath (arrow);
}

juce::Font SubforgeLookAndFeel::getComboBoxFont (juce::ComboBox&) { return makeFont (15.0f); }
juce::Font SubforgeLookAndFeel::getPopupMenuFont()                { return makeFont (15.0f, juce::Font::plain); }

void SubforgeLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (12, 1, box.getWidth() - 36, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

//==============================================================================
PadButton::PadButton (const juce::String& label, juce::Colour ledColour, float size)
    : juce::Button (label), led (ledColour), fontSize (size)
{
    setClickingTogglesState (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void PadButton::paintButton (juce::Graphics& g, bool isOver, bool isDown)
{
    using namespace juce;

    const bool active = getToggleState();
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    const float corner = jmin (10.0f, r.getHeight() * 0.25f);

    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), corner);

    Colour top    = active ? led.withMultipliedBrightness (0.55f) : Colour (0xff2a2830);
    Colour bottom = active ? led.withMultipliedBrightness (0.25f) : Colour (0xff141318);
    if (isOver) { top = top.brighter (0.15f); bottom = bottom.brighter (0.1f); }
    if (isDown) std::swap (top, bottom);

    g.setGradientFill (ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);

    if (active)
    {
        g.setColour (led.withAlpha (0.25f));
        g.drawRoundedRectangle (r.expanded (1.5f), corner + 1.5f, 4.0f);
    }
    g.setColour (active ? led : Colour (0xff3d3a45));
    g.drawRoundedRectangle (r, corner, 1.6f);

    const float ledD = jmin (12.0f, r.getHeight() * 0.3f);
    auto ledArea = Rectangle<float> (ledD, ledD).withCentre ({ r.getX() + ledD + 10.0f, r.getCentreY() });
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
    g.setFont (makeFont (fontSize));
    g.drawText (getButtonText(), r.withTrimmedLeft (ledD + 16.0f), Justification::centred);
}

//==============================================================================
SegmentButton::SegmentButton (const juce::String& label, Edge e)
    : juce::Button (label), edge (e)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void SegmentButton::paintButton (juce::Graphics& g, bool isOver, bool)
{
    using namespace juce;
    const bool active = getToggleState();
    auto r = getLocalBounds().toFloat().reduced (0.5f, 1.0f);
    constexpr float cr = 7.0f;

    Path p;
    p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), cr, cr,
                           edge == Edge::left, edge == Edge::right, edge == Edge::left, edge == Edge::right);

    if (active)
        g.setGradientFill (ColourGradient (Palette::hotLight, r.getX(), r.getY(), Palette::hot, r.getX(), r.getBottom(), false));
    else
        g.setColour (isOver ? Colour (0xff2a2830) : Colour (0xff1a1920));
    g.fillPath (p);
    g.setColour (active ? Palette::hot : Palette::panelEdge);
    g.strokePath (p, PathStrokeType (1.0f));

    g.setColour (active ? Colours::white : Palette::textDim);
    g.setFont (makeFont (12.5f));
    g.drawText (getButtonText(), r, Justification::centred);
}

//==============================================================================
LevelMeter::LevelMeter (const juce::String& l, bool gr) : label (l), grMode (gr) {}

void LevelMeter::setLevel (float valueDb)
{
    // fast attack, smooth release
    displayDb = valueDb > displayDb ? valueDb : juce::jmax (valueDb, displayDb - 1.2f);
    if (displayDb >= holdDb || --holdFrames <= 0)
    {
        holdDb = displayDb;
        holdFrames = 45;
    }
    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    using namespace juce;
    auto area = getLocalBounds().toFloat();
    auto labelArea = area.removeFromBottom (16.0f);
    auto bar = area.reduced (area.getWidth() * 0.22f, 2.0f);

    g.setColour (Colour (0xff0b0a0d));
    g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (Palette::panelEdge);
    g.drawRoundedRectangle (bar, 3.0f, 1.0f);

    auto inner = bar.reduced (2.0f);
    if (grMode)
    {
        const float frac = jlimit (0.0f, 1.0f, displayDb / 12.0f);
        auto fill = inner.withHeight (inner.getHeight() * frac);
        g.setGradientFill (ColourGradient (Palette::hazardYel, 0.0f, inner.getY(), Palette::hot, 0.0f, inner.getBottom(), false));
        g.fillRect (fill);
    }
    else
    {
        auto toFrac = [] (float db) { return jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f); };
        const float frac = toFrac (displayDb);
        auto fill = inner.withTrimmedTop (inner.getHeight() * (1.0f - frac));
        g.setGradientFill (ColourGradient (Palette::hot, 0.0f, inner.getY(), Colour (0xff2fd26b), 0.0f, inner.getBottom(), false));
        g.fillRect (fill);

        const float hy = inner.getBottom() - inner.getHeight() * toFrac (holdDb);
        if (holdDb > -47.0f)
        {
            g.setColour (holdDb > -0.5f ? Palette::hot : Palette::text.withAlpha (0.8f));
            g.fillRect (inner.getX(), hy - 1.0f, inner.getWidth(), 2.0f);
        }

        // 0 dB / -12 / -24 marks
        g.setColour (Colours::white.withAlpha (0.15f));
        for (float db : { -12.0f, -24.0f, -36.0f })
            g.fillRect (inner.getX(), inner.getBottom() - inner.getHeight() * toFrac (db), inner.getWidth(), 1.0f);
    }

    g.setColour (Palette::textDim);
    g.setFont (makeFont (11.0f));
    g.drawText (label, labelArea, Justification::centred);
}

//==============================================================================
SubforgeEditor::SubforgeEditor (SubforgeProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);

    setupKnob (bassKnob, ParamIDs::bass, bassAtt,
               utf8 ("Aumenta o grave e deixa ele agressivo. Um compressor interno segura o volume. Duplo clique: 50%"), false);
    setupKnob (satKnob, ParamIDs::saturation, satAtt,
               utf8 ("Esquenta e suja o grave. O volume \xc3\xa9 compensado sozinho. Duplo clique: 25%"), false);
    setupKnob (subKnob, ParamIDs::sub, subAtt,
               utf8 ("Gera um sub-grave uma oitava abaixo da nota (peso extra). Funciona melhor em baixo de uma nota por vez."), true);
    setupKnob (freqKnob, ParamIDs::freq, freqAtt,
               utf8 ("At\xc3\xa9 onde vai o grave: o que fica abaixo dessa frequ\xc3\xaancia recebe o GRAVE, SUB, SATURA\xc3\x87\xc3\x83O e MONO."), true);
    setupKnob (mixKnob, ParamIDs::mix, mixAtt,
               utf8 ("Mistura o efeito com o som original. 100% = s\xc3\xb3 efeito."), true);
    setupKnob (outKnob, ParamIDs::output, outAtt,
               utf8 ("Volume final do plugin."), true);
    outKnob.getProperties().set ("bipolar", true);

    bassKnob.setDoubleClickReturnValue (true, 50.0);
    satKnob.setDoubleClickReturnValue (true, 25.0);
    subKnob.setDoubleClickReturnValue (true, 0.0);
    freqKnob.setDoubleClickReturnValue (true, 110.0);
    mixKnob.setDoubleClickReturnValue (true, 100.0);
    outKnob.setDoubleClickReturnValue (true, 0.0);

    // ON / OFF
    boostAtt = std::make_unique<juce::ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::boostOn),
        [this] (float v)
        {
            const bool on = v > 0.5f;
            onButton.setToggleState (on, juce::dontSendNotification);
            offButton.setToggleState (! on, juce::dontSendNotification);
            bassKnob.setAlpha (on ? 1.0f : 0.45f);
            subKnob.setAlpha (on ? 1.0f : 0.45f);
        });
    onButton.onClick  = [this] { boostAtt->setValueAsCompleteGesture (1.0f); };
    offButton.onClick = [this] { boostAtt->setValueAsCompleteGesture (0.0f); };
    onButton.setTooltip ("Liga o ganho do grave (GRAVE + SUB).");
    offButton.setTooltip ("Desliga o ganho do grave. O resto continua funcionando.");
    addAndMakeVisible (onButton);
    addAndMakeVisible (offButton);

    // saturation type
    typeAtt = std::make_unique<juce::ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::satType),
        [this] (float v)
        {
            const int t = juce::roundToInt (v);
            for (int i = 0; i < 3; ++i)
                typeButtons[i].setToggleState (i == t, juce::dontSendNotification);
        });
    const juce::String typeTips[] = {
        utf8 ("V\xc3\xa1lvula: quente e encorpado."),
        utf8 ("Fita: suave e arredondado."),
        utf8 ("Fuzz: agressivo e rasgado.")
    };
    for (int i = 0; i < 3; ++i)
    {
        typeButtons[i].setButtonText (SubforgeProcessor::satTypeNames()[i].toUpperCase());
        typeButtons[i].setTooltip (typeTips[i]);
        typeButtons[i].onClick = [this, i] { typeAtt->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (typeButtons[i]);
    }

    // mono
    monoAtt = std::make_unique<juce::ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::mono),
        [this] (float v) { monoButton.setToggleState (v > 0.5f, juce::dontSendNotification); });
    monoButton.onClick = [this] { monoAtt->setValueAsCompleteGesture (monoButton.getToggleState() ? 0.0f : 1.0f); };
    monoButton.setTooltip (utf8 ("Deixa o grave em mono (abaixo da FREQU\xc3\x8aNCIA). Grave mais firme e centralizado, padr\xc3\xa3o em som de pared\xc3\xa3o e club."));
    addAndMakeVisible (monoButton);

    // presets
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.setTooltip ("Presets prontos. Escolha um e ajuste a gosto.");
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != processor.getCurrentProgram())
            processor.setCurrentProgram (idx);
        shownPreset = idx;
    };
    addAndMakeVisible (presetBox);

    inMeter.setTooltip ("Volume de entrada");
    outMeter.setTooltip (utf8 ("Volume de sa\xc3\xad" "da"));
    grMeter.setTooltip (utf8 ("Quanto o compressor do grave est\xc3\xa1 segurando (dB)"));
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (grMeter);

    boostAtt->sendInitialUpdate();
    typeAtt->sendInitialUpdate();
    monoAtt->sendInitialUpdate();

    setSize (baseWidth, baseHeight);
    timerCallback();
    startTimerHz (30);
}

SubforgeEditor::~SubforgeEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SubforgeEditor::setupKnob (juce::Slider& k, const char* paramId,
                                std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att,
                                const juce::String& tooltip, bool small)
{
    k.getProperties().set ("small", small);
    k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, small ? 80 : 90, small ? 20 : 26);
    k.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k.setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    k.setTooltip (tooltip);
    addAndMakeVisible (k);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramId, k);
}

void SubforgeEditor::timerCallback()
{
    auto& e = processor.getEngine();
    inMeter.setLevel (juce::Decibels::gainToDecibels (e.readInputPeak(), -100.0f));
    outMeter.setLevel (juce::Decibels::gainToDecibels (e.readOutputPeak(), -100.0f));
    grMeter.setLevel (e.readGainReductionDb());

    const int prog = processor.getCurrentProgram();
    if (prog != shownPreset)
    {
        shownPreset = prog;
        presetBox.setSelectedId (prog + 1, juce::dontSendNotification);
    }
}

//==============================================================================
void SubforgeEditor::buildBackground()
{
    using namespace juce;

    const float scale = 2.0f; // crisp on HiDPI
    const int W = getWidth(), H = getHeight();
    background = Image (Image::ARGB, roundToInt (W * scale), roundToInt (H * scale), true);

    Graphics g (background);
    g.addTransform (AffineTransform::scale (scale));
    auto area = getLocalBounds().toFloat();

    g.setGradientFill (ColourGradient (Palette::bgTop, 0.0f, 0.0f, Palette::bgBottom, 0.0f, (float) H, false));
    g.fillAll();

    g.setGradientFill (ColourGradient (Palette::hot.withAlpha (0.18f), 100.0f, 20.0f,
                                       Colours::transparentBlack, 460.0f, 240.0f, true));
    g.fillRect (area);

    // brushed-metal lines
    g.setColour (Colours::white.withAlpha (0.018f));
    for (int i = -H; i < W; i += 4)
        g.drawLine ((float) i, (float) H, (float) (i + H), 0.0f, 0.7f);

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
                    bd.setPixelColour (x, y, n < 0.5f ? col.darker (0.25f) : col.brighter (0.12f));
                }
            }
    }

    // thin hazard stripes along the bottom (a nod to Hazzard)
    {
        auto strip = area.removeFromBottom (6.0f);
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (strip.toNearestInt());
        g.setColour (Colour (0xff0d0c0f));
        g.fillRect (strip);
        g.setColour (Palette::hazardYel.withAlpha (0.55f));
        for (float x0 = -20.0f; x0 < (float) W + 20.0f; x0 += 16.0f)
        {
            Path p;
            p.startNewSubPath (x0, strip.getBottom());
            p.lineTo (x0 + 7.0f, strip.getBottom());
            p.lineTo (x0 + 14.0f, strip.getY());
            p.lineTo (x0 + 7.0f, strip.getY());
            p.closeSubPath();
            g.fillPath (p);
        }
    }

    // ---- header -----------------------------------------------------------
    g.setFont (makeFont (46.0f));
    const String logo = "SUB";
    const float subW = GlyphArrangement::getStringWidth (g.getCurrentFont(), logo);
    g.setGradientFill (ColourGradient (Palette::hotLight, 26.0f, 14.0f, Palette::hot, 26.0f, 62.0f, false));
    g.drawText (logo, Rectangle<float> (26.0f, 12.0f, subW + 4.0f, 52.0f), Justification::centredLeft);
    g.setColour (Palette::text);
    g.drawText ("FORGE", Rectangle<float> (26.0f + subW, 12.0f, 220.0f, 52.0f), Justification::centredLeft);

    g.setColour (Palette::textDim);
    g.setFont (makeFont (11.0f));
    g.drawText ("BASS ENHANCER  /  SATURATOR  /  SUB", Rectangle<float> (28.0f, 58.0f, 300.0f, 14.0f),
                Justification::centredLeft);

    g.setFont (makeFont (11.0f));
    g.drawText ("PRESET", Rectangle<float> ((float) W - 344.0f, 30.0f, 60.0f, 16.0f), Justification::centredRight);

    g.setColour (Palette::panelEdge);
    g.drawLine (24.0f, 80.0f, (float) W - 24.0f, 80.0f, 1.0f);

    // ---- panels -----------------------------------------------------------
    drawPanel (g, bassPanel,  "GRAVE", "agressivo & controlado");
    drawPanel (g, boostPanel, "GANHO DO GRAVE", "liga / desliga");
    drawPanel (g, satPanel,   utf8 ("SATURA\xc3\x87\xc3\x83O"), "calor & sujeira");
    drawPanel (g, meterPanel, utf8 ("N\xc3\x8dVEL"), {});
    drawPanel (g, extraPanel, {}, {});

    const String extraTitles[] = { "SUB", utf8 ("FREQU\xc3\x8aNCIA"), "MIX", utf8 ("SA\xc3\x8d" "DA"), "GRAVE MONO" };
    for (int i = 0; i < 5; ++i)
    {
        g.setColour (Palette::text);
        g.setFont (makeFont (13.0f));
        g.drawText (extraTitles[i], extraSlots[i].withHeight (18.0f).translated (0.0f, 10.0f), Justification::centred);
        if (i > 0)
        {
            g.setColour (Palette::panelEdge);
            g.drawLine (extraSlots[i].getX(), extraSlots[i].getY() + 14.0f, extraSlots[i].getX(), extraSlots[i].getBottom() - 14.0f, 1.0f);
        }
    }

    // ---- footer: small signature detail ------------------------------------
    const float fy = (float) H - 30.0f;
    g.setColour (Palette::textDim.withAlpha (0.6f));
    g.setFont (makeFont (10.5f, Font::plain));
    g.drawText ("v" JucePlugin_VersionString "   -   4x oversampling   -   auto level",
                Rectangle<float> (26.0f, fy, 360.0f, 18.0f), Justification::centredLeft);

    g.setFont (makeFont (11.0f, Font::italic));
    const String madeBy = "made by ";
    const float mw = GlyphArrangement::getStringWidth (g.getCurrentFont(), madeBy);
    g.setFont (makeFont (11.0f, Font::bold | Font::italic));
    const float hw = GlyphArrangement::getStringWidth (g.getCurrentFont(), "Hazzard");
    const float sx = (float) W - 26.0f - mw - hw;
    g.setColour (Palette::textDim.withAlpha (0.7f));
    g.setFont (makeFont (11.0f, Font::italic));
    g.drawText (madeBy, Rectangle<float> (sx, fy, mw + 2.0f, 18.0f), Justification::centredLeft);
    g.setColour (Palette::hot.withAlpha (0.8f));
    g.setFont (makeFont (11.0f, Font::bold | Font::italic));
    g.drawText ("Hazzard", Rectangle<float> (sx + mw, fy, hw + 4.0f, 18.0f), Justification::centredLeft);

    g.setColour (Colour (0xff302d36));
    g.drawRect (getLocalBounds().toFloat(), 1.0f);
}

void SubforgeEditor::drawPanel (juce::Graphics& g, juce::Rectangle<float> r,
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

    if (title.isEmpty())
        return;

    g.setColour (Palette::hot);
    g.fillRoundedRectangle (Rectangle<float> (r.getCentreX() - 16.0f, r.getY() + 10.0f, 32.0f, 3.0f), 1.5f);

    g.setColour (Palette::text);
    g.setFont (makeFont (r.getWidth() < 120.0f ? 12.0f : 17.0f));
    g.drawText (title, Rectangle<float> (r.getX(), r.getY() + 18.0f, r.getWidth(), 22.0f), Justification::centred);

    if (subtitle.isNotEmpty())
    {
        g.setColour (Palette::textDim);
        g.setFont (makeFont (11.5f, Font::plain));
        g.drawText (subtitle, Rectangle<float> (r.getX(), r.getY() + 39.0f, r.getWidth(), 16.0f), Justification::centred);
    }
}

void SubforgeEditor::paint (juce::Graphics& g)
{
    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat());
    else
        g.fillAll (Palette::bgBottom);
}

void SubforgeEditor::resized()
{
    using R = juce::Rectangle<float>;
    const float top = 94.0f, h = 262.0f;
    bassPanel  = R (24.0f,  top, 232.0f, h);
    boostPanel = R (268.0f, top, 156.0f, h);
    satPanel   = R (436.0f, top, 232.0f, h);
    meterPanel = R (680.0f, top, 116.0f, h);
    extraPanel = R (24.0f, 368.0f, 772.0f, 132.0f);

    presetBox.setBounds (getWidth() - 278, 24, 254, 30);

    bassKnob.setBounds (bassPanel.withTrimmedTop (58.0f).reduced (18.0f, 6.0f).toNearestInt());
    satKnob.setBounds (satPanel.withTrimmedTop (58.0f).withTrimmedBottom (40.0f).reduced (26.0f, 2.0f).toNearestInt());

    auto typeRow = satPanel.withTrimmedTop (h - 44.0f).withHeight (30.0f).reduced (16.0f, 0.0f);
    const float tw = typeRow.getWidth() / 3.0f;
    for (int i = 0; i < 3; ++i)
        typeButtons[i].setBounds (typeRow.withX (typeRow.getX() + tw * (float) i).withWidth (tw).toNearestInt());

    auto b = boostPanel.withTrimmedTop (72.0f).reduced (14.0f, 0.0f);
    onButton.setBounds (b.removeFromTop (70.0f).toNearestInt());
    b.removeFromTop (16.0f);
    offButton.setBounds (b.removeFromTop (70.0f).toNearestInt());

    auto m = meterPanel.withTrimmedTop (46.0f).reduced (8.0f, 10.0f);
    const float mw = m.getWidth() / 3.0f;
    inMeter.setBounds (m.withWidth (mw).toNearestInt());
    outMeter.setBounds (m.withX (m.getX() + mw).withWidth (mw).toNearestInt());
    grMeter.setBounds (m.withX (m.getX() + 2.0f * mw).withWidth (mw).toNearestInt());

    const float sw = extraPanel.getWidth() / 5.0f;
    for (int i = 0; i < 5; ++i)
        extraSlots[i] = extraPanel.withX (extraPanel.getX() + sw * (float) i).withWidth (sw);

    juce::Slider* smalls[] = { &subKnob, &freqKnob, &mixKnob, &outKnob };
    for (int i = 0; i < 4; ++i)
        smalls[i]->setBounds (extraSlots[i].withTrimmedTop (30.0f).reduced (24.0f, 6.0f).toNearestInt());

    monoButton.setBounds (extraSlots[4].withTrimmedTop (48.0f).withHeight (48.0f).reduced (22.0f, 0.0f).toNearestInt());

    buildBackground();
}
