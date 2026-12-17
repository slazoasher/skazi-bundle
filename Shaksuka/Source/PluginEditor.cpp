#include "PluginEditor.h"
#include "Presets.h"

#if SHAK_HAS_LOGO
 #include "BinaryData.h"
#endif

using namespace juce;

namespace
{
    constexpr int kWidth = 1000, kHeight = 720;

    using skin::engrave;

    void unpack (uint32_t v, bool& active, bool& cont, int& source, uint32_t& mask, int& len)
    {
        active = (v & 1u) != 0;
        cont   = (v & 2u) != 0;
        source = (int) ((v >> 2) & 15u) - 1;
        mask   = (v >> 6) & 31u;
        len    = (int) ((v >> 11) & 31u);
    }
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
    value.setColour (Label::textColourId, skin::tomato::yolk);
    value.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (value);

    auto update = [this]
    {
        const double v = slider.getValue();
        const String num = suffix == "dB" ? String (v, 1) : String (roundToInt (v));
        value.setText (num + (suffix.isEmpty() ? "" : " " + suffix), dontSendNotification);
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
    g.setColour (nameColour);
    g.setFont (skin::font (10.0f).withExtraKerningFactor (0.12f));
    g.drawText (name, 0, knobSize, getWidth(), 14, Justification::centred);
}

//==============================================================================
FxCell::FxCell (AudioProcessorValueTreeState& state, int fxIndex)
    : fx (fxIndex),
      knob (state, ShaksukaProcessor::weightId (fxIndex), chop::fxName (fxIndex), skin::fxColour (fxIndex), "%", 58)
{
    knob.nameColour = skin::tomato::label;
    toggle.setColour (ToggleButton::tickColourId, skin::fxColour (fx));
    addAndMakeVisible (toggle);
    addAndMakeVisible (knob);
    toggleAtt = std::make_unique<ButtonAtt> (state, ShaksukaProcessor::enableId (fx), toggle);
}

void FxCell::resized()
{
    const int top = (getHeight() - (24 + 58 + 30)) / 2;
    toggle.setBounds (getWidth() / 2 - 18, top, 36, 16);
    knob.setBounds (0, top + 24, getWidth(), 58 + 30);
}

void FxCell::paint (Graphics& g)
{
    // the effect playing right now gets a lit frame
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    if (hot)
    {
        g.setColour (Colour (0xff2a1a12));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (skin::tomato::yolk.withAlpha (0.25f));
        g.drawRoundedRectangle (r.reduced (1.0f), 5.0f, 5.0f);
        g.setColour (skin::tomato::yolk);
        g.drawRoundedRectangle (r.reduced (1.0f), 5.0f, 2.0f);
    }
}

//==============================================================================
void WaveView::paint (Graphics& g)
{
    auto& e = proc.engine;
    const auto b = getLocalBounds().toFloat();
    Path clip; clip.addRoundedRectangle (b, 8.0f);
    g.saveState();
    g.reduceClipRegion (clip);
    g.fillAll (Colour (0xff0b0a0a));

    const int n = jlimit (1, chop::kMaxSteps, e.uiNumSteps.load());
    bool active, cont; int src, len; uint32_t mask;
    std::vector<Colour> cols ((size_t) n, Colours::transparentBlack);
    std::vector<bool> starts ((size_t) n, true);
    std::vector<String> labels ((size_t) n);
    Colour run = Colours::transparentBlack;
    for (int i = 0; i < n; ++i)
    {
        unpack (e.uiPattern[(size_t) i].load(), active, cont, src, mask, len);
        if (cont) { cols[(size_t) i] = run; starts[(size_t) i] = false; continue; }
        run = ! active ? Colours::transparentBlack : (src >= 0 ? skin::fxColour (src) : Colour (0xff8b8b92));
        cols[(size_t) i] = run;
        if (active)
            labels[(size_t) i] = src >= 0 ? chop::fxShortName (src)
                                          : chop::fxShortName (chop::kNumSources + (int) std::log2 ((float) (mask & (~mask + 1))));
    }

    // info line
    auto& s = proc.apvts;
    const bool free = s.getRawParameterValue ("free")->load() > 0.5f;
    static const char* grooves[] = { "STRAIGHT", "SWING", "SHUFFLE", "DRUNK", "PUSH" };
    const int groove = (int) s.getRawParameterValue ("groove")->load();
    const String dot = String::fromUTF8 (" \xc2\xb7 ");
    String info = "OUTPUT" + dot + (free ? "FREE " + String (roundToInt (s.getRawParameterValue ("freems")->load())) + " MS"
                                         : "SYNC " + chop::gridNames()[(int) s.getRawParameterValue ("grid")->load()]);
    info << dot << grooves[groove];
    if (groove == chop::Swing || groove == chop::Drunk || groove == chop::Push)
        info << " " << roundToInt (s.getRawParameterValue ("swing")->load()) << "%";
    info << dot << String (e.uiBpm.load(), 1) << " BPM" << dot << "CHAOS " << roundToInt (s.getRawParameterValue ("chaos")->load()) << "%"
         << dot << "STACK " << roundToInt (s.getRawParameterValue ("stack")->load()) << " FX";
    g.setFont (skin::monoFont (11.0f).withExtraKerningFactor (0.12f));
    g.setColour (skin::tomato::yolk);
    g.drawText (info, 10, 6, (int) b.getWidth() - 20, 16, Justification::left);

    // the split-flap board
    const int cur = e.uiStep.load();
    const auto board = Rectangle<float> (10.0f, 30.0f, b.getWidth() - 20.0f, 58.0f);
    const float cw = board.getWidth() / (float) n, gap = cw > 10.0f ? 4.0f : 1.0f;
    const double nowMs = Time::getMillisecondCounterHiRes();
    for (int i = 0; i < n; ++i)
    {
        const auto tile = Rectangle<float> (board.getX() + (float) i * cw, board.getY(), cw - gap, board.getHeight());
        const auto half = tile.getHeight() * 0.5f;
        g.setColour (Colours::black);
        g.fillRoundedRectangle (tile.translated (0, 2.0f), 4.0f);
        ColourGradient body (Colour (0xff262321), 0, tile.getY(), Colour (0xff262321), 0, tile.getBottom(), false);
        body.addColour (0.49, Colour (0xff1a1817));
        body.addColour (0.51, Colour (0xff1c1a19));
        g.setGradientFill (body);
        g.fillRoundedRectangle (tile, 4.0f);
        g.setColour (skin::tomato::panelEdge);
        g.drawRoundedRectangle (tile, 4.0f, 1.0f);

        // a new label turns the top flap over
        const String& lab = labels[(size_t) i];
        if (lab != shownLabel[(size_t) i]) { shownLabel[(size_t) i] = lab; flipStart[(size_t) i] = nowMs; }
        const float t = (float) jlimit (0.0, 1.0, (nowMs - flipStart[(size_t) i]) / 180.0);

        const auto c = cols[(size_t) i];
        if (lab.isNotEmpty() && starts[(size_t) i] && tile.getWidth() >= 22.0f)
        {
            const float fs = jlimit (9.0f, 17.0f, tile.getWidth() * 0.32f);
            g.setFont (skin::monoFont (fs).boldened());
            g.setColour (c.withAlpha (0.35f));
            g.drawText (lab, tile.translated (0, 0.5f).expanded (1.0f), Justification::centred);
            g.setColour (c);
            g.drawText (lab, tile, Justification::centred);
        }
        if (t < 1.0f)
        {
            // the flap folds down over the hinge
            const float k = std::cos (t * MathConstants<float>::pi);             // 1 -> -1
            const auto flap = k > 0.0f ? Rectangle<float> (tile.getX(), tile.getY() + half * (1.0f - k), tile.getWidth(), half * k)
                                       : Rectangle<float> (tile.getX(), tile.getY() + half, tile.getWidth(), half * -k);
            g.setGradientFill (ColourGradient (Colour (0xff2e2a28), 0, flap.getY(), Colour (0xff1d1b1a), 0, flap.getBottom(), false));
            g.fillRect (flap);
        }
        g.setColour (Colour (0xff050404));
        g.fillRect (tile.getX(), tile.getY() + half - 1.0f, tile.getWidth(), 2.0f);

        // under each tile: the effect's colour; the playing step in yellow
        const auto bar = Colour (i == cur ? skin::tomato::yolk : c.isTransparent() ? Colour (0xff2a2624) : c.withAlpha (0.55f));
        const auto barR = Rectangle<float> (tile.getX() + 2.0f, tile.getBottom() - 6.0f, tile.getWidth() - 4.0f, 4.0f);
        if (i == cur || ! c.isTransparent())
        {
            g.setColour (bar.withAlpha (0.35f));
            g.fillRoundedRectangle (barR.expanded (2.0f), 3.0f);
        }
        g.setColour (bar);
        g.fillRoundedRectangle (barR, 2.0f);
    }

    // the chopped output: a trace, the slice that plays now in its effect's colour
    const auto wr = Rectangle<float> (10.0f, 96.0f, b.getWidth() - 20.0f, b.getHeight() - 106.0f);
    const float stepW = wr.getWidth() / (float) n;
    const float mid = wr.getCentreY();
    const int w = (int) wr.getWidth();
    const int hotStep = jlimit (0, n - 1, cur);
    int hotFrom = hotStep, hotTo = hotStep;
    while (hotFrom > 0 && ! starts[(size_t) hotFrom]) --hotFrom;
    while (hotTo + 1 < n && ! starts[(size_t) hotTo + 1]) ++hotTo;
    const auto hotCol = cols[(size_t) hotStep].isTransparent() ? skin::tomato::cream : cols[(size_t) hotStep];
    Path trace, hot;
    bool hotStarted = false;
    for (int x = 0; x <= w; x += 2)
    {
        const int slot = jmin (chop::Engine::kDisplaySlots - 1, (int) ((float) x / (float) w * chop::Engine::kDisplaySlots));
        const float a = jmin (1.0f, e.uiPeaks[(size_t) slot].load()) * wr.getHeight() * 0.45f;
        const Point<float> p (wr.getX() + (float) x, mid + ((x / 2) % 2 == 0 ? -a : a));
        if (x == 0) trace.startNewSubPath (p); else trace.lineTo (p);
        const int step = (int) ((float) x / stepW);
        if (step >= hotFrom && step <= hotTo)
        {
            if (! hotStarted) { hot.startNewSubPath (p); hotStarted = true; } else hot.lineTo (p);
        }
    }
    g.setColour (skin::tomato::cream.withAlpha (0.55f));
    g.strokePath (trace, PathStrokeType (1.0f));
    g.setColour (hotCol.withAlpha (0.3f));
    g.strokePath (hot, PathStrokeType (5.0f));
    g.setColour (hotCol);
    g.strokePath (hot, PathStrokeType (1.6f));

    const float px = wr.getX() + e.uiPhase.load() * wr.getWidth();
    g.setColour (skin::tomato::yolk.withAlpha (0.3f));
    g.fillRect (px - 4.0f, wr.getY(), 8.0f, wr.getHeight());
    g.setColour (skin::tomato::yolk);
    g.fillRect (px - 1.0f, wr.getY(), 2.0f, wr.getHeight());
    g.restoreState();
}

//==============================================================================
ShaksukaEditor::ShaksukaEditor (ShaksukaProcessor& p)
    : AudioProcessorEditor (&p), proc (p), wave (p)
{
    setLookAndFeel (&lnf);

#if SHAK_HAS_LOGO
    logo = ImageCache::getFromMemory (BinaryData::skazi_logo_png, BinaryData::skazi_logo_pngSize);
#endif

    addAndMakeVisible (wave);

    for (auto* b : { &undoBtn, &redoBtn, &aBtn, &bBtn, &diceBtn, &syncBtn, &freeBtn, &prevBtn, &nextBtn, &randomBtn })
        addAndMakeVisible (b);
    undoBtn.onClick = [this] { proc.undo.undo(); };
    redoBtn.onClick = [this] { proc.undo.redo(); };
    aBtn.onClick    = [this] { proc.switchAB (false); };
    bBtn.onClick    = [this] { proc.switchAB (true); };
    diceBtn.onClick = [this] { proc.randomizeSeed(); };
    prevBtn.onClick = [this] { proc.loadPreset (proc.getCurrentPreset() - 1); };
    nextBtn.onClick = [this] { proc.loadPreset (proc.getCurrentPreset() + 1); };
    randomBtn.onClick = [this] { proc.randomizeAll(); };
    diceBtn.setTooltip ("New random pattern, same settings");
    randomBtn.setTooltip ("Random everything: grid, groove, chaos and effects (always on the grid)");
    randomBtn.setToggleState (true, dontSendNotification); // always drawn lit red
    for (auto* b : { &aBtn, &bBtn }) b->setColour (TextButton::buttonOnColourId, Colour (0xffffd21a));
    for (auto* b : { &undoBtn, &redoBtn, &syncBtn, &freeBtn }) b->getProperties().set ("lamp", true);
    lnf.setColour (ComboBox::backgroundColourId, skin::tomato::lcd);
    lnf.setColour (ComboBox::outlineColourId, skin::tomato::panelEdge);
    lnf.setColour (ComboBox::textColourId, skin::tomato::yolk);

    auto setFree = [this] (bool f)
    {
        if (auto* prm = proc.apvts.getParameter ("free"))
            prm->setValueNotifyingHost (f ? 1.0f : 0.0f);
    };
    syncBtn.onClick = [setFree] { setFree (false); };
    freeBtn.onClick = [setFree] { setFree (true); };

    // one submenu per category; item IDs are preset index + 1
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

    setupCombo (gridBox, "grid", gridAtt);
    setupCombo (barsBox, "bars", barsAtt);
    setupCombo (grooveBox, "groove", grooveAtt);

    seed.setSliderStyle (Slider::LinearBar);
    seed.setColour (Slider::trackColourId, skin::red.withAlpha (0.35f));
    seed.setColour (Slider::backgroundColourId, Colour (0xff0f0f10));
    seed.setColour (Slider::textBoxTextColourId, skin::tomato::cream);
    seedAtt = std::make_unique<SliderAtt> (proc.apvts, "seed", seed);
    seed.textFromValueFunction = [] (double v) { return "#" + String ((int) v).paddedLeft ('0', 4); };
    seed.setTooltip ("Pattern seed: drag to pick a pattern");
    seed.updateText();
    addAndMakeVisible (seed);

    freeMs   = &addKnob ("freems", "FREE MS", skin::red, "ms");
    lenVar   = &addKnob ("lenvar", "LENGTH VAR", skin::red, "%");
    swing    = &addKnob ("swing", "SWING", skin::tomato::cream, "%");
    humanize = &addKnob ("humanize", "HUMANIZE", skin::tomato::cream, "%");
    chaos    = &addKnob ("chaos", "CHAOS", skin::red2, "%", 110);
    stack    = &addKnob ("stack", "STACK", skin::red2, "FX");
    evolve   = &addKnob ("evolve", "EVOLVE", skin::red2, "%");
    mix      = &addKnob ("mix", "MIX", skin::tomato::cream, "%");
    gain     = &addKnob ("gain", "GAIN", skin::tomato::cream, "dB");

    for (int i = 0; i < chop::NumFx; ++i)
        addAndMakeVisible (*fxCells.emplace_back (std::make_unique<FxCell> (proc.apvts, i)));

    addMouseListener (this, true);
    setSize (kWidth, kHeight);
    startTimerHz (30);
}

ShaksukaEditor::~ShaksukaEditor()
{
    removeMouseListener (this);
    setLookAndFeel (nullptr);
}

Knob& ShaksukaEditor::addKnob (const String& id, const String& name, Colour c, const String& suffix, int size)
{
    auto& k = knobs.emplace_back (std::make_unique<Knob> (proc.apvts, id, name, c, suffix, size));
    addAndMakeVisible (*k);
    return *k;
}

void ShaksukaEditor::setupCombo (ComboBox& box, const String& paramId, std::unique_ptr<ComboAtt>& att)
{
    if (auto* c = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (paramId)))
        box.addItemList (c->choices, 1);
    addAndMakeVisible (box);
    att = std::make_unique<ComboAtt> (proc.apvts, paramId, box);
}

void ShaksukaEditor::mouseDown (const MouseEvent&)
{
    proc.undo.beginNewTransaction();
}

//==============================================================================
void ShaksukaEditor::renderFaceplate()
{
    // tomato-red enamel with a fine flake and a soft shine in the top left
    const int w = getWidth(), h = getHeight();
    faceplate = Image (Image::ARGB, w, h, true);
    Graphics g (faceplate);
    g.setColour (skin::tomato::face);
    g.fillRect (0, 0, w, h);
    Random rnd (1985);
    for (int i = 0; i < w * h / 14; ++i)
    {
        g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.03f + rnd.nextFloat() * 0.05f));
        g.fillRect (rnd.nextFloat() * w, rnd.nextFloat() * h, 1.0f, 1.0f);
    }
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.16f), 0, 0, Colours::transparentWhite, 0, h * 0.3f, false));
    g.fillRect (0, 0, w, h);
    g.setGradientFill (ColourGradient (Colours::transparentBlack, 0, h * 0.6f, Colours::black.withAlpha (0.28f), 0, (float) h, false));
    g.fillRect (0, 0, w, h);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.14f), w * 0.3f, 0, Colours::transparentWhite, w * 0.3f + w * 0.45f, 0, true));
    g.fillRect (0, 0, w, h);
    g.setColour (Colour (0xff5a100b));
    g.drawRect (0, 0, w, h, 2);
    g.setColour (Colours::white.withAlpha (0.25f));
    g.drawHorizontalLine (2, 2.0f, (float) w - 2.0f);

    // charcoal panels, baked in
    for (auto r : { slicingArea, grooveArea, chaosArea, outputArea, rackArea })
    {
        const auto f = r.toFloat();
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (f.translated (0, 4.0f), 9.0f);
        g.setGradientFill (ColourGradient (skin::tomato::panelTop, 0, f.getY(), skin::tomato::panelBottom, 0, f.getBottom(), false));
        g.fillRoundedRectangle (f, 8.0f);
        g.setColour (Colours::white.withAlpha (0.07f));
        g.drawHorizontalLine (r.getY() + 2, f.getX() + 6, f.getRight() - 6);
        g.setColour (skin::tomato::panelEdge);
        g.drawRoundedRectangle (f.reduced (0.5f), 8.0f, 1.0f);
    }
    // the board's bezel
    const auto wb = wave.getBounds().toFloat();
    g.setColour (Colour (0xff6e1810));
    g.fillRoundedRectangle (wb.expanded (5.0f), 12.0f);
    g.setColour (Colour (0xff2a2624));
    g.fillRoundedRectangle (wb.expanded (4.0f), 11.0f);
}

void ShaksukaEditor::drawLogo (Graphics& g, Rectangle<float> r)
{
    g.setColour (Colour (0xff3a0a06));
    g.fillRoundedRectangle (r.expanded (4.0f), 9.0f);
    g.setColour (Colour (0xfff4efe6));
    g.fillRoundedRectangle (r.expanded (3.0f), 8.0f);
    skin::drawLogoBadge (g, r, logo);
}

void ShaksukaEditor::drawPanel (Graphics& g, Rectangle<int> r, const String& title)
{
    g.setColour (skin::tomato::cream);
    g.setFont (skin::titleFont (21.0f).withExtraKerningFactor (0.14f));
    g.drawText (title, r.getX() + 12, r.getY() + 6, 200, 22, Justification::left);
}

void ShaksukaEditor::paint (Graphics& g)
{
    g.drawImageAt (faceplate, 0, 0);

    drawLogo (g, { 40.0f, 12.0f, 150.0f, 46.0f });

    const auto tf = skin::titleFontForCap (29.0f);
    const float shakW = GlyphArrangement::getStringWidth (tf, "SHAK");
    for (auto [text, x, ink] : { std::tuple<const char*, float, Colour> { "SHAK", 204.0f, skin::tomato::cream }, { "SUKA", 204.0f + shakW, skin::tomato::yolk } })
    {
        GlyphArrangement ga;
        ga.addLineOfText (tf, text, x, 38.0f);
        g.setColour (Colours::black.withAlpha (0.45f));
        ga.draw (g, AffineTransform::translation (0.0f, 1.5f));
        g.setColour (ink);
        ga.draw (g);
    }
    g.setColour (skin::tomato::blush);
    g.setFont (skin::font (10.5f).withExtraKerningFactor (0.14f));
    g.drawText ("BY ASHER SWISSA", 205, 44, 220, 14, Justification::left);

    drawPanel (g, slicingArea, "SLICING");
    drawPanel (g, grooveArea, "GROOVE");
    drawPanel (g, chaosArea, "CHAOS");
    drawPanel (g, outputArea, "OUTPUT");

    g.setFont (skin::font (10.0f).withExtraKerningFactor (0.12f));
    g.setColour (skin::tomato::caption);
    g.drawText ("GRID", gridBox.getBounds().translated (0, -14).withHeight (12), Justification::left);
    g.drawText ("BARS", barsBox.getBounds().translated (0, -14).withHeight (12), Justification::left);
    g.drawText ("TYPE", grooveBox.getBounds().translated (0, -14).withHeight (12), Justification::left);

    g.setFont (skin::font (10.0f).withExtraKerningFactor (0.14f));
    g.setColour (skin::tomato::blush);
    g.drawText (String::fromUTF8 ("SHAKSUKA v1.0  \xc2\xb7  VST3 / AU  \xc2\xb7  MAC & PC"), 40, 694, 400, 18, Justification::centredLeft);
    g.drawText ("SKAZI", 760, 694, 200, 18, Justification::centredRight);

    Random r (7);
    for (auto pt : { Point<float> (17, 17), Point<float> ((float) kWidth - 17, 17),
                     Point<float> (17, (float) kHeight - 17), Point<float> ((float) kWidth - 17, (float) kHeight - 17) })
        skin::drawScrew (g, pt, 7.5f, r.nextFloat() * MathConstants<float>::pi);
}

void ShaksukaEditor::resized()
{

    // header
    undoBtn.setBounds (372, 22, 48, 26);
    redoBtn.setBounds (424, 22, 48, 26);
    aBtn.setBounds (478, 22, 28, 26);
    bBtn.setBounds (508, 22, 28, 26);
    prevBtn.setBounds (544, 22, 22, 26);
    presetBox.setBounds (568, 22, 178, 26);
    nextBtn.setBounds (748, 22, 22, 26);
    randomBtn.setBounds (776, 22, 72, 26);
    diceBtn.setBounds (852, 22, 46, 26);
    seed.setBounds (902, 22, 64, 26);

    wave.setBounds (20, 70, 960, 232);

    slicingArea = { 20, 312, 264, 188 };
    grooveArea  = { 294, 312, 211, 188 };
    chaosArea   = { 515, 312, 285, 188 };
    outputArea  = { 810, 312, 170, 188 };
    rackArea    = { 20, 510, 960, 178 };

    auto sx = slicingArea.getX(), sy = slicingArea.getY();
    syncBtn.setBounds (sx + 90, sy + 8, 52, 22);
    freeBtn.setBounds (sx + 146, sy + 8, 52, 22);
    gridBox.setBounds (sx + 12, sy + 56, 84, 24);
    barsBox.setBounds (sx + 12, sy + 112, 84, 24);
    freeMs->setBounds (sx + 108, sy + 50, 70, 84);
    lenVar->setBounds (sx + 184, sy + 50, 70, 84);

    auto gx = grooveArea.getX(), gy = grooveArea.getY();
    grooveBox.setBounds (gx + 12, gy + 56, 92, 24);
    humanize->setBounds (gx + 22, gy + 92, 70, 84);
    swing->setBounds (gx + 122, gy + 50, 70, 84);

    auto cx = chaosArea.getX(), cy = chaosArea.getY();
    chaos->setBounds (cx + 14, cy + 30, 120, 140);
    stack->setBounds (cx + 140, cy + 56, 66, 84);
    evolve->setBounds (cx + 210, cy + 56, 66, 84);

    auto ox = outputArea.getX(), oy = outputArea.getY();
    mix->setBounds (ox + 12, oy + 56, 70, 84);
    gain->setBounds (ox + 88, oy + 56, 70, 84);

    auto rack = rackArea.reduced (4, 6);
    const float cw = rack.getWidth() / (float) fxCells.size();
    for (size_t i = 0; i < fxCells.size(); ++i)
        fxCells[i]->setBounds (rack.getX() + (int) (i * cw), rack.getY(), (int) cw - 1, rack.getHeight());
    renderFaceplate();   // after the layout: the panels are baked into it
}

void ShaksukaEditor::timerCallback()
{
    wave.repaint();

    const int src = proc.engine.uiSource.load();
    const uint32_t mask = proc.engine.uiMask.load();
    for (int i = 0; i < (int) fxCells.size(); ++i)
        fxCells[(size_t) i]->setHot (i < chop::kNumSources ? src == i : (mask & (1u << (i - chop::kNumSources))) != 0);

    const bool free = proc.apvts.getRawParameterValue ("free")->load() > 0.5f;
    syncBtn.setToggleState (! free, dontSendNotification);
    freeBtn.setToggleState (free, dontSendNotification);
    freeMs->setAlpha (free ? 1.0f : 0.4f);
    gridBox.setAlpha (free ? 0.4f : 1.0f);
    if (presetBox.getText() != proc.getPresetLabel() && ! presetBox.isPopupActive())
        presetBox.setText (proc.getPresetLabel(), dontSendNotification);
    aBtn.setToggleState (! proc.isOnB(), dontSendNotification);
    bBtn.setToggleState (proc.isOnB(), dontSendNotification);
}
