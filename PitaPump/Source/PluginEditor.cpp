#include "PluginEditor.h"
#include "Presets.h"

#if SHAK_HAS_LOGO
 #include "BinaryData.h"
#endif

using namespace juce;

namespace
{
    constexpr int kWidth = 1000, kHeight = 630;
    using skin::engrave;

    float curvePower (const pump::Params& p) { return std::pow (2.0f, (0.5f - p.curve) * 4.0f); }
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const String& paramId, const String& n,
            Colour accent, const String& sfx, int size)
    : name (n), suffix (sfx), knobSize (size)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setColour (Slider::rotarySliderFillColourId, accent);
    addAndMakeVisible (slider);
    att = std::make_unique<SliderAtt> (state, paramId, slider);
    if (auto* p = state.getParameter (paramId))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));

    value.setJustificationType (Justification::centred);
    value.setFont (skin::monoFont (12.0f));
    value.setColour (Label::textColourId, Colours::white);
    value.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (value);

    auto update = [this]
    {
        const double v = slider.getValue();
        String num = (suffix == "dB" || suffix == "ms") ? String (v, 1) : String (roundToInt (v));
        if (suffix == "dB" && v > 0.0)
            num = "+" + num;
        value.setText (num + (suffix.isEmpty() ? "" : (suffix == "deg" ? String::fromUTF8 ("\xc2\xb0") : " " + suffix)),
                       dontSendNotification);
    };
    slider.onValueChange = update;
    update();
}

void Knob::resized()
{
    slider.setBounds ((getWidth() - knobSize) / 2, 0, knobSize, knobSize);
    value.setBounds (0, knobSize + 14, getWidth(), 15);
}

void Knob::paint (Graphics& g)
{
    g.setColour (skin::cobalt::label);
    g.setFont (skin::font (10.0f).withExtraKerningFactor (0.12f));
    g.drawText (name, 0, knobSize, getWidth(), 14, Justification::centred);
}

//==============================================================================
void CurveButton::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f, 0.5f).withTrimmedBottom (2.0f);
    skin::MetalLookAndFeel::drawKey (g, r, selected, isMouseOver(), false, ! selected);
    g.setColour (selected ? Colours::white : skin::cobalt::keyText);
    g.setFont (skin::font (jmin (12.0f, r.getWidth() * 0.13f)));
    g.drawFittedText (pump::shapeName (shape), r.toNearestInt().withTrimmedLeft (selected ? 0 : 12), Justification::centred, 1);
}

void CurveButton::mouseUp (const MouseEvent& e)
{
    if (! getLocalBounds().contains (e.getPosition()))
        return;
    if (auto* prm = proc.apvts.getParameter ("shape"))
    {
        proc.undo.beginNewTransaction();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) shape));
    }
}

//==============================================================================
void Meter::paint (Graphics& g)
{
    // a column of LEDs: blue rising from the bottom, or red falling from the top for gain reduction
    auto r = getLocalBounds().toFloat();
    g.setColour (skin::cobalt::lcd);
    g.fillRoundedRectangle (r, 3.0f);
    const float v = jmax (0.0f, shown);
    const float frac = isReduction ? jlimit (0.0f, 1.0f, 1.0f - v) : jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (v, -60.0f) + 60.0f) / 60.0f);
    auto in = r.reduced (2.0f);
    const int n = jmax (6, (int) (in.getHeight() / 7.0f));
    const float seg = in.getHeight() / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const float pos = ((float) i + 0.5f) / (float) n;
        const bool lit = isReduction ? (1.0f - pos) < frac : pos < frac;
        const auto c = isReduction ? Colour (0xffff3b2a) : pos > 0.85f ? Colour (0xffff3b2a) : pos > 0.65f ? Colour (0xffffc23d) : Colour (0xff5ad0ff);
        const auto led = Rectangle<float> (in.getX() + 1.0f, in.getBottom() - (float) (i + 1) * seg + 1.0f, in.getWidth() - 2.0f, seg - 2.0f);
        g.setColour (lit ? c : Colour (0xff122232));
        g.fillRoundedRectangle (led, 1.5f);
    }
    g.setColour (skin::cobalt::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
}

//==============================================================================
// the strip of chart paper the pen writes on (the gauge and piston sit to its right)
static Rectangle<float> paperArea (Rectangle<float> b) { return { 14.0f, 12.0f, b.getWidth() - 190.0f, b.getHeight() - 24.0f }; }

Rectangle<float> PumpDisplay::curveArea() const
{
    return paperArea (getLocalBounds().toFloat()).reduced (0.0f, 8.0f).withTrimmedTop (18.0f);
}

Point<float> PumpDisplay::toScreen (const pump::Point& pt, int cycle, const pump::Params& p) const
{
    const auto ca = curveArea();
    const float x = (cycle + pt.x * jmax (0.1f, p.release)) / pump::Engine::kCyclesShown;
    const float gain = 1.0f - p.depth * (1.0f - std::pow (pt.y, curvePower (p)));
    return { ca.getX() + x * ca.getWidth(), ca.getBottom() - gain * ca.getHeight() };
}

pump::Point PumpDisplay::fromScreen (Point<float> pos, const pump::Params& p) const
{
    const auto ca = curveArea();
    float xc = (pos.x - ca.getX()) / ca.getWidth() * pump::Engine::kCyclesShown;
    xc -= std::floor (xc);
    float x = jlimit (0.0f, 1.0f, xc / jmax (0.1f, p.release));

    // snap to the musical grid inside one cycle
    const double s = pump::snapBeats ((int) proc.apvts.getRawParameterValue ("snap")->load()) / pump::rateBeats (p.rate);
    if (s > 1.0 / 64.0 && s < 1.0)
        x = (float) (std::round (x / s) * s);

    const float gain = jlimit (0.0f, 1.0f, (ca.getBottom() - pos.y) / ca.getHeight());
    const float g = p.depth > 0.01f ? jlimit (0.0f, 1.0f, 1.0f - (1.0f - gain) / p.depth) : gain;
    return { jlimit (0.0f, 1.0f, x), std::pow (g, 1.0f / curvePower (p)) };
}

void PumpDisplay::paint (Graphics& g)
{
    auto& e = proc.engine;
    const auto p = proc.readParams();
    const auto b = getLocalBounds().toFloat();

    // the recorder's case
    g.setGradientFill (ColourGradient (Colour (0xff3a4652), 0, 0, Colour (0xff222b33), 0, b.getHeight(), false));
    g.fillRoundedRectangle (b, 8.0f);
    g.setColour (Colours::white.withAlpha (0.15f));
    g.drawHorizontalLine (1, 8.0f, b.getWidth() - 8.0f);

    // chart paper with its red grid
    const auto paper = paperArea (b);
    const auto ca = curveArea();
    const int cycles = pump::Engine::kCyclesShown;
    const float cw = ca.getWidth() / cycles;
    g.saveState();
    g.reduceClipRegion (paper.toNearestInt());
    g.setColour (Colour (0xfff6efdd));
    g.fillRect (paper);
    const double snap = pump::snapBeats ((int) proc.apvts.getRawParameterValue ("snap")->load()) / pump::rateBeats (p.rate);
    const int subs = (snap > 1.0 / 32.0 && snap < 1.0) ? (int) std::round (1.0 / snap) : 4;
    for (int c = 0; c <= cycles; ++c)
        for (int k = 0; k < subs && (c < cycles || k == 0); ++k)
        {
            g.setColour (Colour (200, 60, 60).withAlpha (k == 0 ? 0.3f : 0.12f));
            g.drawVerticalLine ((int) (ca.getX() + (float) c * cw + (float) k * cw / (float) subs), paper.getY(), paper.getBottom());
        }
    for (int j = 0; j <= 20; ++j)
    {
        g.setColour (Colour (200, 60, 60).withAlpha (j % 5 == 0 ? 0.2f : 0.08f));
        g.drawHorizontalLine ((int) (ca.getY() + ca.getHeight() * (float) j / 20.0f), paper.getX(), paper.getRight());
    }

    // the output audio, faint behind the trace
    const int w = (int) ca.getWidth();
    g.setColour (Colour (140, 90, 40).withAlpha (0.16f));
    for (int x = 0; x < w; x += 3)
    {
        const int slot = jmin (pump::Engine::kDisplaySlots - 1, x * pump::Engine::kDisplaySlots / jmax (1, w));
        const float a = jmin (1.0f, e.uiPeaks[(size_t) slot].load()) * ca.getHeight() * 0.48f;
        g.fillRect (ca.getX() + (float) x, ca.getCentreY() - a, 2.0f, a * 2.0f);
    }

    // the trace: inked behind the pen, still to come ahead of it
    const auto pts = e.getPoints();
    const double cycleMs = pump::rateBeats (p.rate) * 60000.0 / e.uiBpm.load();
    const float penX = ca.getX() + e.uiPos.load() * ca.getWidth();
    Path inked, ahead;
    bool inkStarted = false, aheadStarted = false;
    for (int x = 0; x <= w; ++x)
    {
        float xc = (float) x / w * cycles;
        xc = jmin (xc - std::floor (xc), 0.9999f);
        if (x == w) xc = 0.9999f;
        const float gain = pump::gainAt (p, xc, (float) (xc * cycleMs), pts.data(), (int) pts.size());
        const Point<float> pt (ca.getX() + (float) x, ca.getBottom() - gain * ca.getHeight());
        if (pt.x <= penX)        { if (! inkStarted)   { inked.startNewSubPath (pt); inkStarted = true; }   else inked.lineTo (pt); }
        if (pt.x >= penX - 1.0f) { if (! aheadStarted) { ahead.startNewSubPath (pt); aheadStarted = true; } else ahead.lineTo (pt); }
    }
    Path dashed;
    const float dashes[] = { 4.0f, 4.0f };
    PathStrokeType (1.4f).createDashedStroke (dashed, ahead, dashes, 2);
    g.setColour (Colour (30, 60, 120).withAlpha (0.35f));
    g.fillPath (dashed);
    g.setColour (skin::cobalt::ink);
    g.strokePath (inked, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));

    if (p.shape == pump::Draw)
        for (int c = 0; c < cycles; ++c)
            for (auto& pt : pts)
            {
                const auto sp = toScreen (pt, c, p);
                g.setColour (Colour (0xff142c44).withAlpha (c == 0 ? 1.0f : 0.4f));
                g.fillEllipse (sp.x - 4.5f, sp.y - 4.5f, 9.0f, 9.0f);
                g.setColour (Colour (0xfff6efdd));
                g.fillEllipse (sp.x - 2.0f, sp.y - 2.0f, 4.0f, 4.0f);
            }

    // the pen on its rail
    const float penY = ca.getBottom() - e.uiGain.load() * ca.getHeight();
    {
        ColourGradient rail (Colour (0xff8a96a1), penX - 1.5f, 0, Colour (0xff8a96a1), penX + 1.5f, 0, false);
        rail.addColour (0.5, Colour (0xffe9edf1));
        g.setGradientFill (rail);
        g.fillRect (penX - 1.5f, paper.getY(), 3.0f, paper.getHeight());
        const Rectangle<float> carriage (penX - 4.0f, penY - 6.0f, 22.0f, 12.0f);
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (carriage.translated (0, 2.0f), 4.0f);
        g.setGradientFill (ColourGradient (Colour (0xffe9edf1), 0, carriage.getY(), Colour (0xff8a96a1), 0, carriage.getBottom(), false));
        g.fillRoundedRectangle (carriage, 4.0f);
        g.setColour (skin::cobalt::ink);
        g.fillEllipse (penX - 6.0f, penY - 2.0f, 5.0f, 4.0f);
    }

    // info, printed in the corner of the chart
    static const char* trig[] = { "SYNC", "MIDI", "AUDIO" };
    static const char* const shapeNames[] = { "PUMP", "HARD CUT", "SMOOTH", "EXPO", "LOG", "SAW DOWN", "TRIANGLE", "GATE", "BOUNCE", "DRAW" };
    const String dot = String::fromUTF8 (" \xc2\xb7 ");
    const float pre = proc.apvts.getRawParameterValue ("pregain")->load();
    String info = String (trig[p.trigger]) + " " + pump::rateNames()[p.rate] + dot + "DEPTH " + String (roundToInt (p.depth * 100)) + "%"
                + dot + "PRE-AMP " + (pre > 0 ? "+" : "") + String (pre, 1) + " dB";
    if (p.autoGain)
        info << " (AUTO +" << String (e.uiAutoDb.load(), 1) << ")";
    info << dot << (p.shape == pump::Draw ? String ("CLICK TO ADD, DRAG TO MOVE, RIGHT-CLICK TO DELETE")
                                          : String (shapeNames[jlimit (0, 9, p.shape)]) + dot + String (e.uiBpm.load(), 1) + " BPM");
    g.setFont (skin::monoFont (11.0f).withExtraKerningFactor (0.12f));
    g.setColour (Colour (0xff8a1a10));
    g.drawText (info, paper.reduced (10.0f, 6.0f).withHeight (16.0f), Justification::left);

    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.18f), paper.getX(), 0, Colours::transparentBlack, paper.getX() + paper.getWidth() * 0.06f, 0, false));
    g.fillRect (paper);
    g.setGradientFill (ColourGradient (Colours::transparentBlack, paper.getRight() - paper.getWidth() * 0.06f, 0, Colours::black.withAlpha (0.18f), paper.getRight(), 0, false));
    g.fillRect (paper);
    g.restoreState();

    // PUMP PSI: a pressure gauge reading how hard it is pumping right now
    const float squeeze = jlimit (0.0f, 1.0f, 1.0f - e.uiGain.load());
    const auto dial = Rectangle<float> (b.getRight() - 162.0f, 18.0f, 148.0f, 148.0f);
    g.setColour (Colour (0xff3a4652));
    g.fillEllipse (dial.expanded (8.0f));
    g.setColour (Colour (0xffb9c3cc));
    g.fillEllipse (dial.expanded (6.0f));
    g.setGradientFill (ColourGradient (Colours::white, dial.getCentreX(), dial.getY() + dial.getHeight() * 0.4f, Colour (0xffe4e8ec), dial.getRight(), dial.getBottom(), true));
    g.fillEllipse (dial);
    const auto dc = dial.getCentre();
    const float a0 = degreesToRadians (-130.0f), span = degreesToRadians (260.0f), ar = dial.getWidth() * 0.5f - 18.0f;
    for (auto [from, to, col] : { std::tuple<float, float, Colour> { 0.0f, 150.0f / 260.0f, Colour (0xff2f8f5a) },
                                  { 150.0f / 260.0f, 205.0f / 260.0f, Colour (0xffe8a21a) }, { 205.0f / 260.0f, 1.0f, Colour (0xffc8180a) } })
    {
        Path arc;
        arc.addCentredArc (dc.x, dc.y, ar, ar, 0.0f, a0 + span * from, a0 + span * to, true);
        g.setColour (col);
        g.strokePath (arc, PathStrokeType (5.0f));
    }
    g.setColour (Colour (0xff3a4652));
    g.setFont (skin::monoFont (10.0f).withExtraKerningFactor (0.18f));
    g.drawText ("PUMP PSI", Rectangle<float> (dial.getX(), dial.getY() + 90.0f, dial.getWidth(), 13.0f), Justification::centred);
    g.setColour (Colour (0xff142c44));
    g.setFont (skin::monoFont (13.0f));
    g.drawText (String (roundToInt (squeeze * 60.0f)) + " PSI", Rectangle<float> (dial.getX(), dial.getY() + 104.0f, dial.getWidth(), 16.0f), Justification::centred);
    const float na = a0 + span * squeeze;
    g.setColour (Colours::black.withAlpha (0.2f));
    g.drawLine ({ dc.translated (2.0f, 2.0f), dc.getPointOnCircumference (ar - 4.0f, na).translated (2.0f, 2.0f) }, 2.0f);
    g.setColour (skin::cobalt::ink);
    g.drawLine ({ dc, dc.getPointOnCircumference (ar - 4.0f, na) }, 2.0f);
    g.setGradientFill (ColourGradient (Colour (0xff999999), dc.x - 3.0f, dc.y - 3.0f, Colour (0xff222222), dc.x + 8.0f, dc.y + 8.0f, true));
    g.fillEllipse (dc.x - 8.0f, dc.y - 8.0f, 16.0f, 16.0f);

    // the piston: pushed in as the gain goes down
    const auto well = Rectangle<float> (dial.getX() + 10.0f, dial.getBottom() + 14.0f, 128.0f, 40.0f);
    g.setColour (skin::cobalt::lcd);
    g.fillRoundedRectangle (well, 6.0f);
    g.setGradientFill (ColourGradient (Colours::black, 0, well.getY(), Colours::transparentBlack, 0, well.getY() + 6.0f, false));
    g.fillRoundedRectangle (well.withHeight (8.0f), 6.0f);
    const float rod = 16.0f + 90.0f * (1.0f - squeeze);
    ColourGradient steel (Colour (0xffe9edf1), 0, well.getY() + 6.0f, Colour (0xff5a6670), 0, well.getY() + 34.0f, false);
    steel.addColour (0.6, Colour (0xff8a96a1));
    g.setGradientFill (steel);
    g.fillRoundedRectangle (well.getX() + 8.0f, well.getY() + 6.0f, rod, 28.0f, 3.0f);
    ColourGradient head (skin::cobalt::ink, well.getX() + 8.0f + rod, 0, skin::cobalt::ink, well.getX() + 18.0f + rod, 0, false);
    head.addColour (0.5, Colour (0xffff6a55));
    g.setGradientFill (head);
    g.fillRoundedRectangle (well.getX() + 8.0f + rod, well.getY() + 2.0f, 10.0f, 36.0f, 2.0f);
}

void PumpDisplay::mouseDown (const MouseEvent& ev)
{
    const auto p = proc.readParams();
    if (p.shape != pump::Draw)
        return;

    auto pts = proc.engine.getPoints();
    int hit = -1;
    float best = 12.0f;
    for (int c = 0; c < pump::Engine::kCyclesShown; ++c)
        for (int i = 0; i < (int) pts.size(); ++i)
        {
            const float d = toScreen (pts[(size_t) i], c, p).getDistanceFrom (ev.position);
            if (d < best) { best = d; hit = i; }
        }

    if (ev.mods.isPopupMenu())
    {
        if (hit > 0 && hit < (int) pts.size() - 1)
        {
            pts.erase (pts.begin() + hit);
            proc.setPoints (pts);
        }
        return;
    }

    if (hit < 0 && (int) pts.size() < pump::kMaxPoints)
    {
        auto np = fromScreen (ev.position, p);
        np.x = jlimit (0.001f, 0.999f, np.x);
        auto it = std::upper_bound (pts.begin() + 1, pts.end() - 1, np, [] (const pump::Point& a, const pump::Point& b) { return a.x < b.x; });
        hit = (int) (pts.insert (it, np) - pts.begin());
        proc.setPoints (pts);
    }
    dragIndex = hit;
}

void PumpDisplay::mouseDrag (const MouseEvent& ev)
{
    if (dragIndex < 0)
        return;
    const auto p = proc.readParams();
    auto pts = proc.engine.getPoints();
    if (dragIndex >= (int) pts.size())
        return;

    auto np = fromScreen (ev.position, p);
    const int last = (int) pts.size() - 1;
    if (dragIndex == 0)         np.x = 0.0f;
    else if (dragIndex == last) np.x = 1.0f;
    else np.x = jlimit (pts[(size_t) dragIndex - 1].x + 0.001f, pts[(size_t) dragIndex + 1].x - 0.001f, np.x);
    pts[(size_t) dragIndex] = np;
    proc.setPoints (pts);
    repaint();
}

//==============================================================================
PitaPumpEditor::PitaPumpEditor (PitaPumpProcessor& p)
    : AudioProcessorEditor (&p), proc (p), display (p),
      inMeter (p.engine.uiIn, false), grMeter (p.engine.uiGain, true), outMeter (p.engine.uiOut, false)
{
    setLookAndFeel (&lnf);
#if SHAK_HAS_LOGO
    logo = ImageCache::getFromMemory (BinaryData::skazi_logo_png, BinaryData::skazi_logo_pngSize);
#endif

    addAndMakeVisible (display);
    for (int i = 0; i < pump::NumShapes; ++i)
        addAndMakeVisible (*shapeButtons.emplace_back (std::make_unique<CurveButton> (proc, i)));

    for (auto* b : { &undoBtn, &redoBtn, &aBtn, &bBtn, &prevBtn, &nextBtn, &randomBtn, &syncBtn, &midiBtn, &audioBtn, &autoBtn })
        addAndMakeVisible (b);
    undoBtn.onClick = [this] { proc.undo.undo(); };
    redoBtn.onClick = [this] { proc.undo.redo(); };
    aBtn.onClick    = [this] { proc.switchAB (false); };
    bBtn.onClick    = [this] { proc.switchAB (true); };
    prevBtn.onClick = [this] { proc.loadPreset (proc.getCurrentPreset() - 1); };
    nextBtn.onClick = [this] { proc.loadPreset (proc.getCurrentPreset() + 1); };
    randomBtn.onClick = [this] { proc.randomizeAll(); };
    randomBtn.setToggleState (true, dontSendNotification); // always drawn lit red
    for (auto* b : { &syncBtn, &midiBtn, &audioBtn, &autoBtn }) b->getProperties().set ("lamp", true);
    lnf.setColour (ComboBox::textColourId, skin::cobalt::lcdText);
    lnf.setColour (ComboBox::backgroundColourId, skin::cobalt::lcd);
    randomBtn.setTooltip ("Random pump: shape, rate, depth and feel (always on the grid)");
    syncBtn.onClick  = [this] { setChoice ("trigger", pump::Sync); };
    midiBtn.onClick  = [this] { setChoice ("trigger", pump::Midi); };
    audioBtn.onClick = [this] { setChoice ("trigger", pump::Audio); };
    syncBtn.setTooltip ("Pump in time with the song");
    midiBtn.setTooltip ("Restart the curve on every MIDI note");
    audioBtn.setTooltip ("Restart the curve on every hit of the sidechain input (route your kick to it)");
    autoBtn.setClickingTogglesState (true);
    autoBtn.setTooltip ("Boost a quiet signal automatically before it pumps (up to +24 dB)");
    autoAtt = std::make_unique<ButtonAtt> (proc.apvts, "auto", autoBtn);

    const auto& list = presets::all();
    for (auto& cat : presets::categories())
    {
        PopupMenu sub;
        for (size_t i = 0; i < list.size(); ++i)
            if (list[i].category == cat)
                sub.addItem ((int) i + 1, list[i].name);
        presetBox.getRootMenu()->addSubMenu (cat + "  (" + String (sub.getNumItems()) + ")", sub);
    }
    presetBox.setText (proc.getPresetLabel(), dontSendNotification);
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedId() > 0)
            proc.loadPreset (presetBox.getSelectedId() - 1);
    };
    addAndMakeVisible (presetBox);

    setupCombo (rateBox, "rate", rateAtt);
    setupCombo (snapBox, "snap", snapAtt);

    phase   = &addKnob ("phase", "PHASE", Colour (0xffe9edf1), "deg", 44);
    swing   = &addKnob ("swing", "SWING", Colour (0xffe9edf1), "%", 44);
    thresh  = &addKnob ("thresh", "THRESH", Colour (0xffe9edf1), "dB", 44);
    depth   = &addKnob ("depth", "DEPTH", Colour (0xffff4a3a), "%", 100);
    curve   = &addKnob ("curve", "CURVE", Colour (0xffff4a3a), "%", 48);
    attack  = &addKnob ("attack", "ATTACK", Colour (0xffff4a3a), "ms", 48);
    release = &addKnob ("release", "RELEASE", Colour (0xffff4a3a), "%", 48);
    smooth  = &addKnob ("smooth", "SMOOTH", Colour (0xffff4a3a), "ms", 48);
    pregain = &addKnob ("pregain", "PRE GAIN", Colour (0xff22e3a5), "dB", 96);
    mix     = &addKnob ("mix", "MIX", Colour (0xffe9edf1), "%", 50);
    gain    = &addKnob ("gain", "GAIN", Colour (0xffe9edf1), "dB", 50);

    addAndMakeVisible (inMeter);
    addAndMakeVisible (grMeter);
    addAndMakeVisible (outMeter);

    addMouseListener (this, true);
    setSize (kWidth, kHeight);
    startTimerHz (30);
}

PitaPumpEditor::~PitaPumpEditor()
{
    removeMouseListener (this);
    setLookAndFeel (nullptr);
}

Knob& PitaPumpEditor::addKnob (const String& id, const String& name, Colour c, const String& suffix, int size)
{
    auto& k = knobs.emplace_back (std::make_unique<Knob> (proc.apvts, id, name, c, suffix, size));
    addAndMakeVisible (*k);
    return *k;
}

void PitaPumpEditor::setupCombo (ComboBox& box, const String& paramId, std::unique_ptr<ComboAtt>& att)
{
    if (auto* c = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (paramId)))
        box.addItemList (c->choices, 1);
    addAndMakeVisible (box);
    att = std::make_unique<ComboAtt> (proc.apvts, paramId, box);
}

void PitaPumpEditor::setChoice (const String& id, int index)
{
    if (auto* prm = proc.apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) index));
}

void PitaPumpEditor::mouseDown (const MouseEvent&)
{
    proc.undo.beginNewTransaction();
}

void PitaPumpEditor::drawPanel (Graphics& g, Rectangle<int> r, const String& title)
{
    g.setColour (skin::cobalt::white);
    g.setFont (skin::titleFont (21.0f).withExtraKerningFactor (0.14f));
    g.drawText (title, r.getX() + 12, r.getY() + 6, 200, 22, Justification::left);
}

void PitaPumpEditor::paint (Graphics& g)
{
    g.drawImageAt (faceplate, 0, 0);
    g.setColour (Colour (0xff3a2a10));
    g.fillRoundedRectangle (36.0f, 8.0f, 158.0f, 54.0f, 9.0f);
    g.setColour (Colour (0xffd9b26a));
    g.fillRoundedRectangle (37.0f, 9.0f, 156.0f, 52.0f, 8.0f);
    skin::drawLogoBadge (g, { 40.0f, 12.0f, 150.0f, 46.0f }, logo);

    const auto tf = skin::titleFontForCap (29.0f);
    const float pitaW = GlyphArrangement::getStringWidth (tf, "PITA");
    for (auto [text, x, ink] : { std::tuple<const char*, float, Colour> { "PITA", 204.0f, skin::cobalt::white }, { "PUMP", 204.0f + pitaW, skin::cobalt::red } })
    {
        GlyphArrangement ga;
        ga.addLineOfText (tf, text, x, 38.0f);
        g.setColour (Colours::black.withAlpha (0.45f));
        ga.draw (g, AffineTransform::translation (0.0f, 1.5f));
        g.setColour (ink);
        ga.draw (g);
    }
    g.setColour (skin::cobalt::sub);
    g.setFont (skin::font (10.5f).withExtraKerningFactor (0.14f));
    g.drawText (String::fromUTF8 ("SIDECHAIN LFO TOOL  \xc2\xb7  BY ASHER SWISSA"), 205, 44, 330, 14, Justification::left);

    drawPanel (g, triggerArea, "TRIGGER");
    drawPanel (g, shapeArea, "SHAPE");
    drawPanel (g, preampArea, "PRE-AMP");
    drawPanel (g, outputArea, "OUTPUT");

    g.setFont (skin::font (10.0f).withExtraKerningFactor (0.12f));
    g.setColour (skin::cobalt::caption);
    g.drawText ("RATE", rateBox.getBounds().translated (0, -14).withHeight (12), Justification::left);
    g.drawText ("GRID", snapBox.getBounds().translated (0, -14).withHeight (12), Justification::left);
    for (auto [m, label] : { std::pair<Meter*, const char*> { &inMeter, "IN" }, { &grMeter, "GR" }, { &outMeter, "OUT" } })
        g.drawText (label, m->getX() - 10, m->getBottom() + 3, m->getWidth() + 20, 12, Justification::centred);

    g.setColour (skin::cobalt::sub);
    g.setFont (skin::font (10.0f).withExtraKerningFactor (0.14f));
    g.drawText (String::fromUTF8 ("PITA PUMP v1.0  \xc2\xb7  VST3 / AU  \xc2\xb7  MAC & PC"), 40, 594, 400, 18, Justification::centredLeft);
    g.drawText ("SKAZI", 760, 594, 200, 18, Justification::centredRight);

    Random r (11);
    for (auto pt : { Point<float> (17, 17), Point<float> ((float) kWidth - 17, 17),
                     Point<float> (17, (float) kHeight - 17), Point<float> ((float) kWidth - 17, (float) kHeight - 17) })
        skin::drawScrew (g, pt, 7.5f, r.nextFloat() * MathConstants<float>::pi);
}

void PitaPumpEditor::resized()
{

    undoBtn.setBounds (400, 22, 48, 26);
    redoBtn.setBounds (452, 22, 48, 26);
    aBtn.setBounds (506, 22, 28, 26);
    bBtn.setBounds (536, 22, 28, 26);
    prevBtn.setBounds (572, 22, 22, 26);
    presetBox.setBounds (596, 22, 240, 26);
    nextBtn.setBounds (838, 22, 22, 26);
    randomBtn.setBounds (866, 22, 100, 26);

    display.setBounds (20, 70, 960, 236);

    const float bw = (960.0f - 9 * 5.0f) / pump::NumShapes;
    for (int i = 0; i < pump::NumShapes; ++i)
        shapeButtons[(size_t) i]->setBounds (20 + (int) (i * (bw + 5.0f)), 314, (int) bw, 48);

    triggerArea = { 20, 372, 250, 190 };
    shapeArea   = { 280, 372, 290, 190 };
    preampArea  = { 580, 372, 190, 190 };
    outputArea  = { 780, 372, 200, 190 };

    auto tx = triggerArea.getX(), ty = triggerArea.getY();
    syncBtn.setBounds (tx + 86, ty + 8, 48, 22);
    midiBtn.setBounds (tx + 138, ty + 8, 44, 22);
    audioBtn.setBounds (tx + 186, ty + 8, 54, 22);
    rateBox.setBounds (tx + 12, ty + 56, 82, 24);
    snapBox.setBounds (tx + 12, ty + 112, 82, 24);
    phase->setBounds (tx + 104, ty + 36, 66, 76);
    swing->setBounds (tx + 176, ty + 36, 66, 76);
    thresh->setBounds (tx + 104, ty + 110, 66, 76);

    auto sx = shapeArea.getX(), sy = shapeArea.getY();
    depth->setBounds (sx + 8, sy + 38, 118, 130);
    curve->setBounds (sx + 132, sy + 30, 74, 78);
    attack->setBounds (sx + 208, sy + 30, 74, 78);
    release->setBounds (sx + 132, sy + 108, 74, 78);
    smooth->setBounds (sx + 208, sy + 108, 74, 78);

    auto px = preampArea.getX(), py = preampArea.getY();
    autoBtn.setBounds (px + 86, py + 8, 52, 22);
    pregain->setBounds (px + 8, py + 40, 120, 126);
    inMeter.setBounds (px + 150, py + 44, 14, 112);

    auto ox = outputArea.getX(), oy = outputArea.getY();
    mix->setBounds (ox + 4, oy + 48, 66, 80);
    gain->setBounds (ox + 70, oy + 48, 66, 80);
    grMeter.setBounds (ox + 148, oy + 44, 14, 112);
    outMeter.setBounds (ox + 172, oy + 44, 14, 112);
    renderFaceplate();
}

void PitaPumpEditor::renderFaceplate()
{
    // cobalt hammertone with navy panels baked in
    const int w = getWidth(), h = getHeight();
    faceplate = Image (Image::ARGB, w, h, true);
    Graphics g (faceplate);
    g.setColour (skin::cobalt::face);
    g.fillRect (0, 0, w, h);
    Random rnd (4242);
    for (int i = 0; i < w * h / 40; ++i)
    {
        const float d = 5.0f + rnd.nextFloat() * 10.0f, x = rnd.nextFloat() * (float) w, y = rnd.nextFloat() * (float) h;
        g.setColour (Colours::black.withAlpha (0.06f + rnd.nextFloat() * 0.05f));
        g.fillEllipse (x - d * 0.5f + 0.8f, y - d * 0.5f + 0.8f, d, d);
        g.setColour (Colours::white.withAlpha (0.04f + rnd.nextFloat() * 0.04f));
        g.fillEllipse (x - d * 0.5f - 0.6f, y - d * 0.5f - 0.6f, d * 0.8f, d * 0.8f);
    }
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.1f), 0, 0, Colours::transparentWhite, 0, h * 0.35f, false));
    g.fillRect (0, 0, w, h);
    g.setGradientFill (ColourGradient (Colours::transparentBlack, 0, h * 0.6f, Colours::black.withAlpha (0.25f), 0, (float) h, false));
    g.fillRect (0, 0, w, h);
    g.setColour (Colour (0xff142c44));
    g.drawRect (0, 0, w, h, 2);
    g.setColour (Colours::white.withAlpha (0.15f));
    g.drawHorizontalLine (2, 2.0f, (float) w - 2.0f);

    for (auto r : { triggerArea, shapeArea, preampArea, outputArea })
    {
        const auto f = r.toFloat();
        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (f.translated (0, 4.0f), 9.0f);
        g.setGradientFill (ColourGradient (skin::cobalt::panelTop, 0, f.getY(), skin::cobalt::panelBottom, 0, f.getBottom(), false));
        g.fillRoundedRectangle (f, 8.0f);
        g.setColour (Colours::white.withAlpha (0.1f));
        g.drawHorizontalLine (r.getY() + 2, f.getX() + 6, f.getRight() - 6);
        g.setColour (skin::cobalt::panelEdge);
        g.drawRoundedRectangle (f.reduced (0.5f), 8.0f, 1.0f);
    }
    const auto d = display.getBounds().toFloat();
    g.setColour (Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (d.translated (0, 6.0f).expanded (3.0f), 11.0f);
    g.setColour (skin::cobalt::keyEdge);
    g.fillRoundedRectangle (d.expanded (3.0f), 11.0f);
}

void PitaPumpEditor::timerCallback()
{
    display.repaint();
    inMeter.update();
    grMeter.update();
    outMeter.update();

    const int shape = (int) proc.apvts.getRawParameterValue ("shape")->load();
    for (int i = 0; i < (int) shapeButtons.size(); ++i)
        shapeButtons[(size_t) i]->setSelected (i == shape);

    const int trig = (int) proc.apvts.getRawParameterValue ("trigger")->load();
    syncBtn.setToggleState (trig == pump::Sync, dontSendNotification);
    midiBtn.setToggleState (trig == pump::Midi, dontSendNotification);
    audioBtn.setToggleState (trig == pump::Audio, dontSendNotification);
    phase->setAlpha (trig == pump::Sync ? 1.0f : 0.4f);
    swing->setAlpha (trig == pump::Sync ? 1.0f : 0.4f);
    thresh->setAlpha (trig == pump::Audio ? 1.0f : 0.4f);

    if (presetBox.getText() != proc.getPresetLabel() && ! presetBox.isPopupActive())
        presetBox.setText (proc.getPresetLabel(), dontSendNotification);
    aBtn.setToggleState (! proc.isOnB(), dontSendNotification);
    bBtn.setToggleState (proc.isOnB(), dontSendNotification);
}
