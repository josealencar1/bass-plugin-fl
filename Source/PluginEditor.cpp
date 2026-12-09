#include "PluginEditor.h"
#include "BinaryData.h"

//==============================================================================
namespace Palette
{
    const juce::Colour bgTop     { 0xff131116 };
    const juce::Colour bgBottom  { 0xff08070a };
    const juce::Colour hairline  { 0x14ffffff };
    const juce::Colour edge      { 0xff2a2830 };
    const juce::Colour molten1   { 0xffffb347 };   // light
    const juce::Colour molten2   { 0xffff6a1f };   // core
    const juce::Colour molten3   { 0xffd92a1c };   // deep
    const juce::Colour text      { 0xfff1edf4 };
    const juce::Colour textDim   { 0xff8c8794 };
    const juce::Colour textFaint { 0xff57535e };
    const juce::Colour ice       { 0xff3fc7ff };
}

static juce::String utf8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

static juce::ColourGradient moltenGradient (juce::Point<float> a, juce::Point<float> b)
{
    juce::ColourGradient g (Palette::molten1, a, Palette::molten3, b, false);
    g.addColour (0.5, Palette::molten2);
    return g;
}

//==============================================================================
namespace Fonts
{
    static juce::Typeface::Ptr load (const void* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }

    static juce::Typeface::Ptr typeface (Weight w)
    {
        static juce::Typeface::Ptr regular   = load (BinaryData::MontserratRegular_ttf,   BinaryData::MontserratRegular_ttfSize);
        static juce::Typeface::Ptr semibold  = load (BinaryData::MontserratSemiBold_ttf,  BinaryData::MontserratSemiBold_ttfSize);
        static juce::Typeface::Ptr extrabold = load (BinaryData::MontserratExtraBold_ttf, BinaryData::MontserratExtraBold_ttfSize);
        switch (w)
        {
            case Weight::regular:   return regular;
            case Weight::extrabold: return extrabold;
            case Weight::semibold:  break;
        }
        return semibold;
    }

    juce::Font get (float height, Weight w, float kerning)
    {
        return juce::Font (juce::FontOptions (typeface (w)).withHeight (height).withKerningFactor (kerning));
    }
}

//==============================================================================
SubforgeLookAndFeel::SubforgeLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId,       Palette::text);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId,  Palette::molten2.withAlpha (0.4f));
    setColour (juce::TextEditor::focusedOutlineColourId, Palette::molten2);
    setColour (juce::TextEditor::backgroundColourId,     juce::Colour (0xff15141a));
    setColour (juce::Label::textWhenEditingColourId,     Palette::text);
    setColour (juce::CaretComponent::caretColourId,      Palette::molten2);

    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff17161c));
    setColour (juce::ComboBox::outlineColourId,    Palette::edge);
    setColour (juce::ComboBox::textColourId,       Palette::text);
    setColour (juce::ComboBox::arrowColourId,      Palette::molten2);
    setColour (juce::PopupMenu::backgroundColourId,            juce::Colour (0xfa141318));
    setColour (juce::PopupMenu::textColourId,                  Palette::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette::molten2.withAlpha (0.9f));
    setColour (juce::PopupMenu::highlightedTextColourId,       juce::Colours::white);

    setColour (juce::TooltipWindow::textColourId, Palette::text);
}

juce::Typeface::Ptr SubforgeLookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    // default (unnamed) fonts used by JUCE widgets -> Montserrat
    return Fonts::get (f.getHeight(), f.isBold() ? Fonts::Weight::semibold : Fonts::Weight::regular).getTypefacePtr();
}

juce::Label* SubforgeLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    const bool small = s.getProperties().getWithDefault ("small", false);
    l->setFont (Fonts::get (small ? 12.5f : 16.0f, Fonts::Weight::semibold, 0.02f));
    l->setJustificationType (juce::Justification::centred);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::textColourId, Palette::text.withAlpha (0.92f));
    return l;
}

void SubforgeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                            float pos, float startAngle, float endAngle, juce::Slider& s)
{
    using namespace juce;

    const auto bounds   = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float radius  = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto  c       = bounds.getCentre();
    const float angle   = startAngle + pos * (endAngle - startAngle);
    const float alpha   = s.isEnabled() ? 1.0f : 0.4f;
    const bool  bipolar = s.getProperties().getWithDefault ("bipolar", false);
    const bool  hot     = s.isMouseOverOrDragging();
    const bool  big     = radius > 48.0f;

    // ---- value ring --------------------------------------------------------
    const float ringR = radius * 0.86f;
    const float thick = jmax (2.5f, radius * (big ? 0.05f : 0.07f));

    Path track;
    track.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, startAngle, endAngle, true);
    g.setColour (Colour (0xff1d1c22));
    g.strokePath (track, PathStrokeType (thick + 2.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (Colour (0xff2b2931));
    g.strokePath (track, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.005f)
    {
        Path value;
        value.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, jmin (from, angle), jmax (from, angle), true);

        for (int i = 3; i >= 1; --i) // soft glow
        {
            g.setColour (Palette::molten2.withAlpha ((hot ? 0.07f : 0.045f) * alpha));
            g.strokePath (value, PathStrokeType (thick + (float) i * thick * 1.4f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        g.setGradientFill (moltenGradient ({ c.x - ringR, c.y + ringR }, { c.x + ringR, c.y - ringR }));
        g.setOpacity (alpha);
        g.strokePath (value, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));
        g.setOpacity (1.0f);
    }

    // end-point dot on the ring
    {
        const auto p = c.getPointOnCircumference (ringR, angle);
        g.setColour (Colours::white.withAlpha (0.9f * alpha));
        g.fillEllipse (Rectangle<float> (thick * 0.9f, thick * 0.9f).withCentre (p));
    }

    // ---- machined knob -------------------------------------------------------
    const float bodyR = radius * 0.68f;

    // soft drop shadow
    for (int i = 0; i < 6; ++i)
    {
        const float grow = (float) i * radius * 0.025f;
        g.setColour (Colours::black.withAlpha (0.10f));
        g.fillEllipse (c.x - bodyR - grow, c.y - bodyR - grow + radius * 0.08f, (bodyR + grow) * 2.0f, (bodyR + grow) * 2.0f);
    }

    // outer skirt (knurled)
    g.setGradientFill (ColourGradient (Colour (0xff4b4952), c.x, c.y - bodyR, Colour (0xff121115), c.x, c.y + bodyR, false));
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    const int knurls = big ? 72 : 40;
    for (int i = 0; i < knurls; ++i)
    {
        const float a = angle + MathConstants<float>::twoPi * (float) i / (float) knurls;
        const float shade = 0.5f + 0.5f * std::cos (a - MathConstants<float>::pi * 1.75f);
        g.setColour (Colours::white.withAlpha (0.03f + 0.07f * shade));
        g.drawLine (Line<float> (c.getPointOnCircumference (bodyR * 0.90f, a), c.getPointOnCircumference (bodyR * 0.99f, a)), 1.0f);
    }

    // top cap: brushed, slightly concave
    const float capR = bodyR * 0.82f;
    g.setGradientFill (ColourGradient (Colour (0xff3a3840), c.x - capR * 0.6f, c.y - capR,
                                       Colour (0xff17161b), c.x + capR * 0.5f, c.y + capR, false));
    g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);

    g.setColour (Colours::white.withAlpha (0.025f));
    for (float r = capR * 0.15f; r < capR; r += big ? 1.8f : 2.2f)
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 0.5f);

    // specular highlight
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.14f), c.x - capR * 0.4f, c.y - capR * 0.9f,
                                       Colours::transparentWhite, c.x, c.y, true));
    g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);

    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);
    g.setColour (Colours::white.withAlpha (0.09f));
    g.drawEllipse (c.x - bodyR + 0.5f, c.y - bodyR + 0.5f, bodyR * 2.0f - 1.0f, bodyR * 2.0f - 1.0f, 1.0f);

    // indicator: glowing slot
    const auto p1 = c.getPointOnCircumference (capR * 0.48f, angle);
    const auto p2 = c.getPointOnCircumference (capR * 0.86f, angle);
    const float pw = jmax (2.0f, radius * 0.045f);
    g.setColour (Palette::molten2.withAlpha (0.35f * alpha));
    g.drawLine (Line<float> (p1, p2), pw * 2.6f);
    g.setColour (Colour (0xfffff3e8).withMultipliedAlpha (alpha));
    g.drawLine (Line<float> (p1, p2), pw);
}

void SubforgeLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    using namespace juce;
    auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setGradientFill (ColourGradient (Colour (0xff1e1d24), 0.0f, 0.0f, Colour (0xff121116), 0.0f, (float) h, false));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (box.isMouseOver (true) ? Palette::molten2.withAlpha (0.6f) : Palette::edge);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
    g.setColour (Colours::white.withAlpha (0.05f));
    g.drawHorizontalLine (1, r.getX() + 8.0f, r.getRight() - 8.0f);

    Path arrow;
    const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    arrow.startNewSubPath (ax - 4.5f, ay - 2.0f);
    arrow.lineTo (ax, ay + 2.5f);
    arrow.lineTo (ax + 4.5f, ay - 2.0f);
    g.setColour (Palette::molten2);
    g.strokePath (arrow, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
}

juce::Font SubforgeLookAndFeel::getComboBoxFont (juce::ComboBox&) { return Fonts::get (14.0f, Fonts::Weight::semibold, 0.02f); }
juce::Font SubforgeLookAndFeel::getPopupMenuFont()                { return Fonts::get (14.0f, Fonts::Weight::regular); }

void SubforgeLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 34, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centred);
}

void SubforgeLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
    g.setColour (Palette::edge);
    g.drawRect (0, 0, w, h, 1);
}

juce::Rectangle<int> SubforgeLookAndFeel::getTooltipBounds (const juce::String& text, juce::Point<int> pos, juce::Rectangle<int> parent)
{
    juce::AttributedString s;
    s.append (text, Fonts::get (13.0f, Fonts::Weight::regular), Palette::text);
    juce::TextLayout tl;
    tl.createLayoutWithBalancedLineLengths (s, 280.0f);
    const int w = (int) tl.getWidth() + 24, h = (int) tl.getHeight() + 16;
    return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 18,
                                 pos.y > parent.getCentreY() ? pos.y - (h + 8) : pos.y + 18, w, h)
               .constrainedWithin (parent);
}

void SubforgeLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    auto r = juce::Rectangle<float> ((float) w, (float) h);
    g.setColour (juce::Colour (0xf7151419));
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (Palette::molten2.withAlpha (0.55f));
    g.drawRoundedRectangle (r.reduced (0.5f), 7.0f, 1.0f);

    juce::AttributedString s;
    s.setJustification (juce::Justification::centredLeft);
    s.append (text, Fonts::get (13.0f, Fonts::Weight::regular), Palette::text);
    juce::TextLayout tl;
    tl.createLayoutWithBalancedLineLengths (s, 280.0f);
    tl.draw (g, r.reduced (12.0f, 8.0f));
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
    const float corner = jmin (10.0f, r.getHeight() * 0.28f);

    for (int i = 0; i < 4; ++i) // shadow
    {
        g.setColour (Colours::black.withAlpha (0.12f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f + (float) i).expanded ((float) i * 0.5f), corner);
    }

    Colour top    = active ? led.withMultipliedBrightness (0.50f).withMultipliedSaturation (0.95f) : Colour (0xff26252c);
    Colour bottom = active ? led.withMultipliedBrightness (0.22f) : Colour (0xff131217);
    if (isOver) { top = top.brighter (0.12f); bottom = bottom.brighter (0.08f); }
    if (isDown) std::swap (top, bottom);

    g.setGradientFill (ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);

    // top bevel
    g.setColour (Colours::white.withAlpha (active ? 0.18f : 0.07f));
    g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + corner, r.getRight() - corner);

    if (active)
    {
        for (int i = 1; i <= 3; ++i)
        {
            g.setColour (led.withAlpha (0.10f));
            g.drawRoundedRectangle (r.expanded ((float) i * 1.5f), corner + (float) i * 1.5f, 2.0f);
        }
    }
    g.setColour (active ? led.withAlpha (0.9f) : Colour (0xff35333c));
    g.drawRoundedRectangle (r, corner, 1.2f);

    const float ledD = jmin (9.0f, r.getHeight() * 0.26f);
    auto ledArea = Rectangle<float> (ledD, ledD).withCentre ({ r.getX() + ledD + 9.0f, r.getCentreY() });
    if (active)
    {
        g.setColour (led.withAlpha (0.30f));
        g.fillEllipse (ledArea.expanded (4.0f));
        g.setColour (led.brighter (0.7f));
    }
    else
    {
        g.setColour (Colour (0xff09080b));
    }
    g.fillEllipse (ledArea);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (ledArea, 0.8f);

    g.setColour (active ? Colours::white : Palette::textDim);
    g.setFont (Fonts::get (fontSize, Fonts::Weight::extrabold, 0.08f));
    g.drawText (getButtonText(), r.withTrimmedLeft (ledD + 12.0f), Justification::centred);
}

//==============================================================================
SegmentButton::SegmentButton (const juce::String& label, Edge e, bool isVertical)
    : juce::Button (label), edge (e), vertical (isVertical)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void SegmentButton::paintButton (juce::Graphics& g, bool isOver, bool isDown)
{
    using namespace juce;
    const bool active = getToggleState();
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    constexpr float cr = 7.0f;

    const bool first = edge == Edge::first || edge == Edge::single;
    const bool last  = edge == Edge::last  || edge == Edge::single;
    const bool tl = first, tr = vertical ? first : last, bl = vertical ? last : first, br = last;

    Path p;
    p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), cr, cr, tl, tr, bl, br);

    if (active)
        g.setGradientFill (moltenGradient (r.getTopLeft(), r.getBottomRight()));
    else
        g.setGradientFill (ColourGradient (isOver ? Colour (0xff2a2930) : Colour (0xff1c1b21), r.getX(), r.getY(),
                                           Colour (0xff121116), r.getX(), r.getBottom(), false));
    g.fillPath (p);
    if (isDown && ! active)
    {
        g.setColour (Colours::black.withAlpha (0.2f));
        g.fillPath (p);
    }
    g.setColour (active ? Palette::molten1.withAlpha (0.5f) : Palette::edge);
    g.strokePath (p, PathStrokeType (1.0f));

    g.setColour (active ? Colours::white : Palette::textDim);
    g.setFont (Fonts::get (11.5f, Fonts::Weight::extrabold, 0.1f));
    g.drawText (getButtonText(), r, Justification::centred);
}

//==============================================================================
ArrowButton::ArrowButton (bool pointsRight) : juce::Button (pointsRight ? "next" : "prev"), right (pointsRight)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void ArrowButton::paintButton (juce::Graphics& g, bool isOver, bool isDown)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setGradientFill (ColourGradient (isOver ? Colour (0xff26252c) : Colour (0xff1c1b21), 0.0f, r.getY(),
                                       Colour (0xff121116), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (isOver ? Palette::molten2.withAlpha (0.6f) : Palette::edge);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);

    const auto c = r.getCentre().translated (isDown ? 0.5f : 0.0f, isDown ? 0.5f : 0.0f);
    Path p;
    const float d = right ? 1.0f : -1.0f;
    p.startNewSubPath (c.x - 2.5f * d, c.y - 5.0f);
    p.lineTo (c.x + 2.5f * d, c.y);
    p.lineTo (c.x - 2.5f * d, c.y + 5.0f);
    g.setColour (isOver ? Palette::molten1 : Palette::text.withAlpha (0.8f));
    g.strokePath (p, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
}

//==============================================================================
LevelMeter::LevelMeter (const juce::String& l, bool gr) : label (l), grMode (gr) {}

void LevelMeter::setLevel (float valueDb)
{
    displayDb = valueDb > displayDb ? valueDb : juce::jmax (valueDb, displayDb - 1.0f);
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
    auto bar = area.withSizeKeepingCentre (jmin (12.0f, area.getWidth() * 0.5f), area.getHeight()).reduced (0.0f, 2.0f);

    g.setColour (Colour (0xff08070a));
    g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (Colours::white.withAlpha (0.06f));
    g.drawRoundedRectangle (bar, 3.0f, 1.0f);

    auto inner = bar.reduced (2.0f);
    if (grMode)
    {
        const float frac = jlimit (0.0f, 1.0f, displayDb / 18.0f);
        g.setGradientFill (ColourGradient (Palette::molten1, 0.0f, inner.getY(), Palette::molten3, 0.0f, inner.getBottom(), false));
        g.fillRoundedRectangle (inner.withHeight (inner.getHeight() * frac), 1.5f);
    }
    else
    {
        auto toFrac = [] (float db) { return jlimit (0.0f, 1.0f, (db + 54.0f) / 54.0f); };
        const float frac = toFrac (displayDb);
        ColourGradient grad (Palette::molten3, 0.0f, inner.getY(), Colour (0xff2ad4a0), 0.0f, inner.getBottom(), false);
        grad.addColour (0.25, Palette::molten1);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (inner.withTrimmedTop (inner.getHeight() * (1.0f - frac)), 1.5f);

        if (holdDb > -53.0f)
        {
            const float hy = inner.getBottom() - inner.getHeight() * toFrac (holdDb);
            g.setColour (holdDb > -0.5f ? Palette::molten3 : Palette::text.withAlpha (0.85f));
            g.fillRect (inner.getX(), hy - 1.0f, inner.getWidth(), 1.5f);
        }
    }

    g.setColour (Palette::textDim);
    g.setFont (Fonts::get (10.0f, Fonts::Weight::extrabold, 0.12f));
    g.drawText (label, labelArea, Justification::centred);
}

//==============================================================================
SpectrumView::SpectrumView (SubforgeProcessor& p)
    : processor (p), freqParam (*p.apvts.getParameter (ParamIDs::freq))
{
    setTooltip (utf8 ("Grave ao vivo: linha branca = som original, laranja = com o Subforge.\n"
                      "Arraste a linha vertical para mudar a FREQU\xc3\x8aNCIA do grave."));
}

void SpectrumView::update()
{
    auto& e = processor.getEngine();
    auto pull = [&] (Curve& c, bool isInput)
    {
        int got = isInput ? e.readAnalyzerInput (scratch.data(), fftSize)
                          : e.readAnalyzerOutput (scratch.data(), fftSize);
        for (int i = 0; i < got; ++i)
        {
            c.ring[(size_t) c.writePos] = scratch[(size_t) i];
            c.writePos = (c.writePos + 1) & (fftSize - 1);
        }
        analyse (c);
    };
    pull (input, true);
    pull (output, false);
    repaint();
}

void SpectrumView::analyse (Curve& c)
{
    for (int i = 0; i < fftSize; ++i)
        fftData[(size_t) i] = c.ring[(size_t) ((c.writePos + i) & (fftSize - 1))];
    std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);

    window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const float norm = 4.0f / (float) fftSize; // Hann coherent gain
    for (int b = 0; b < fftSize / 2; ++b)
    {
        const float db = juce::Decibels::gainToDecibels (fftData[(size_t) b] * norm, -120.0f);
        float& d = c.db[(size_t) b];
        d = db > d ? 0.5f * d + 0.5f * db : juce::jmax (db, d - 1.2f);
    }
}

juce::Rectangle<float> SpectrumView::plotArea() const
{
    return getLocalBounds().toFloat().reduced (14.0f, 12.0f).withTrimmedBottom (14.0f).withTrimmedRight (26.0f);
}

float SpectrumView::freqToX (float f, juce::Rectangle<float> r) const
{
    return r.getX() + r.getWidth() * std::log (f / minHz) / std::log (maxHz / minHz);
}

float SpectrumView::xToFreq (float x, juce::Rectangle<float> r) const
{
    return minHz * std::pow (maxHz / minHz, juce::jlimit (0.0f, 1.0f, (x - r.getX()) / r.getWidth()));
}

float SpectrumView::dbToY (float db, juce::Rectangle<float> r) const
{
    return juce::jmap (juce::jlimit (minDb, maxDb, db), minDb, maxDb, r.getBottom(), r.getY());
}

juce::Path SpectrumView::makePath (const Curve& c, juce::Rectangle<float> r, bool closed) const
{
    const double sr = juce::jmax (8000.0, processor.getEngine().getSampleRate());
    const float binHz = (float) (sr / fftSize);

    juce::Path p;
    juce::Point<float> prev;
    bool started = false;
    for (float x = r.getX(); x <= r.getRight() + 0.1f; x += 2.0f)
    {
        const float f   = xToFreq (x, r);
        // 1/6-octave power smoothing (calm, readable curve like pro analyzers)
        const int lo = juce::jlimit (1, fftSize / 2 - 1, (int) std::floor (f * 0.944f / binHz));
        const int hi = juce::jlimit (lo, fftSize / 2 - 1, (int) std::ceil (f * 1.059f / binHz));
        float sum = 0.0f;
        for (int b = lo; b <= hi; ++b)
            sum += std::pow (10.0f, c.db[(size_t) b] * 0.1f);
        // interpolate when fewer than 2 bins fall inside the band (very low frequencies)
        float level;
        if (hi - lo < 3)
        {
            const float bin = f / binHz;
            const int b0 = juce::jlimit (1, fftSize / 2 - 2, (int) bin);
            const float t = juce::jlimit (0.0f, 1.0f, bin - (float) b0);
            level = c.db[(size_t) b0] + t * (c.db[(size_t) b0 + 1] - c.db[(size_t) b0]);
        }
        else
        {
            level = 10.0f * std::log10 (sum / (float) (hi - lo + 1) + 1.0e-12f);
        }
        const juce::Point<float> pt (x, dbToY (level, r));

        if (! started)
        {
            if (closed) { p.startNewSubPath (x, r.getBottom()); p.lineTo (pt); }
            else        p.startNewSubPath (pt);
            started = true;
        }
        else
        {
            p.quadraticTo (prev, (prev + pt) * 0.5f);
        }
        prev = pt;
    }
    p.lineTo (prev);
    if (closed)
    {
        p.lineTo (prev.x, r.getBottom());
        p.closeSubPath();
    }
    return p;
}

void SpectrumView::paint (juce::Graphics& g)
{
    using namespace juce;
    const auto r = plotArea();

    // grid
    struct GridLine { float f; bool major; };
    const GridLine freqs[] = { { 20, true }, { 30, false }, { 40, false }, { 50, true }, { 60, false }, { 80, false },
                               { 100, true }, { 200, true }, { 300, false }, { 400, false }, { 500, true },
                               { 800, false }, { 1000, true }, { 2000, true } };
    g.setFont (Fonts::get (9.5f, Fonts::Weight::semibold, 0.05f));
    for (auto [f, major] : freqs)
    {
        const float x = freqToX (f, r);
        g.setColour (Colours::white.withAlpha (major ? 0.07f : 0.03f));
        g.drawVerticalLine (roundToInt (x), r.getY(), r.getBottom());
        if (major)
        {
            g.setColour (Palette::textFaint);
            const String label = f >= 1000 ? String ((int) (f / 1000)) + "k" : String ((int) f);
            g.drawText (label, Rectangle<float> (x - 20.0f, r.getBottom() + 2.0f, 40.0f, 12.0f), Justification::centred);
        }
    }
    for (float db = -12.0f; db > minDb; db -= 12.0f)
    {
        const float y = dbToY (db, r);
        g.setColour (Colours::white.withAlpha (0.04f));
        g.drawHorizontalLine (roundToInt (y), r.getX(), r.getRight());
        g.setColour (Palette::textFaint);
        g.drawText (String ((int) db), Rectangle<float> (r.getRight() + 3.0f, y - 6.0f, 24.0f, 12.0f), Justification::centredLeft);
    }

    // bass region
    const float freq = freqParam.convertFrom0to1 (freqParam.getValue());
    const float fx = freqToX (freq, r);
    g.setGradientFill (ColourGradient (Palette::molten2.withAlpha (0.10f), r.getX(), r.getY(),
                                       Palette::molten2.withAlpha (0.02f), fx, r.getY(), false));
    g.fillRect (Rectangle<float> (r.getX(), r.getY(), fx - r.getX(), r.getHeight()));

    // curves
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (r.toNearestInt());

        auto inPath = makePath (input, r, false);
        g.setColour (Colours::white.withAlpha (0.28f));
        g.strokePath (inPath, PathStrokeType (1.2f, PathStrokeType::curved, PathStrokeType::rounded));

        auto outFill = makePath (output, r, true);
        g.setGradientFill (ColourGradient (Palette::molten2.withAlpha (0.32f), 0.0f, r.getY(),
                                           Palette::molten3.withAlpha (0.0f), 0.0f, r.getBottom(), false));
        g.fillPath (outFill);

        auto outPath = makePath (output, r, false);
        g.setColour (Palette::molten2.withAlpha (0.18f));
        g.strokePath (outPath, PathStrokeType (5.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setGradientFill (moltenGradient (r.getTopLeft(), r.getTopRight()));
        g.strokePath (outPath, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // FREQ handle
    const bool active = dragging || hover;
    g.setColour (Palette::molten1.withAlpha (active ? 0.9f : 0.55f));
    const float dashes[] = { 4.0f, 4.0f };
    g.drawDashedLine (Line<float> (fx, r.getY() + 22.0f, fx, r.getBottom()), dashes, 2, active ? 1.6f : 1.1f);

    const String label = String (roundToInt (freq)) + " Hz";
    auto pill = Rectangle<float> (64.0f, 20.0f).withCentre ({ jlimit (r.getX() + 32.0f, r.getRight() - 32.0f, fx), r.getY() + 10.0f });
    g.setGradientFill (moltenGradient (pill.getTopLeft(), pill.getBottomRight()));
    g.fillRoundedRectangle (pill, 10.0f);
    if (active)
    {
        g.setColour (Palette::molten1.withAlpha (0.35f));
        g.drawRoundedRectangle (pill.expanded (2.0f), 12.0f, 2.0f);
    }
    g.setColour (Colours::white);
    g.setFont (Fonts::get (11.0f, Fonts::Weight::extrabold, 0.04f));
    g.drawText (label, pill, Justification::centred);

    g.setColour (Palette::textDim);
    g.setFont (Fonts::get (9.5f, Fonts::Weight::extrabold, 0.18f));
    g.drawText ("GRAVE", Rectangle<float> (r.getX() + 8.0f, r.getBottom() - 18.0f, 80.0f, 14.0f), Justification::centredLeft);
}

bool SpectrumView::nearHandle (juce::Point<float> p) const
{
    const auto r = plotArea();
    const float fx = freqToX (freqParam.convertFrom0to1 (freqParam.getValue()), r);
    return std::abs (p.x - fx) < 12.0f && r.expanded (0.0f, 12.0f).contains (p);
}

void SpectrumView::setFreqFromX (float x)
{
    const float f = juce::jlimit (60.0f, 250.0f, xToFreq (x, plotArea()));
    freqParam.setValueNotifyingHost (freqParam.convertTo0to1 (f));
}

void SpectrumView::mouseMove (const juce::MouseEvent& e)
{
    const bool h = nearHandle (e.position);
    if (h != hover) { hover = h; repaint(); }
    setMouseCursor (h ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
}

void SpectrumView::mouseExit (const juce::MouseEvent&) { hover = false; repaint(); }

void SpectrumView::mouseDown (const juce::MouseEvent& e)
{
    if (! nearHandle (e.position))
        return;
    dragging = true;
    freqParam.beginChangeGesture();
    setFreqFromX (e.position.x);
}

void SpectrumView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging)
        setFreqFromX (e.position.x);
}

void SpectrumView::mouseUp (const juce::MouseEvent&)
{
    if (dragging)
    {
        freqParam.endChangeGesture();
        dragging = false;
        repaint();
    }
}

void SpectrumView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! nearHandle (e.position))
        return;
    freqParam.beginChangeGesture();
    freqParam.setValueNotifyingHost (freqParam.convertTo0to1 (110.0f));
    freqParam.endChangeGesture();
}

//==============================================================================
SubforgeView::SubforgeView (SubforgeProcessor& p)
    : processor (p), spectrum (p)
{
    setupKnob (bassKnob, ParamIDs::bass, bassAtt,
               utf8 ("GRAVE: aumenta o grave e deixa ele agressivo. Um compressor interno segura o volume."), false, 50.0);
    setupKnob (satKnob, ParamIDs::saturation, satAtt,
               utf8 ("SATURA\xc3\x87\xc3\x83O: esquenta e suja o grave. O volume \xc3\xa9 compensado sozinho."), false, 25.0);
    setupKnob (subKnob, ParamIDs::sub, subAtt,
               utf8 ("SUB: cria um sub-grave uma oitava abaixo da nota. Melhor em baixo de uma nota por vez."), true, 0.0);
    setupKnob (harmKnob, ParamIDs::harmonics, harmAtt,
               utf8 ("HARM\xc3\x94NICOS: faz o grave aparecer em celular, notebook e caixinha."), true, 30.0);
    setupKnob (colorKnob, ParamIDs::harmColor, colorAtt,
               utf8 ("COR: tipo dos harm\xc3\xb4nicos. Para a esquerda = redondo e quente. Para a direita = rasgado, corta mais no celular."), true, 40.0);
    setupKnob (punchKnob, ParamIDs::punch, punchAtt,
               utf8 ("PUNCH: para a direita = ataque mais forte. Para a esquerda = grave mais suave e cont\xc3\xadnuo."), true, 0.0);
    setupKnob (duckKnob, ParamIDs::duck, duckAtt,
               utf8 ("DUCK: abaixa o grave quando o kick bate. No FL, mande o kick para o sidechain do Subforge."), true, 0.0);
    setupKnob (freqKnob, ParamIDs::freq, freqAtt,
               utf8 ("FREQU\xc3\x8aNCIA: at\xc3\xa9 onde vai o grave tratado pelo plugin."), true, 110.0);
    setupKnob (mixKnob, ParamIDs::mix, mixAtt,
               utf8 ("MIX: mistura o efeito com o som original."), true, 100.0);
    setupKnob (outKnob, ParamIDs::output, outAtt,
               utf8 ("SA\xc3\x8d" "DA: volume final do plugin."), true, 0.0);
    punchKnob.getProperties().set ("bipolar", true);
    outKnob.getProperties().set ("bipolar", true);

    // ON / OFF
    boostAtt = std::make_unique<juce::ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::boostOn),
        [this] (float v)
        {
            const bool on = v > 0.5f;
            onButton.setToggleState (on, juce::dontSendNotification);
            offButton.setToggleState (! on, juce::dontSendNotification);
            for (auto* k : { &bassKnob, &subKnob, &harmKnob, &colorKnob })
                k->setAlpha (on ? 1.0f : 0.4f);
        });
    onButton.onClick  = [this] { boostAtt->setValueAsCompleteGesture (1.0f); };
    offButton.onClick = [this] { boostAtt->setValueAsCompleteGesture (0.0f); };
    onButton.setTooltip ("Liga o ganho do grave (GRAVE, SUB e HARMONICOS).");
    offButton.setTooltip ("Desliga o ganho do grave. Saturacao, punch e o resto continuam funcionando.");
    addAndMakeVisible (onButton);
    addAndMakeVisible (offButton);

    // saturation type (vertical segmented)
    typeAtt = std::make_unique<juce::ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::satType),
        [this] (float v)
        {
            const int t = juce::roundToInt (v);
            for (int i = 0; i < 3; ++i)
                typeButtons[i].setToggleState (i == t, juce::dontSendNotification);
        });
    const juce::String typeTips[] = { utf8 ("V\xc3\xa1lvula: quente e encorpado."),
                                      utf8 ("Fita: suave e arredondado."),
                                      utf8 ("Fuzz: agressivo e rasgado.") };
    const SegmentButton::Edge edges[] = { SegmentButton::Edge::first, SegmentButton::Edge::middle, SegmentButton::Edge::last };
    for (int i = 0; i < 3; ++i)
    {
        typeButtons[i].setEdge (edges[i], true);
        const juce::String upper[] = { utf8 ("V\xc3\x81LVULA"), "FITA", "FUZZ" };
        typeButtons[i].setButtonText (upper[i]);
        typeButtons[i].setTooltip (typeTips[i]);
        typeButtons[i].onClick = [this, i] { typeAtt->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (typeButtons[i]);
    }

    // toggles
    monoAtt = std::make_unique<juce::ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::mono),
        [this] (float v) { monoButton.setToggleState (v > 0.5f, juce::dontSendNotification); });
    monoButton.onClick = [this] { monoAtt->setValueAsCompleteGesture (monoButton.getToggleState() ? 0.0f : 1.0f); };
    monoButton.setTooltip (utf8 ("Grave em mono: mais firme e centralizado. Padr\xc3\xa3o em pared\xc3\xa3o e club."));
    addAndMakeVisible (monoButton);

    listenAtt = std::make_unique<juce::ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::listen),
        [this] (float v) { listenButton.setToggleState (v > 0.5f, juce::dontSendNotification); });
    listenButton.onClick = [this] { listenAtt->setValueAsCompleteGesture (listenButton.getToggleState() ? 0.0f : 1.0f); };
    listenButton.setTooltip (utf8 ("Escuta s\xc3\xb3 o grave que o Subforge est\xc3\xa1 tratando. Lembre de desligar depois!"));
    addAndMakeVisible (listenButton);

    // presets
    rebuildPresetMenu();
    presetBox.setTooltip ("Presets prontos. Escolha um e ajuste a gosto.");
    presetBox.onChange = [this] { onPresetChosen (presetBox.getSelectedId()); };

    saveButton.setTooltip (utf8 ("Salva o ajuste atual como um preset seu. Ele aparece no menu em \"Meus presets\"."));
    saveButton.onClick = [this] { askToSaveUserPreset(); };
    addAndMakeVisible (saveButton);

    prevPreset.onClick = [this] { stepPreset (-1); };
    nextPreset.onClick = [this] { stepPreset (1); };
    prevPreset.setTooltip ("Preset anterior");
    nextPreset.setTooltip (utf8 ("Pr\xc3\xb3ximo preset"));
    addAndMakeVisible (presetBox);
    addAndMakeVisible (prevPreset);
    addAndMakeVisible (nextPreset);

    // A/B
    abButtons[0].setButtonText ("A");
    abButtons[1].setButtonText ("B");
    abButtons[0].setEdge (SegmentButton::Edge::first, false);
    abButtons[1].setEdge (SegmentButton::Edge::last, false);
    for (int i = 0; i < 2; ++i)
    {
        abButtons[i].setTooltip ("Compare dois ajustes: mexa no A, troque para o B, mexa de novo e compare.");
        abButtons[i].onClick = [this, i] { if (processor.getABSlot() != i) processor.switchAB(); };
        addAndMakeVisible (abButtons[i]);
    }
    copyButton.setTooltip ("Copia o ajuste atual para o outro lado (A ou B).");
    copyButton.onClick = [this] { processor.copyCurrentToOther(); };
    addAndMakeVisible (copyButton);
    addChildComponent (updatePill);
    updatePill.setVisible (updatePill.hasUpdate());

    addAndMakeVisible (spectrum);

    inMeter.setTooltip ("Volume de entrada");
    outMeter.setTooltip (utf8 ("Volume de sa\xc3\xad" "da"));
    grMeter.setTooltip (utf8 ("Quanto o grave est\xc3\xa1 sendo segurado (compressor + duck), em dB"));
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (grMeter);

    boostAtt->sendInitialUpdate();
    typeAtt->sendInitialUpdate();
    monoAtt->sendInitialUpdate();
    listenAtt->sendInitialUpdate();

    setSize (baseWidth, baseHeight);
    timerCallback();
    startTimerHz (30);
}

SubforgeView::~SubforgeView()
{
    stopTimer();
}

void SubforgeView::setupKnob (juce::Slider& k, const char* paramId,
                              std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att,
                              const juce::String& tooltip, bool small, double defaultValue)
{
    k.getProperties().set ("small", small);
    k.setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    k.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    k.setColour (juce::Slider::textBoxTextColourId,       Palette::text);
    k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, small ? 76 : 96, small ? 18 : 24);
    k.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k.setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    k.setVelocityBasedMode (false);
    k.setMouseDragSensitivity (small ? 220 : 280);
    k.setTooltip (tooltip + utf8 ("\nDuplo clique: volta ao padr\xc3\xa3o. Ctrl + arrastar: ajuste fino."));
    addAndMakeVisible (k);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramId, k);
    k.setDoubleClickReturnValue (true, defaultValue);
}

void SubforgeView::pumpForPreview (int frames)
{
    for (int i = 0; i < frames; ++i)
        timerCallback();
}

void SubforgeView::rebuildPresetMenu()
{
    presetBox.clear (juce::dontSendNotification);
    auto* root = presetBox.getRootMenu();

    // factory presets: one submenu per category
    juce::String cat;
    juce::PopupMenu sub;
    auto flush = [&]
    {
        if (cat.isNotEmpty())
            root->addSubMenu (cat, sub);
        sub = {};
    };
    for (int i = 0; i < processor.getNumPrograms(); ++i)
    {
        const auto c = SubforgeProcessor::getPresetCategory (i);
        if (c != cat) { flush(); cat = c; }
        sub.addItem (i + 1, SubforgeProcessor::getPresetName (i));
    }
    flush();

    // the user's own presets
    userPresetFiles = SubforgeProcessor::userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.subforge");
    std::sort (userPresetFiles.begin(), userPresetFiles.end(),
               [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });

    root->addSeparator();
    juce::PopupMenu mine;
    if (userPresetFiles.isEmpty())
        mine.addItem (juce::PopupMenu::Item (utf8 ("(nenhum ainda: clique em SALVAR)")).setEnabled (false));
    for (int i = 0; i < userPresetFiles.size(); ++i)
        mine.addItem (userPresetBaseId + i, userPresetFiles.getReference (i).getFileNameWithoutExtension());
    mine.addSeparator();
    mine.addItem (openFolderId, "Abrir pasta dos meus presets");
    root->addSubMenu ("Meus presets", mine);

    shownPreset = -1; // let the timer re-select the current factory preset
}

void SubforgeView::onPresetChosen (int id)
{
    if (id == openFolderId)
    {
        auto folder = SubforgeProcessor::userPresetFolder();
        folder.createDirectory();
        folder.startAsProcess();
        showPresetName();
        return;
    }
    if (id >= userPresetBaseId && id - userPresetBaseId < userPresetFiles.size())
    {
        const auto f = userPresetFiles.getReference (id - userPresetBaseId);
        if (processor.loadUserPreset (f))
            userPresetName = f.getFileNameWithoutExtension();
        showPresetName();
        return;
    }
    if (id >= 1 && id <= processor.getNumPrograms())
    {
        userPresetName.clear();
        processor.setCurrentProgram (id - 1); // choosing the same one again resets your tweaks
        shownPreset = -1;
    }
}

void SubforgeView::showPresetName()
{
    if (userPresetName.isNotEmpty())
    {
        presetBox.setText (userPresetName, juce::dontSendNotification);
        presetBox.setTooltip ("Seu preset.");
    }
    else
    {
        shownPreset = -1;
    }
}

void SubforgeView::askToSaveUserPreset()
{
    auto* w = new juce::AlertWindow ("Salvar preset", utf8 ("D\xc3\xaa um nome para o seu preset:"), juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", userPresetName.isNotEmpty() ? userPresetName : juce::String ("Meu grave"));
    w->addButton ("SALVAR", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("CANCELAR", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<SubforgeView> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        const auto name = juce::File::createLegalFileName (w->getTextEditorContents ("name").trim());
        if (safe == nullptr || result != 1 || name.isEmpty())
            return;
        auto folder = SubforgeProcessor::userPresetFolder();
        folder.createDirectory();
        if (safe->processor.saveUserPreset (folder.getChildFile (name + ".subforge")))
        {
            safe->rebuildPresetMenu();
            safe->userPresetName = name;
            safe->showPresetName();
        }
    }), true);
}

void SubforgeView::stepPreset (int delta)
{
    userPresetName.clear();
    shownPreset = -1;
    const int n = processor.getNumPrograms();
    processor.setCurrentProgram ((processor.getCurrentProgram() + delta + n) % n);
}

void SubforgeView::timerCallback()
{
    auto& e = processor.getEngine();
    inMeter.setLevel (juce::Decibels::gainToDecibels (e.readInputPeak(), -100.0f));
    outMeter.setLevel (juce::Decibels::gainToDecibels (e.readOutputPeak(), -100.0f));
    grMeter.setLevel (e.readGainReductionDb());
    spectrum.update();

    const int prog = processor.getCurrentProgram();
    if (prog != shownPreset && userPresetName.isEmpty())
    {
        shownPreset = prog;
        presetBox.setSelectedId (prog + 1, juce::dontSendNotification);
        presetBox.setTooltip (SubforgeProcessor::getPresetHint (prog));
    }
    else if (prog != shownPreset && shownPreset >= 0)
    {
        // a factory preset was chosen from the host / arrows while a user preset was shown
        userPresetName.clear();
    }
    const int ab = processor.getABSlot();
    if (ab != shownAB)
    {
        shownAB = ab;
        abButtons[0].setToggleState (ab == 0, juce::dontSendNotification);
        abButtons[1].setToggleState (ab == 1, juce::dontSendNotification);
    }
}

//==============================================================================
void SubforgeView::drawGlassPanel (juce::Graphics& g, juce::Rectangle<float> r,
                                   const juce::String& title, const juce::String& subtitle) const
{
    using namespace juce;
    constexpr float cr = 14.0f;

    for (int i = 0; i < 6; ++i) // soft shadow
    {
        g.setColour (Colours::black.withAlpha (0.07f));
        g.fillRoundedRectangle (r.translated (0.0f, 3.0f + (float) i).expanded ((float) i), cr + (float) i);
    }

    g.setGradientFill (ColourGradient (Colour (0xff1c1b21), r.getX(), r.getY(),
                                       Colour (0xff100f13), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, cr);

    // glass sheen on the upper part
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.035f), r.getX(), r.getY(),
                                       Colours::transparentWhite, r.getX(), r.getY() + r.getHeight() * 0.45f, false));
    g.fillRoundedRectangle (r, cr);

    g.setColour (Colours::white.withAlpha (0.06f));
    g.drawRoundedRectangle (r.reduced (0.5f), cr, 1.0f);
    g.setColour (Colours::white.withAlpha (0.08f));
    g.drawHorizontalLine (roundToInt (r.getY()) + 1, r.getX() + cr, r.getRight() - cr);

    if (title.isEmpty())
        return;

    g.setColour (Palette::text);
    g.setFont (Fonts::get (13.0f, Fonts::Weight::extrabold, 0.16f));
    g.drawText (title, Rectangle<float> (r.getX(), r.getY() + 16.0f, r.getWidth(), 18.0f), Justification::centred);

    if (subtitle.isNotEmpty())
    {
        g.setColour (Palette::textDim);
        g.setFont (Fonts::get (10.5f, Fonts::Weight::regular, 0.04f));
        g.drawText (subtitle, Rectangle<float> (r.getX(), r.getY() + 35.0f, r.getWidth(), 14.0f), Justification::centred);
    }
}

void SubforgeView::buildBackground()
{
    using namespace juce;

    const float scale = 3.0f; // stays crisp when the window is scaled up / HiDPI
    const int W = getWidth(), H = getHeight();
    background = Image (Image::ARGB, roundToInt (W * scale), roundToInt (H * scale), true);

    Graphics g (background);
    g.addTransform (AffineTransform::scale (scale));
    const auto area = getLocalBounds().toFloat();

    g.setGradientFill (ColourGradient (Palette::bgTop, 0.0f, 0.0f, Palette::bgBottom, 0.0f, (float) H, false));
    g.fillAll();

    // ember glow from the top-left + cool rim on the right
    g.setGradientFill (ColourGradient (Palette::molten2.withAlpha (0.13f), 120.0f, -40.0f,
                                       Colours::transparentBlack, 620.0f, 300.0f, true));
    g.fillRect (area);
    g.setGradientFill (ColourGradient (Colour (0xff3a3f5a).withAlpha (0.12f), (float) W + 60.0f, (float) H,
                                       Colours::transparentBlack, (float) W - 420.0f, 200.0f, true));
    g.fillRect (area);

    // fine brushed texture
    g.setColour (Colours::white.withAlpha (0.010f));
    for (int y = 0; y < H; y += 2)
        g.drawHorizontalLine (y, 0.0f, (float) W);

    // subtle grain
    {
        Image::BitmapData bd (background, Image::BitmapData::readWrite);
        Random rng (0x5f0e);
        for (int y = 0; y < bd.height; ++y)
            for (int x = 0; x < bd.width; ++x)
            {
                const float n = rng.nextFloat();
                if (n < 0.05f || n > 0.95f)
                {
                    auto col = bd.getPixelColour (x, y);
                    bd.setPixelColour (x, y, n < 0.5f ? col.darker (0.18f) : col.brighter (0.08f));
                }
            }
    }

    // ---- header -------------------------------------------------------------
    {
        // emblem: hexagon with a sub wave
        const auto ec = Point<float> (44.0f, 36.0f);
        Path hex;
        for (int i = 0; i < 6; ++i)
        {
            const auto pt = ec.getPointOnCircumference (17.0f, MathConstants<float>::pi / 3.0f * (float) i);
            if (i == 0) hex.startNewSubPath (pt); else hex.lineTo (pt);
        }
        hex.closeSubPath();
        g.setGradientFill (moltenGradient (ec.translated (-17.0f, -17.0f), ec.translated (17.0f, 17.0f)));
        g.fillPath (hex);
        g.setColour (Colours::white.withAlpha (0.25f));
        g.strokePath (hex, PathStrokeType (1.0f));

        Path wave;
        for (int i = 0; i <= 24; ++i)
        {
            const float t = (float) i / 24.0f;
            const Point<float> pt (ec.x - 9.0f + 18.0f * t, ec.y + 4.5f * std::sin (t * MathConstants<float>::twoPi));
            if (i == 0) wave.startNewSubPath (pt); else wave.lineTo (pt);
        }
        g.setColour (Colours::white);
        g.strokePath (wave, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));

        // wordmark
        auto logoFont = Fonts::get (25.0f, Fonts::Weight::extrabold, 0.16f);
        g.setFont (logoFont);
        const float subW = GlyphArrangement::getStringWidth (logoFont, "SUB");
        g.setGradientFill (moltenGradient ({ 72.0f, 20.0f }, { 72.0f + subW, 48.0f }));
        g.drawText ("SUB", Rectangle<float> (72.0f, 18.0f, subW + 6.0f, 28.0f), Justification::centredLeft);
        g.setColour (Palette::text);
        g.setFont (Fonts::get (25.0f, Fonts::Weight::regular, 0.16f));
        g.drawText ("FORGE", Rectangle<float> (72.0f + subW + 2.0f, 18.0f, 160.0f, 28.0f), Justification::centredLeft);

        g.setColour (Palette::textDim);
        g.setFont (Fonts::get (8.5f, Fonts::Weight::semibold, 0.42f));
        g.drawText ("LOW-END ENHANCER", Rectangle<float> (73.0f, 45.0f, 200.0f, 12.0f), Justification::centredLeft);
    }

    g.setColour (Colours::white.withAlpha (0.05f));
    g.drawHorizontalLine (70, 24.0f, (float) W - 24.0f);

    // ---- panels -------------------------------------------------------------
    drawGlassPanel (g, spectrumPanel, {}, {});
    drawGlassPanel (g, bassPanel,  "GRAVE", "agressivo & controlado");
    drawGlassPanel (g, boostPanel, "GANHO", "do grave");
    drawGlassPanel (g, satPanel,   utf8 ("SATURA\xc3\x87\xc3\x83O"), "calor & sujeira");
    drawGlassPanel (g, meterPanel, utf8 ("N\xc3\x8dVEL"), {});
    drawGlassPanel (g, stripPanel, {}, {});

    const String stripTitles[] = { "SUB", utf8 ("HARM\xc3\x94NICOS"), "COR", "PUNCH", "DUCK",
                                   utf8 ("FREQU\xc3\x8aNCIA"), "MIX", utf8 ("SA\xc3\x8d" "DA"), {} };
    for (int i = 0; i < 9; ++i)
    {
        if (stripTitles[i].isNotEmpty())
        {
            g.setColour (Palette::textDim);
            g.setFont (Fonts::get (9.5f, Fonts::Weight::extrabold, 0.16f));
            g.drawText (stripTitles[i], stripSlots[i].withHeight (14.0f).translated (0.0f, 10.0f), Justification::centred);
        }
        if (i > 0)
        {
            g.setColour (Colours::white.withAlpha (0.05f));
            g.drawVerticalLine (roundToInt (stripSlots[i].getX()), stripSlots[i].getY() + 16.0f, stripSlots[i].getBottom() - 16.0f);
        }
    }

    // ---- footer: discreet signature -------------------------------------------
    const float fy = (float) H - 24.0f;
    g.setColour (Palette::textFaint);
    g.setFont (Fonts::get (9.5f, Fonts::Weight::semibold, 0.12f));
    g.drawText ("v" JucePlugin_VersionString "   /   4X OVERSAMPLING", Rectangle<float> (26.0f, fy, 300.0f, 14.0f),
                Justification::centredLeft);

    auto f1 = Fonts::get (9.5f, Fonts::Weight::regular, 0.06f);
    auto f2 = Fonts::get (9.5f, Fonts::Weight::extrabold, 0.06f);
    const float w1 = GlyphArrangement::getStringWidth (f1, "made by ");
    const float w2 = GlyphArrangement::getStringWidth (f2, "Hazzard");
    const float sx = (float) W - 26.0f - w1 - w2;
    g.setColour (Palette::textFaint);
    g.setFont (f1);
    g.drawText ("made by ", Rectangle<float> (sx, fy, w1 + 2.0f, 14.0f), Justification::centredLeft);
    g.setColour (Palette::molten2.withAlpha (0.7f));
    g.setFont (f2);
    g.drawText ("Hazzard", Rectangle<float> (sx + w1, fy, w2 + 4.0f, 14.0f), Justification::centredLeft);
}

//==============================================================================
UpdatePill::UpdatePill()
{
    const auto f = UpdateInfo::latestVersionFile();
    if (f.existsAsFile())
    {
        const auto v = f.loadFileAsString().trim();
        if (v.isNotEmpty() && UpdateInfo::compareVersions (JucePlugin_VersionString, v) < 0)
            newVersion = v;
    }
    setVisible (hasUpdate());
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip (utf8 ("Clique para abrir o Subforge Manager e atualizar (feche o FL Studio antes de instalar)."));
}

void UpdatePill::paint (juce::Graphics& g)
{
    using namespace juce;
    const auto b = getLocalBounds().toFloat().reduced (0.5f);
    const bool over = isMouseOver();
    g.setGradientFill (moltenGradient (b.getTopLeft(), b.getBottomRight()));
    g.setOpacity (over ? 0.32f : 0.2f);
    g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
    g.setOpacity (1.0f);
    g.setColour (Palette::molten2.withAlpha (over ? 1.0f : 0.75f));
    g.drawRoundedRectangle (b, b.getHeight() * 0.5f, 1.0f);

    const float dot = 5.0f;
    g.setColour (Palette::molten1);
    g.fillEllipse (b.getX() + 9.0f, b.getCentreY() - dot * 0.5f, dot, dot);

    g.setColour (Palette::text);
    g.setFont (Fonts::get (9.5f, Fonts::Weight::semibold, 0.1f));
    g.drawText (utf8 ("NOVA VERS\xc3\x83O v") + newVersion + utf8 ("  \xe2\x80\xa2  ATUALIZAR"),
                b.withTrimmedLeft (14.0f), Justification::centred);
}

void UpdatePill::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mouseWasClicked())
        return;
   #if JUCE_WINDOWS
    const auto exe = UpdateInfo::managerInstallDir().getChildFile (UpdateInfo::managerExe);
    if (exe.existsAsFile() && exe.startAsProcess())
        return;
   #endif
    juce::URL (UpdateInfo::releasesPageUrl()).launchInDefaultBrowser();
}

void SubforgeView::paint (juce::Graphics& g)
{
    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat());
    else
        g.fillAll (Palette::bgBottom);
}

void SubforgeView::resized()
{
    using R = juce::Rectangle<float>;
    const float W = (float) baseWidth;

    // header controls
    const float pbW = 260.0f, pbY = 20.0f, pbH = 32.0f;
    const float pbX = (W - pbW) * 0.5f;
    prevPreset.setBounds (R (pbX - 38.0f, pbY, 32.0f, pbH).toNearestInt());
    presetBox.setBounds (R (pbX, pbY, pbW, pbH).toNearestInt());
    nextPreset.setBounds (R (pbX + pbW + 6.0f, pbY, 32.0f, pbH).toNearestInt());

    copyButton.setBounds (R (W - 24.0f - 74.0f, pbY + 2.0f, 74.0f, pbH - 4.0f).toNearestInt());
    abButtons[1].setBounds (R (W - 24.0f - 74.0f - 10.0f - 36.0f, pbY + 2.0f, 36.0f, pbH - 4.0f).toNearestInt());
    abButtons[0].setBounds (R (W - 24.0f - 74.0f - 10.0f - 72.0f, pbY + 2.0f, 36.0f, pbH - 4.0f).toNearestInt());
    saveButton.setBounds (R (pbX + pbW + 46.0f, pbY + 2.0f, 74.0f, pbH - 4.0f).toNearestInt());

    // footer: update pill (only visible when the Manager found a newer version)
    updatePill.setBounds (R ((W - 230.0f) * 0.5f, (float) baseHeight - 28.0f, 230.0f, 22.0f).toNearestInt());

    // analyzer
    spectrumPanel = R (24.0f, 84.0f, W - 48.0f, 168.0f);
    spectrum.setBounds (spectrumPanel.reduced (2.0f).toNearestInt());

    // main row
    const float top = 266.0f, h = 222.0f;
    bassPanel  = R (24.0f,  top, 250.0f, h);
    boostPanel = R (286.0f, top, 150.0f, h);
    satPanel   = R (448.0f, top, 330.0f, h);
    meterPanel = R (790.0f, top, 146.0f, h);

    bassKnob.setBounds (bassPanel.withTrimmedTop (54.0f).reduced (30.0f, 4.0f).toNearestInt());

    auto satArea = satPanel.withTrimmedTop (54.0f).reduced (14.0f, 4.0f);
    auto typeCol = satArea.removeFromRight (104.0f).withSizeKeepingCentre (96.0f, 108.0f).translated (0.0f, -12.0f);
    satKnob.setBounds (satArea.reduced (12.0f, 0.0f).toNearestInt());
    for (int i = 0; i < 3; ++i)
        typeButtons[i].setBounds (typeCol.withHeight (36.0f).translated (0.0f, 36.0f * (float) i).toNearestInt());

    auto b = boostPanel.withTrimmedTop (64.0f).reduced (16.0f, 0.0f);
    onButton.setBounds (b.removeFromTop (60.0f).toNearestInt());
    b.removeFromTop (14.0f);
    offButton.setBounds (b.removeFromTop (60.0f).toNearestInt());

    auto m = meterPanel.withTrimmedTop (42.0f).reduced (12.0f, 14.0f);
    const float mw = m.getWidth() / 3.0f;
    inMeter.setBounds (m.withWidth (mw).toNearestInt());
    outMeter.setBounds (m.withX (m.getX() + mw).withWidth (mw).toNearestInt());
    grMeter.setBounds (m.withX (m.getX() + 2.0f * mw).withWidth (mw).toNearestInt());

    // bottom strip: 8 knobs + toggle column
    stripPanel = R (24.0f, 500.0f, W - 48.0f, 106.0f);
    const float toggleW = 146.0f;
    const float knobW = (stripPanel.getWidth() - toggleW) / 8.0f;
    for (int i = 0; i < 8; ++i)
        stripSlots[i] = stripPanel.withX (stripPanel.getX() + knobW * (float) i).withWidth (knobW);
    stripSlots[8] = stripPanel.withX (stripPanel.getX() + knobW * 8.0f).withWidth (toggleW);

    juce::Slider* smalls[] = { &subKnob, &harmKnob, &colorKnob, &punchKnob, &duckKnob, &freqKnob, &mixKnob, &outKnob };
    for (int i = 0; i < 8; ++i)
        smalls[i]->setBounds (stripSlots[i].withTrimmedTop (24.0f).withTrimmedBottom (4.0f).reduced (12.0f, 0.0f).toNearestInt());

    auto tcol = stripSlots[8].reduced (14.0f, 16.0f);
    monoButton.setBounds (tcol.removeFromTop (34.0f).toNearestInt());
    tcol.removeFromTop (6.0f);
    listenButton.setBounds (tcol.removeFromTop (34.0f).toNearestInt());

    buildBackground();
}

//==============================================================================
SubforgeEditor::SubforgeEditor (SubforgeProcessor& p)
    : AudioProcessorEditor (&p), processor (p), view (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (view);
    view.sendLookAndFeelChange(); // make every child pick up fonts & colours

    const int w = SubforgeView::baseWidth, h = SubforgeView::baseHeight;
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (w * 0.7f), juce::roundToInt (h * 0.7f),
                     juce::roundToInt (w * 1.6f), juce::roundToInt (h * 1.6f));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) w / (double) h);

    const float s = juce::jlimit (0.7f, 1.6f, processor.uiScale);
    setSize (juce::roundToInt (w * s), juce::roundToInt (h * s));
}

SubforgeEditor::~SubforgeEditor()
{
    setLookAndFeel (nullptr);
}

void SubforgeEditor::pumpForPreview (int frames) { view.pumpForPreview (frames); }

void SubforgeEditor::resized()
{
    const float s = (float) getWidth() / (float) SubforgeView::baseWidth;
    processor.uiScale = s;
    view.setBounds (0, 0, SubforgeView::baseWidth, SubforgeView::baseHeight);
    view.setTransform (juce::AffineTransform::scale (s));
}
