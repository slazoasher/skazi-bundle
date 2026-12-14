#include "PluginEditor.h"

using namespace juce;
using namespace salat;

namespace
{
    // None, stutter, reverse, gate, tape stop, hold
    const Colour kEvent[NumEvents] = { Colour (0xff1d2422), Colour (0xffff2a1f), Colour (0xffffb000),
                                       Colour (0xff7aa2ff), Colour (0xff22e3a5), Colour (0xfff4f4f4) };
    const char* const kEventName[NumEvents] = { "", "STUTTER", "REVERSE", "GATE", "TAPE STOP", "HOLD" };
    const Colour kScreen (0xff0b0f0e);

    Font mono (float size, float kern = 0.0f) { return skin::monoFont (size).withExtraKerningFactor (kern); }

    // a dark screen with rounded corners; returns after clipping to it (call g.restoreState() when done)
    Rectangle<float> screen (Graphics& g, Rectangle<float> b)
    {
        Path clip; clip.addRoundedRectangle (b, 10.0f);
        g.saveState();
        g.reduceClipRegion (clip);
        g.fillAll (kScreen);
        return b;
    }

    void tag (Graphics& g, Rectangle<float> in, const String& text, Colour ink)
    {
        g.setFont (mono (11.0f, 0.12f));
        g.setColour (ink);
        g.drawText (text, Rectangle<float> (in.getX() + 10.0f, in.getY() + 6.0f, in.getWidth() - 20.0f, 15.0f), Justification::left);
    }

    const String dot = String::fromUTF8 (" \xc2\xb7 ");
    float now() { return (float) (Time::getMillisecondCounterHiRes() * 0.001); }
}

void ChopView::paint (Graphics& g)
{
    auto in = screen (g, getLocalBounds().toFloat());
    const auto s = proc.settings();
    auto& e = proc.engine;

    static const char* const steps[] = { "1/4", "1/8", "1/16", "1/32" };
    static const char* const pos[] = { "FIRST", "MIDDLE", "LAST" };
    tag (g, in, ! s.chopOn ? String ("CHOP OFF")
                : s.hold   ? String ("HOLD") + dot + steps[s.chopStep] + " / " + String (s.repeats)
                           : String ("CHOP ") + steps[s.chopStep] + dot + String (roundToInt (s.chance * 100)) + "%" + dot + pos[s.chopPos],
         Colour (0xffbfffe4));

    // 16 slices, the newest (the one playing now) on the right, lit like candy when something happened
    auto grid = in.reduced (10.0f, 0.0f).withTrimmedTop (30.0f).withHeight (22.0f);
    const int count = e.historyCount.load();
    const float cw = grid.getWidth() / Engine::kHistory;
    float playX = -1.0f;
    for (int j = 0; j < Engine::kHistory; ++j)
    {
        const int idx = count - Engine::kHistory + j;
        const int ev = idx >= 0 ? e.history[(size_t) (idx % Engine::kHistory)].load() : None;
        auto cell = Rectangle<float> (grid.getX() + j * cw, grid.getY(), cw - 3.0f, grid.getHeight());
        const bool nowCell = j == Engine::kHistory - 1 && count > 0;
        if (nowCell && ev != None)
        {
            g.setColour (kEvent[ev].withAlpha (0.35f));
            g.fillRoundedRectangle (cell.expanded (4.0f), 6.0f);
        }
        g.setColour (ev == None ? kEvent[None] : kEvent[ev].withAlpha (nowCell ? 1.0f : 0.85f));
        g.fillRoundedRectangle (cell, 3.0f);
        if (nowCell) playX = cell.getX() + cell.getWidth() * e.uiStepPhase.load();
    }

    // the output over the last two seconds as a trace, coloured by what the chopper was doing
    auto sc = in.reduced (10.0f, 0.0f).withTrimmedTop (62.0f).withTrimmedBottom (26.0f);
    const float bw = sc.getWidth() / Engine::kScope, mid = sc.getCentreY(), half = sc.getHeight() * 0.5f;
    const int w = e.scopeWrite.load();
    Point<float> last;
    for (int j = 0; j < Engine::kScope; ++j)
    {
        const int k = (w + j) % Engine::kScope;
        const float pk = jlimit (0.0f, 1.0f, e.scope[(size_t) k].load());
        const int ev = jlimit (0, NumEvents - 1, e.scopeEvent[(size_t) k].load());
        const Point<float> pt (sc.getX() + (float) j * bw, mid + (j % 2 == 0 ? -pk : pk) * half);
        if (j > 0)
        {
            g.setColour (ev == None ? Colours::white.withAlpha (0.5f) : kEvent[ev]);
            g.drawLine ({ last, pt }, ev == None ? 1.0f : 1.3f);
        }
        last = pt;
    }
    if (playX >= 0.0f)
    {
        g.setColour (Colours::white.withAlpha (0.7f));
        g.fillRect (playX - 1.0f, 26.0f, 2.0f, 112.0f);
    }

    // legend
    g.setFont (mono (10.0f));
    float x = in.getX() + 10.0f;
    for (int ev = Stutter; ev < NumEvents; ++ev)
    {
        g.setColour (kEvent[ev]);
        g.fillEllipse (x, in.getBottom() - 15.0f, 7.0f, 7.0f);
        g.drawText (kEventName[ev], (int) x + 11, (int) in.getBottom() - 19, 80, 14, Justification::left);
        x += 24.0f + GlyphArrangement::getStringWidth (g.getCurrentFont(), kEventName[ev]);
    }
    g.restoreState();
}

void FilterView::paint (Graphics& g)
{
    auto in = screen (g, getLocalBounds().toFloat());
    const auto s = proc.settings();
    auto X = [&] (double f) { return in.getX() + (float) (std::log (f / 20.0) / std::log (1000.0)) * in.getWidth(); };
    const float top = in.getY() + 28.0f, bot = in.getBottom() - 16.0f;
    auto Y = [&] (float db) { return jmap (jlimit (-30.0f, 24.0f, db), 24.0f, -30.0f, top, bot); };

    for (double f : { 100.0, 1000.0, 10000.0 })
    {
        g.setColour (Colour (191, 255, 228).withAlpha (0.1f));
        g.drawVerticalLine ((int) X (f), 20.0f, in.getBottom() - 20.0f);
    }
    g.setFont (mono (10.0f));
    for (auto [f, t] : { std::pair<double, const char*> { 100.0, "100" }, { 1000.0, "1k" }, { 10000.0, "10k" } })
    {
        g.setColour (Colour (191, 255, 228).withAlpha (0.5f));
        g.drawText (t, (int) X (f) - 8, (int) in.getBottom() - 17, 40, 12, Justification::left);
    }

    static const char* const types[] = { "LOW-PASS", "BAND-PASS", "HIGH-PASS", "NOTCH" };
    if (! s.filterOn)
    {
        tag (g, in, "FILTER OFF", Colour (0xffff8a7a));
        g.restoreState();
        return;
    }

    const float fc = proc.engine.uiCutoff.load();
    if (s.lfoDepth > 0.0f)
    {
        const float lo = X (jmax (20.0, s.cutoff * std::exp2 (-(double) s.lfoDepth)));
        const float hi = X (jmin (20000.0, s.cutoff * std::exp2 ((double) s.lfoDepth)));
        g.setColour (Colour (0xffe2231a).withAlpha (0.08f));
        g.fillRect (lo, in.getY(), hi - lo, in.getHeight());
    }

    Path p;
    for (int i = 0; i <= 200; ++i)
    {
        const float f = 20.0f * std::pow (1000.0f, i / 200.0f);
        const float db = Decibels::gainToDecibels (filterMagnitude (s.filterType, fc, s.reso, f), -60.0f);
        const float px = in.getX() + i / 200.0f * in.getWidth(), py = Y (db);
        if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
    }
    Path fill (p);
    fill.lineTo (in.getRight(), in.getBottom());
    fill.lineTo (in.getX(), in.getBottom());
    fill.closeSubPath();
    g.setColour (Colour (226, 35, 26).withAlpha (0.12f));
    g.fillPath (fill);
    g.setColour (Colour (0xffff2a1f).withAlpha (0.15f));
    g.strokePath (p, PathStrokeType (8.0f));
    g.setColour (Colour (0xffff2a1f).withAlpha (0.3f));
    g.strokePath (p, PathStrokeType (4.0f));
    g.setColour (Colour (0xffff5a44));
    g.strokePath (p, PathStrokeType (2.0f));

    tag (g, in, String (types[s.filterType]) + dot + skazi::formatValue (fc, "Hz") + dot + "RES " + String (roundToInt (s.reso * 100)) + "%", Colour (0xffff8a7a));
    g.restoreState();
}

void RiseView::paint (Graphics& g)
{
    auto in = screen (g, getLocalBounds().toFloat());
    const auto s = proc.settings();
    const float raw = proc.engine.uiRiseProgress.load();
    const bool waiting = raw < 0.0f;
    const float progress = jmax (0.0f, raw);
    const float semis = proc.engine.uiRiseSemis.load();
    const int bars = riseBars (s.riseLen);
    const auto col = s.riseOn ? Colour (0xff3fd68a) : Colour (0xff6f8a80);

    // bar lines, one per bar of the rise
    for (int b = 1; b < bars; ++b)
    {
        g.setColour (Colour (191, 255, 228).withAlpha (b % 4 == 0 ? 0.12f : 0.05f));
        g.drawVerticalLine ((int) (in.getWidth() * b / bars), 22.0f, in.getBottom() - 4.0f);
    }

    // the pitch climb (or fall) across the bars, and where it is now
    const float amt = s.riseOn ? jlimit (-1.0f, 1.0f, s.riseSemis / 24.0f) : 0.0f;
    auto yAt = [&] (float p) { return 64.0f - (std::pow (p, 1.6f) * 50.0f * amt + (amt < 0.0f ? 50.0f : 0.0f)); };
    Path curve;
    for (int x = 0; x <= (int) in.getWidth(); x += 4)
    {
        const float p = (float) x / in.getWidth();
        if (x == 0) curve.startNewSubPath ((float) x, yAt (p)); else curve.lineTo ((float) x, yAt (p));
    }
    g.setColour (col.withAlpha (0.2f));
    g.strokePath (curve, PathStrokeType (6.0f));
    g.setColour (col);
    g.strokePath (curve, PathStrokeType (2.0f));
    if (s.riseOn && ! waiting)
    {
        const float px = progress * in.getWidth(), py = yAt (progress);
        g.setColour (col.withAlpha (0.35f));
        g.fillEllipse (px - 9.0f, py - 9.0f, 18.0f, 18.0f);
        g.setColour (Colours::white);
        g.fillEllipse (px - 3.5f, py - 3.5f, 7.0f, 7.0f);
    }

    const String sign = semis >= 0.05f ? "+" : "";
    const String text = ! s.riseOn ? String ("RISE OFF") + dot + "STARTS AND ENDS ON A BAR LINE" + dot + "NOT CHANGED BY RANDOM"
                      : waiting ? String ("WAITING FOR THE NEXT BAR") + dot + String (bars) + " BARS TO " + (s.riseSemis > 0 ? "+" : "") + String (roundToInt (s.riseSemis)) + " st"
                      : progress >= 1.0f ? String ("AT THE TOP") + dot + sign + String (semis, 1) + " st" + dot + "HOLDING"
                                         : String ("RISING") + dot + sign + String (semis, 1) + " st" + dot + "BAR "
                                               + String (jmin (bars, 1 + (int) (progress * bars))) + " OF " + String (bars);
    g.setFont (mono (10.5f, 0.1f));
    g.setColour (col);
    g.drawText (text, Rectangle<float> (10.0f, 5.0f, in.getWidth() - 20.0f, 14.0f), Justification::left);
    g.restoreState();
}

void SalatButton::paintButton (Graphics& g, bool over, bool down)
{
    // a chrome gumball machine
    auto r = getLocalBounds().toFloat().withTrimmedBottom (6.0f);
    const float push = down ? 2.0f : 0.0f;
    g.setColour (Colours::black.withAlpha (0.25f));
    g.fillRoundedRectangle (r.translated (0, 6.0f), 12.0f);
    g.setColour (Colour (0xff6f777b));
    g.fillRoundedRectangle (r.translated (0, 4.0f), 12.0f);
    r = r.translated (0, push);
    g.setGradientFill (ColourGradient (Colour (0xffe8ecee).brighter (over ? 0.05f : 0.0f), 0, r.getY(), Colour (0xffa9b2b6), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 12.0f);
    g.setColour (Colours::white);
    g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 8, r.getRight() - 8);

    // the glass dome with the balls tumbling inside
    const Rectangle<float> dome (r.getX() + 8.0f, r.getY() + 6.0f, r.getWidth() - 16.0f, 68.0f);
    Path glass;
    glass.startNewSubPath (dome.getX(), dome.getBottom() - 10.0f);
    glass.lineTo (dome.getX(), dome.getY() + 66.0f);
    glass.cubicTo (dome.getX(), dome.getY() - 12.0f, dome.getRight(), dome.getY() - 12.0f, dome.getRight(), dome.getY() + 66.0f);
    glass.lineTo (dome.getRight(), dome.getBottom() - 10.0f);
    glass.quadraticTo (dome.getRight(), dome.getBottom(), dome.getRight() - 10.0f, dome.getBottom());
    glass.lineTo (dome.getX() + 10.0f, dome.getBottom());
    glass.quadraticTo (dome.getX(), dome.getBottom(), dome.getX(), dome.getBottom() - 10.0f);
    glass.closeSubPath();
    g.saveState();
    g.reduceClipRegion (glass);
    {
        ColourGradient bg (Colour (190, 255, 225).withAlpha (0.25f), dome.getCentreX(), dome.getBottom(), Colour (20, 40, 34).withAlpha (0.85f), dome.getCentreX() + dome.getWidth() * 0.5f, dome.getBottom(), true);
        g.setGradientFill (bg);
        g.fillRect (dome);
        static const Colour balls[] = { Colour (0xffff2a1f), Colour (0xffffb000), Colour (0xff7aa2ff), Colour (0xff22e3a5), Colour (0xfff4f4f4),
                                        Colour (0xffff6ad5), Colour (0xff9be15d), Colour (0xffff8a3a), Colour (0xff5ad0ff), Colour (0xffffe14d) };
        const float t = now() * 3.0f, agit = flash;
        for (int b = 0; b < 10; ++b)
        {
            const float sp = 0.09f + 0.25f * agit + (float) b * 0.004f, ang = t * sp * 10.0f + (float) b * 0.63f;
            const float rad = 30.0f + 40.0f * std::abs (std::sin (t * 0.3f + (float) b));
            const float bx = jlimit (4.0f, dome.getWidth() - 22.0f, 95.0f + std::cos (ang) * rad * (0.6f + 0.4f * agit));
            const float by = jlimit (4.0f, 46.0f, 44.0f - std::abs (std::sin (ang * 1.3f + (float) b)) * (12.0f + 34.0f * agit) + (1.0f - agit) * 4.0f);
            const Rectangle<float> ball (dome.getX() + bx, dome.getY() + by, 18.0f, 18.0f);
            g.setColour (Colours::black.withAlpha (0.35f));
            g.fillEllipse (ball.translated (0, 2.0f));
            ColourGradient cg (Colours::white, ball.getX() + 6.3f, ball.getY() + 5.4f, Colour (0xff2a1a14), ball.getRight() + 2.0f, ball.getBottom() + 2.0f, true);
            cg.addColour (0.45, balls[b]);
            g.setGradientFill (cg);
            g.fillEllipse (ball);
        }
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.0f), 0, dome.getBottom() - 14.0f, Colours::black.withAlpha (0.4f), 0, dome.getBottom(), false));
        g.fillRect (dome);
        ColourGradient shine (Colours::white.withAlpha (0.45f), dome.getX(), dome.getY(), Colours::transparentWhite, dome.getX() + dome.getWidth() * 0.3f, dome.getY() + 20.0f, false);
        g.setGradientFill (shine);
        g.fillRect (dome);
    }
    g.restoreState();
    g.setColour (Colours::white.withAlpha (0.5f));
    g.strokePath (glass, PathStrokeType (2.0f));

    const auto label = Rectangle<float> (r.getX(), r.getBottom() - 27.0f, r.getWidth(), 24.0f);
    const auto f = skin::titleFontForCap (15.0f).withExtraKerningFactor (0.16f);
    g.setFont (f);
    g.setColour (Colours::white.withAlpha (0.7f));
    g.drawText ("MAKE A SALAT", label.translated (0, 1.0f), Justification::centred);
    g.setColour (Colour (0xffe2231a).brighter (0.4f * flash));
    g.drawText ("MAKE A SALAT", label, Justification::centred);
}

//==============================================================================
SalatEditor::SalatEditor (SalatProcessor& p)
    : EditorBase (p, "SA", "LAT", String::fromUTF8 ("GLITCH MULTI-FX  \xc2\xb7  BY ASHER SWISSA"),
                  String::fromUTF8 ("SALAT v1.0  \xc2\xb7  TEMPO-SYNCED CHOPPER + 7 FX  \xc2\xb7  VST3 / AU  \xc2\xb7  EFFECT")),
      sp (p), chopView (p), filterView (p), riseView (p)
{
    // FRESH DAILY: mint enamel with a chrome rule, cream panels and knobs, a gumball machine
    auto& t = skin::theme();
    t.face = skin::Theme::Face::Enamel; t.hardware = true; t.hammertone = false;
    t.faceTop = Colour (0xffa6d8c6); t.faceBottom = Colour (0xff8cc9b4); t.faceGrain = 0.05f; t.faceShade = 0.12f;
    t.chromeRuleY = 60; t.engraveLight = true;
    t.knob = skin::Theme::KnobStyle::Cream; t.tick = Colour (0xff173a2e);
    t.panelTop = Colour (0xfff6f0de); t.panelBottom = Colour (0xffe7dec5); t.panelEdge = Colour (0xffb9c1c4); t.panelHairline = Colour (0xfffffaf0);
    t.panelCorner = 10.0f;
    t.panelTitle = Colour (0xff173a2e); t.bigPanelTitles = true;
    t.title1 = Colour (0xff173a2e); t.title2 = Colour (0xffe2231a); t.subtitle = Colour (0xff2f5a4b); t.footerInk = Colour (0xff2f5a4b);
    t.titleCap = 29.0f; t.titleBaseline = 38.0f;
    t.label = Colour (0xff173a2e); t.caption = Colour (0xff4d6b60); t.valueText = Colour (0xff2f5a4b); t.monoReadouts = true;
    t.buttonTop = Colour (0xfffbf7ec); t.buttonBottom = Colour (0xffddd3bb); t.buttonText = Colour (0xff173a2e); t.buttonEdge = Colour (0xff9b917a);
    t.accent = Colour (0xffe2231a); t.accentText = Colours::white; t.lampOff = Colour (0xffc9bfa6);
    t.lamps = true; t.filledChoices = true;
    t.meterBg = Colour (0xff0f1a16); t.meterLow = Colour (0xff3fd68a); t.meterMid = Colour (0xffffb000); t.meterHigh = Colour (0xffe2231a);
    t.ledMeters = true;
    t.screwHi = Colours::white; t.screwMid = Colour (0xffa8b0b4); t.screwLo = Colour (0xff4b5357); t.screwSlot = Colour (0xff3e4549);
    t.logoBezel = Colour (0xffe8ecee);
    t.comboBg = Colour (0xff0f1a16); t.comboText = Colour (0xffbfffe4); t.comboEdge = Colour (0xff9b917a);
    t.footerRight = String::fromUTF8 ("SKAZI  \xc2\xb7  FRESH DAILY");
    applyTheme();

    setSubtitleSize (15.0f);

    addAndMakeVisible (chopView);
    addAndMakeVisible (filterView);
    addAndMakeVisible (riseView);

    addAndMakeVisible (salatBtn);
    salatBtn.setTooltip ("Throws a random mix of effects together and chops the next four steps");
    salatBtn.onClick = [this] { sp.makeASalat(); salatBtn.flash = 1.0f; };

    addAndMakeVisible (holdBtn);
    holdBtn.setTooltip ("Hold to loop the current slice");
    holdBtn.onStateChange = [this]
    {
        const bool d = holdBtn.isDown();
        if (d == holdDown) return;
        holdDown = d;
        if (auto* prm = sp.apvts.getParameter ("hold"))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (d ? 1.0f : 0.0f);
            prm->endChangeGesture();
        }
    };

    const auto red = skin::red2, amber = Colour (0xffffb000), blue = Colour (0xff7aa2ff), green = Colour (0xff22e3a5);

    chopOn = &addToggle ("chopOn", "ON");
    posRow = &addChoiceRow ("chopPos");
    stepRow = &addChoiceRow ("chopStep");
    repRow = &addChoiceRow ("chopRep");
    chance = &addKnob ("chance", "CHANCE", skin::white, "%", 34);
    wStut = &addKnob ("wStut", "STUTTER", kEvent[Stutter], "%", 34);
    wRev = &addKnob ("wRev", "REVERSE", kEvent[Reverse], "%", 34);
    wGate = &addKnob ("wGate", "GATE", kEvent[Gate], "%", 34);
    wTape = &addKnob ("wTape", "TAPE STOP", kEvent[Tape], "%", 34);

    driveOn = &addToggle ("drvOn", "ON");
    driveRow = &addChoiceRow ("drvMode");
    drive = &addKnob ("drive", "DRIVE", red, "dB", 40);

    crushOn = &addToggle ("crOn", "ON");
    bits = &addKnob ("bits", "BITS", amber, "bit", 34);
    bits->setFormatter ([] (double v) { return String (v, 1) + " bit"; });
    down = &addKnob ("down", "RATE", amber, "x", 34);
    down->setFormatter ([] (double v) { return v < 1.5 ? String ("FULL") : "1/" + String (roundToInt (v)); });

    filterOn = &addToggle ("fltOn", "ON");
    filterRow = &addChoiceRow ("fltType");
    cutoff = &addKnob ("cutoff", "CUTOFF", red, "Hz", 34);
    reso = &addKnob ("reso", "RES", red, "%", 34);
    lfoDepth = &addKnob ("lfoDepth", "LFO", red, "oct", 34);
    lfoDepth->setFormatter ([] (double v) { return v < 0.01 ? String ("OFF") : String::fromUTF8 ("\xc2\xb1") + String (v, 1) + " oct"; });
    lfoRate = &addCombo ("lfoRate");
    lfoShape = &addCombo ("lfoShape");

    ringOn = &addToggle ("ringOn", "ON");
    ringFreq = &addKnob ("ringFreq", "FREQ", blue, "Hz", 34);
    ringMix = &addKnob ("ringMix", "MIX", blue, "%", 34);

    modOn = &addToggle ("modOn", "ON");
    modRow = &addChoiceRow ("modType");
    modRate = &addKnob ("modRate", "RATE", blue, "Hz", 34);
    modRate->setFormatter ([] (double v) { return String (v, 2) + " Hz"; });
    modDepth = &addKnob ("modDepth", "DEPTH", blue, "%", 34);
    modFb = &addKnob ("modFb", "FDBK", blue, "%", 34);
    modMix = &addKnob ("modMix", "MIX", blue, "%", 34);

    delayOn = &addToggle ("dlyOn", "ON");
    dlyTime = &addCombo ("dlyTime");
    dlyFb = &addKnob ("dlyFb", "FDBK", green, "%", 34);
    dlyTone = &addKnob ("dlyTone", "TONE", green, "%", 34);
    dlyMix = &addKnob ("dlyMix", "MIX", green, "%", 34);

    reverbOn = &addToggle ("revOn", "ON");
    revSize = &addKnob ("revSize", "SIZE", green, "%", 34);
    revDamp = &addKnob ("revDamp", "DAMP", green, "%", 34);
    revMix = &addKnob ("revMix", "MIX", green, "%", 34);

    inGain = &addKnob ("in", "INPUT", skin::white, "dB", 34);
    mix = &addKnob ("mix", "MIX", skin::white, "%", 34);
    outGain = &addKnob ("out", "OUTPUT", skin::white, "dB", 34);
    outMeter = &addMeter (p.engine.uiOut);
    grMeter = &addMeter (p.engine.uiReduction, true);

    riseOn = &addToggle ("riseOn", "ON");
    riseOn->setTooltip ("Starts the pitch rise from this moment. Automate it in your DAW at the start of the build");
    riseLenRow = &addChoiceRow ("riseLen", {}, Colour (0xff1fbf8a));
    riseAmt = &addKnob ("riseAmt", "AMOUNT", green, "st", 34);
    riseAmt->setFormatter ([] (double v) { return (v > 0.05 ? "+" : "") + String (v, 1) + " st"; });

    // 12 / 24 / 48: one, two or four octaves in one click, keeping the direction (up or down)
    for (int q = 0; q < 3; ++q)
    {
        auto& b = riseQuick[q];
        const int semis = q == 0 ? 12 : q == 1 ? 24 : 48;
        b.setTooltip ("Rise " + String (semis / 12) + (semis == 12 ? " octave" : " octaves"));
        b.setClickingTogglesState (false);
        b.setColour (TextButton::buttonOnColourId, Colour (0xff1fbf8a));
        b.onClick = [this, semis]
        {
            if (auto* prm = sp.apvts.getParameter ("riseAmt"))
            {
                const float now = sp.v ("riseAmt");
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->convertTo0to1 (now < 0.0f ? (float) -semis : (float) semis));
                prm->endChangeGesture();
            }
        };
        addAndMakeVisible (b);
    }

    setSize (1200, 680);
}

void SalatEditor::layout()
{
    chopView.setBounds (20, 68, 580, 160);
    filterView.setBounds (608, 68, 340, 160);
    salatBtn.setBounds (956, 68, 224, 112);
    holdBtn.setBounds (956, 188, 224, 40);

    auto toggle = [] (skazi::ParamToggle& t, int x, int y) { t.setBounds (x, y + 6, 40, 20); };

    int y = 236;
    const int h = 150;
    panel ({ 20, y, 470, h }, "CHOP");
    toggle (*chopOn, 72, y);
    label ({ 186, y + 6, 70, 20 }, "POSITION");
    posRow->setBounds (250, y + 6, 230, 20);
    label ({ 30, y + 33, 40, 20 }, "STEP");
    stepRow->setBounds (64, y + 32, 170, 22);
    label ({ 246, y + 33, 50, 20 }, "REPEAT");
    repRow->setBounds (292, y + 32, 188, 22);
    int kx = 32;
    for (auto* k : { chance, wStut, wRev, wGate, wTape }) { put (*k, kx, y + 66, 34, 70); kx += 90; }

    panel ({ 498, y, 200, h }, "DRIVE");
    toggle (*driveOn, 560, y);
    driveRow->setBounds (508, y + 32, 180, 22);
    put (*drive, 498 + 64, y + 62, 40, 72);

    panel ({ 706, y, 160, h }, "CRUSH");
    toggle (*crushOn, 768, y);
    put (*bits, 712, y + 50, 34, 72);
    put (*down, 786, y + 50, 34, 72);

    panel ({ 874, y, 306, h }, "FILTER");
    toggle (*filterOn, 938, y);
    filterRow->setBounds (884, y + 32, 286, 22);
    put (*cutoff, 878, y + 66, 34, 66);
    put (*reso, 942, y + 66, 34, 66);
    put (*lfoDepth, 1006, y + 66, 34, 66);
    lfoRate->setBounds (1080, y + 66, 92, 22);
    lfoShape->setBounds (1080, y + 94, 92, 22);
    label ({ 1082, y + 120, 92, 14 }, "LFO RATE / SHAPE");

    y = 394;
    panel ({ 20, y, 160, h }, "RING");
    toggle (*ringOn, 70, y);
    put (*ringFreq, 26, y + 46, 34, 72);
    put (*ringMix, 100, y + 46, 34, 72);

    panel ({ 188, y, 300, h }, "MOD");
    toggle (*modOn, 236, y);
    modRow->setBounds (290, y + 6, 188, 20);
    kx = 194;
    for (auto* k : { modRate, modDepth, modFb, modMix }) { put (*k, kx, y + 46, 34, 70); kx += 72; }

    panel ({ 496, y, 270, h }, "DELAY");
    toggle (*delayOn, 552, y);
    label ({ 610, y + 6, 40, 20 }, "TIME");
    dlyTime->setBounds (650, y + 5, 106, 22);
    kx = 508;
    for (auto* k : { dlyFb, dlyTone, dlyMix }) { put (*k, kx, y + 46, 34, 76); kx += 84; }

    panel ({ 774, y, 200, h }, "REVERB");
    toggle (*reverbOn, 842, y);
    kx = 778;
    for (auto* k : { revSize, revDamp, revMix }) { put (*k, kx, y + 46, 34, 64); kx += 64; }

    panel ({ 982, y, 198, h }, "OUTPUT");
    kx = 984;
    for (auto* k : { inGain, mix, outGain }) { put (*k, kx, y + 46, 34, 54); kx += 52; }
    outMeter->setBounds (1146, y + 30, 10, 96);
    grMeter->setBounds (1162, y + 30, 10, 96);
    label ({ 1141, y + 128, 24, 12 }, "OUT");
    label ({ 1161, y + 128, 20, 12 }, "GR");

    // RISE: long pitch build-ups, left alone by presets, RANDOM and MAKE A SALAT
    y = 552;
    panel ({ 20, y, 1160, 86 }, "RISE");
    toggle (*riseOn, 70, y);
    label ({ 30, y + 34, 60, 20 }, "LENGTH");
    riseLenRow->setBounds (88, y + 33, 300, 22);
    put (*riseAmt, 398, y + 18, 34, 70);
    label ({ 476, y + 12, 150, 16 }, "RANGE (SEMITONES)");
    for (int q = 0; q < 3; ++q)
        riseQuick[q].setBounds (480 + q * 50, y + 33, 44, 22);
    riseView.setBounds (640, y + 6, 532, 74);
}

void SalatEditor::tick()
{
    chopView.repaint();
    filterView.repaint();
    riseView.repaint();
    const float amt = std::abs (sp.v ("riseAmt"));
    for (int q = 0; q < 3; ++q)
        riseQuick[q].setToggleState (std::abs (amt - (q == 0 ? 12.0f : q == 1 ? 24.0f : 48.0f)) < 0.05f, dontSendNotification);
    salatBtn.flash = jmax (0.0f, salatBtn.flash - 0.02f);   // the balls settle over a couple of seconds
    salatBtn.repaint();
    holdBtn.setToggleState (sp.v ("hold") > 0.5f, dontSendNotification);

    auto dim = [this] (const char* id, std::initializer_list<Component*> comps)
    {
        const float a = sp.v (id) > 0.5f ? 1.0f : 0.4f;
        for (auto* c : comps) c->setAlpha (a);
    };
    dim ("chopOn", { posRow, stepRow, repRow, chance, wStut, wRev, wGate, wTape });
    dim ("drvOn", { driveRow, drive });
    dim ("crOn", { bits, down });
    dim ("fltOn", { filterRow, cutoff, reso, lfoDepth, lfoRate, lfoShape });
    dim ("ringOn", { ringFreq, ringMix });
    dim ("modOn", { modRow, modRate, modDepth, modFb, modMix });
    dim ("dlyOn", { dlyTime, dlyFb, dlyTone, dlyMix });
    dim ("revOn", { revSize, revDamp, revMix });
}

void SalatEditor::paintExtras (Graphics& g)
{
    // chrome bezels around the screens
    for (auto* c : { (Component*) &chopView, (Component*) &filterView })
    {
        const auto r = c->getBounds().toFloat();
        g.setColour (Colour (0xff7c8488));
        g.fillRoundedRectangle (r.expanded (5.0f), 14.0f);
        g.setGradientFill (ColourGradient (Colour (0xfff2f4f5), 0, r.getY() - 4, Colour (0xffc9d0d3), 0, r.getBottom() + 4, false));
        g.fillRoundedRectangle (r.expanded (4.0f), 13.0f);
    }
}
