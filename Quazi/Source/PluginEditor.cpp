#include "PluginEditor.h"

using namespace juce;
using namespace quazi;

namespace
{
    // Low, low-mid, high-mid, high
    const Colour kBand[NumBands] = { Colour (0xffff2a1f), Colour (0xffffb000), Colour (0xff22e3a5), Colour (0xff7aa2ff) };
    const char* const kBandName[NumBands] = { "LOW", "LOW-MID", "HIGH-MID", "HIGH" };
    const char* const kModeName[NumModes] = { "SOFT", "HARD", "FUZZ", "TUBE" };
    const char* const kSplitId[3] = { "xLo", "xMid", "xHi" };

    constexpr double kMinF = 20.0, kMaxF = 20000.0;
    constexpr float kFloor = 160.0f, kRise = 140.0f;   // band columns stand on y = 160 and rise up to 140 px
    constexpr float kEqMid = 92.0f, kEqPxPerDb = 3.2f;

    Font mono (float size) { return Font (FontOptions (Font::getDefaultMonospacedFontName(), size, Font::plain)); }

    // The splits as the engine uses them: always rising
    std::array<float, 3> shownSplits (const Settings& s)
    {
        auto x = s.xover;
        x[1] = jmax (x[1], x[0] * 1.25f);
        x[2] = jmax (x[2], x[1] * 1.25f);
        return x;
    }

    // A jagged lightning path between two points (midpoint displacement)
    Path bolt (Point<float> a, Point<float> b, float disp, Random& r)
    {
        std::vector<Point<float>> pts { a, b };
        for (int d = 0; d < 5; ++d)
        {
            std::vector<Point<float>> np { pts.front() };
            for (size_t i = 0; i + 1 < pts.size(); ++i)
            {
                const auto p = pts[i], q = pts[i + 1];
                const float dx = q.x - p.x, dy = q.y - p.y, len = jmax (1.0f, std::hypot (dx, dy));
                const float off = (r.nextFloat() - 0.5f) * disp;
                np.push_back ({ (p.x + q.x) * 0.5f - dy / len * off, (p.y + q.y) * 0.5f + dx / len * off });
                np.push_back (q);
            }
            pts = std::move (np);
            disp *= 0.55f;
        }
        Path path;
        path.startNewSubPath (pts.front());
        for (size_t i = 1; i < pts.size(); ++i) path.lineTo (pts[i]);
        return path;
    }

    // Violet-white electricity: a wide soft halo under a thin hot core
    void strokeArc (Graphics& g, const Path& p, float width, float alpha)
    {
        g.setColour (Colour (0xff6b4dff).withAlpha (0.18f * alpha)); g.strokePath (p, PathStrokeType (width * 6.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colour (0xffa98bff).withAlpha (0.35f * alpha)); g.strokePath (p, PathStrokeType (width * 2.6f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colour (0xffefe9ff).withAlpha (alpha));         g.strokePath (p, PathStrokeType (width, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // One glass tube on its socket, centred on cx. glow and fil run 0..1.
    void drawTube (Graphics& g, float cx, float glow, float fil)
    {
        const float x = cx - 38.0f;

        // warm light thrown on the chamber
        {
            const auto c = Point<float> (x + 38.0f, 95.0f);
            ColourGradient halo (Colour::fromFloatRGBA (1.0f, 0.51f, 0.16f, 0.55f * glow), c.x, c.y,
                                 Colour::fromFloatRGBA (1.0f, 0.35f, 0.08f, 0.0f), c.x + 110.0f, c.y, true);
            halo.addColour (0.42, Colour::fromFloatRGBA (1.0f, 0.35f, 0.08f, 0.12f * glow));
            halo.addColour (0.68, Colour::fromFloatRGBA (1.0f, 0.35f, 0.08f, 0.0f));
            g.setGradientFill (halo);
            g.fillEllipse (c.x - 80.0f, c.y - 75.0f, 160.0f, 150.0f);
        }

        // copper top cap
        g.setGradientFill (ColourGradient (Colour (0xff5a2c12), x + 33, 0, Colour (0xff8a4a22), x + 43, 0, false));
        g.fillRoundedRectangle (x + 33, 30, 10, 12, 2.0f);
        g.setColour (Colour (0xfff0b27a).withAlpha (0.8f));
        g.fillRect (x + 36.5f, 30.0f, 2.0f, 12.0f);

        // the glass: round shoulders, flat bottom
        const Rectangle<float> env (x + 10, 40, 56, 104);
        Path glass;
        glass.startNewSubPath (env.getX(), env.getBottom() - 8);
        glass.lineTo (env.getX(), env.getY() + 34);
        glass.quadraticTo (env.getX(), env.getY(), env.getCentreX(), env.getY());
        glass.quadraticTo (env.getRight(), env.getY(), env.getRight(), env.getY() + 34);
        glass.lineTo (env.getRight(), env.getBottom() - 8);
        glass.quadraticTo (env.getRight(), env.getBottom(), env.getRight() - 8, env.getBottom());
        glass.lineTo (env.getX() + 8, env.getBottom());
        glass.quadraticTo (env.getX(), env.getBottom(), env.getX(), env.getBottom() - 8);
        glass.closeSubPath();

        ColourGradient sheen (Colours::white.withAlpha (0.05f), env.getX(), 0, Colours::white.withAlpha (0.04f), env.getRight(), 0, false);
        sheen.addColour (0.16, Colours::white.withAlpha (0.24f));
        sheen.addColour (0.32, Colours::white.withAlpha (0.04f));
        sheen.addColour (0.62, Colours::white.withAlpha (0.0f));
        sheen.addColour (0.86, Colours::white.withAlpha (0.13f));
        g.setGradientFill (sheen);
        g.fillPath (glass);
        g.setGradientFill (ColourGradient (Colour (0xffa0aabe).withAlpha (0.25f), 0, env.getY(), Colours::transparentBlack, 0, env.getY() + 26, false));
        g.fillPath (glass);

        // plate, filament, getter flash
        for (int i = 0; i < 14; ++i)
        {
            g.setColour (i % 2 ? Colour (0xff2c2a29) : Colour (0xff5b5856));
            g.fillRect (env.getX() + 14 + i * 2.0f, env.getY() + 30, 2.0f, 56.0f);
        }
        const Rectangle<float> fl (env.getX() + 25, env.getY() + 36, 6, 46);
        g.setColour (Colour (0xffff7a1e).withAlpha (0.28f * fil));
        g.fillRoundedRectangle (fl.expanded (7.0f, 5.0f), 7.0f);
        g.setColour (Colour (0xffff7a1e).withAlpha (0.45f * fil));
        g.fillRoundedRectangle (fl.expanded (3.0f, 2.0f), 5.0f);
        ColourGradient wire (Colour (0xffffe0a0), 0, fl.getY(), Colour (0xffff5a10), 0, fl.getBottom(), false);
        wire.addColour (0.5, Colour (0xffff8a2a));
        g.setGradientFill (wire);
        g.setOpacity (jlimit (0.0f, 1.0f, fil));
        g.fillRoundedRectangle (fl, 3.0f);
        g.setOpacity (1.0f);
        ColourGradient getter (Colour (0xffc9ced6), env.getCentreX(), env.getY() + 16.5f, Colour (0xff4b4f57), env.getCentreX() + 18, env.getY() + 16.5f, true);
        g.setGradientFill (getter);
        g.fillEllipse (env.getX() + 8, env.getY() + 12, 40, 9);

        g.setColour (Colours::white.withAlpha (0.2f));
        g.strokePath (glass, PathStrokeType (1.0f));

        // bakelite socket
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (x + 4, 144, 68, 16, 3.0f);
        g.setGradientFill (ColourGradient (Colour (0xff2a2420), 0, 142, Colour (0xff0e0b09), 0, 158, false));
        g.fillRoundedRectangle (x + 4, 142, 68, 16, 3.0f);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.drawHorizontalLine (143, x + 7, x + 69);
    }
}

//==============================================================================
Rectangle<float> BandView::plotArea() const { return { 10.0f, 0.0f, (float) getWidth() - 20.0f, (float) getHeight() }; }

float BandView::xFor (double f) const
{
    const auto a = plotArea();
    return a.getX() + (float) (std::log (f / kMinF) / std::log (kMaxF / kMinF)) * a.getWidth();
}

double BandView::freqAt (float x) const
{
    const auto a = plotArea();
    return kMinF * std::pow (kMaxF / kMinF, (double) jlimit (0.0f, 1.0f, (x - a.getX()) / a.getWidth()));
}

int BandView::splitNear (float x) const
{
    const auto split = shownSplits (proc.settings());
    int best = -1; float bestD = 12.0f;
    for (int i = 0; i < 3; ++i)
    {
        const float d = std::abs (xFor (split[(size_t) i]) - x);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

int BandView::bandAt (float x) const
{
    const auto split = shownSplits (proc.settings());
    for (int b = 0; b < 3; ++b)
        if (x < xFor (split[(size_t) b])) return b;
    return NumBands - 1;
}

void BandView::mouseMove (const MouseEvent& e)
{
    const int s = splitNear ((float) e.x);
    setMouseCursor (s >= 0 ? MouseCursor::LeftRightResizeCursor : MouseCursor::UpDownResizeCursor);
    setHover (s);
}

void BandView::mouseDown (const MouseEvent& e)
{
    proc.undo.beginNewTransaction();
    dragging = splitNear ((float) e.x);
    dragBand = -1;
    if (dragging >= 0)
    {
        if (auto* p = proc.apvts.getParameter (kSplitId[dragging])) p->beginChangeGesture();
        return;
    }
    dragBand = bandAt ((float) e.x);
    if (auto* p = dynamic_cast<RangedAudioParameter*> (proc.apvts.getParameter (bandId (dragBand, "Drive"))))
    {
        p->beginChangeGesture();
        dragStartDrive = p->convertFrom0to1 (p->getValue());
        dragStartY = (float) e.y;
    }
}

void BandView::mouseDrag (const MouseEvent& e)
{
    if (dragging >= 0)
    {
        if (auto* p = dynamic_cast<RangedAudioParameter*> (proc.apvts.getParameter (kSplitId[dragging])))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) freqAt ((float) e.x)));
    }
    else if (dragBand >= 0)
    {
        // raise the band by hand: the full height of the chamber is the whole drive range
        if (auto* p = dynamic_cast<RangedAudioParameter*> (proc.apvts.getParameter (bandId (dragBand, "Drive"))))
        {
            const auto range = p->getNormalisableRange();
            const float span = range.end - range.start;
            const float v = jlimit (range.start, range.end, dragStartDrive + (dragStartY - (float) e.y) / kRise * span);
            p->setValueNotifyingHost (p->convertTo0to1 (v));
        }
    }
    repaint();
}

void BandView::mouseUp (const MouseEvent&)
{
    if (dragging >= 0)
        if (auto* p = proc.apvts.getParameter (kSplitId[dragging])) p->endChangeGesture();
    if (dragBand >= 0)
        if (auto* p = proc.apvts.getParameter (bandId (dragBand, "Drive"))) p->endChangeGesture();
    dragging = dragBand = -1;
}

void BandView::mouseDoubleClick (const MouseEvent& e)
{
    // double-click a band to put its drive back to the default
    if (splitNear ((float) e.x) >= 0) return;
    if (auto* p = proc.apvts.getParameter (bandId (bandAt ((float) e.x), "Drive")))
        p->setValueNotifyingHost (p->getDefaultValue());
}

void BandView::paint (Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto s = proc.settings();
    const auto split = shownSplits (s);

    // the chamber: dark glass with a warm floor
    Path chamber;
    chamber.addRoundedRectangle (bounds, 10.0f);
    g.saveState();
    g.reduceClipRegion (chamber);
    {
        ColourGradient bg (Colour (0xff2a1a0e), bounds.getCentreX(), bounds.getHeight() * 1.3f,
                           Colour (0xff0a0807), bounds.getCentreX() + bounds.getWidth() * 0.5f, bounds.getHeight() * 1.3f, true);
        g.setGradientFill (bg);
        g.fillRect (bounds);
    }

    const float edges[NumBands + 1] = { plotArea().getX(), xFor (split[0]), xFor (split[1]), xFor (split[2]), plotArea().getRight() };
    float drive[NumBands], level[NumBands], cx[NumBands];
    for (int b = 0; b < NumBands; ++b)
    {
        const bool on = s.on[(size_t) b];
        drive[b] = on ? jlimit (0.0f, 1.0f, s.driveDb[(size_t) b] / 48.0f) : 0.0f;
        const float pk = proc.engine.uiBand[(size_t) b].load();
        level[b] = on ? jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (pk, -48.0f) + 48.0f) / 48.0f) : 0.0f;
        cx[b] = (edges[b] + edges[b + 1]) * 0.5f;
    }

    // band columns: their height is the drive, the bright edge on top is the handle
    for (int b = 0; b < NumBands; ++b)
    {
        const auto c = kBand[b];
        const bool on = s.on[(size_t) b];
        const float h = 8.0f + kRise * drive[b] * (0.93f + 0.07f * level[b]);
        auto col = Rectangle<float> (edges[b], kFloor - h, edges[b + 1] - edges[b], h);
        g.setGradientFill (ColourGradient (c.withAlpha (0.33f), 0, kFloor, c.withAlpha (0.0f), 0, col.getY(), false));
        g.fillRect (col);
        g.setGradientFill (ColourGradient (c.withAlpha (b == dragBand ? 0.5f : 0.3f), 0, col.getY(), c.withAlpha (0.0f), 0, col.getY() - 12.0f, false));
        g.fillRect (col.getX(), col.getY() - 12.0f, col.getWidth(), 12.0f);
        g.setColour (c);
        g.fillRect (col.getX(), col.getY(), col.getWidth(), b == dragBand ? 3.0f : 2.0f);

        const String tag = String (kBandName[b]) + String::fromUTF8 (" \xc2\xb7 ")
                         + (on ? String (kModeName[jlimit (0, NumModes - 1, s.mode[(size_t) b])]) + " " + skazi::formatValue (s.driveDb[(size_t) b], "dB")
                               : String ("OFF"));
        g.setColour (on ? c : c.withAlpha (0.45f));
        g.setFont (mono (11.0f));
        g.drawText (tag, Rectangle<float> (edges[b], 8.0f, edges[b + 1] - edges[b], 14.0f).toNearestInt(), Justification::centred);
    }

    // the tubes: the heater glows with the drive, the signal makes it flare
    for (int b = 0; b < NumBands; ++b)
    {
        const float flick = 0.92f + 0.08f * spark.nextFloat();
        const float live = drive[b] * (0.55f + 0.45f * level[b]) * flick;
        drawTube (g, cx[b], 0.06f + 0.94f * live, s.on[(size_t) b] ? 0.15f + 0.85f * live : 0.05f);
    }

    // post EQ, dashed across the chamber
    {
        Path eq;
        const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
        const auto a = plotArea();
        for (int k = 0; k <= 200; ++k)
        {
            const float x = a.getX() + a.getWidth() * k / 200.0f;
            const float db = Decibels::gainToDecibels (eqMagnitude (s, rate, freqAt (x)), -60.0f);
            const float y = jlimit (4.0f, bounds.getBottom() - 4.0f, kEqMid - db * kEqPxPerDb);
            if (k == 0) eq.startNewSubPath (x, y); else eq.lineTo (x, y);
        }
        Path dashed;
        const float dash[] = { 4.0f, 3.0f };
        PathStrokeType (1.5f).createDashedStroke (dashed, eq, dash, 2);
        g.setColour (Colour (0xfff4ecdc).withAlpha (0.55f));
        g.fillPath (dashed);
    }

    // electricity: arcs between neighbouring tube caps once both are pushed, sparks off a hot cap
    for (int i = 0; i < NumBands - 1; ++i)
    {
        const float pair = (drive[i] + drive[i + 1]) * 0.5f;
        const float energy = (pair - 0.4f) / 0.6f * (0.35f + 0.65f * jmax (level[i], level[i + 1]));
        if (spark.nextFloat() < energy)
            strokeArc (g, bolt ({ cx[i] + 6.0f, 36.0f }, { cx[i + 1] - 6.0f, 36.0f }, 50.0f + 40.0f * pair, spark), 1.6f, 0.6f + 0.4f * spark.nextFloat());
    }
    for (int b = 0; b < NumBands; ++b)
    {
        if (spark.nextFloat() >= drive[b] - 0.2f) continue;
        const float a = spark.nextFloat() * MathConstants<float>::pi;
        const Point<float> to (cx[b] + std::cos (a) * 34.0f * drive[b], 34.0f - std::abs (std::sin (a)) * 22.0f * drive[b]);
        strokeArc (g, bolt ({ cx[b], 34.0f }, to, 10.0f, spark), 1.1f, 0.9f);
    }

    // copper crossover rails with their frequency
    for (int i = 0; i < 3; ++i)
    {
        const float x = xFor (split[(size_t) i]);
        const bool hot = i == hover || i == dragging;
        ColourGradient rail (Colour (0xff5a2c12), x - 1.5f, 0, Colour (0xff8a4a22), x + 1.5f, 0, false);
        rail.addColour (0.5, hot ? Colour (0xffffd9a8) : Colour (0xfff0b27a));
        g.setGradientFill (rail);
        g.setOpacity (hot ? 1.0f : 0.85f);
        g.fillRect (x - (hot ? 2.0f : 1.5f), 24.0f, hot ? 4.0f : 3.0f, 136.0f);
        g.setOpacity (1.0f);
        g.setColour (Colour (0xffe8c9a0));
        g.setFont (mono (10.0f));
        g.drawText (skazi::formatValue (split[(size_t) i], "Hz"), Rectangle<float> (x - 30.0f, 161.0f, 60.0f, 13.0f).toNearestInt(), Justification::centred);
    }

    // a streak of light across the glass front
    {
        ColourGradient streak (Colours::transparentWhite, bounds.getWidth() * 0.22f, 0, Colours::transparentWhite, bounds.getWidth() * 0.42f, bounds.getHeight() * 0.6f, false);
        streak.addColour (0.5, Colours::white.withAlpha (0.05f));
        g.setGradientFill (streak);
        g.fillRect (bounds);
    }
    // the glass is set back into the case
    g.setColour (Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (bounds.reduced (1.0f), 10.0f, 3.0f);
    g.setColour (Colours::black.withAlpha (0.25f));
    g.drawRoundedRectangle (bounds.reduced (4.0f), 8.0f, 5.0f);
    g.restoreState();
}

//==============================================================================
QuaziEditor::QuaziEditor (QuaziProcessor& p)
    : EditorBase (p, "QUA", "ZI", String::fromUTF8 ("4-BAND FUZZ  \xc2\xb7  BY ASHER SWISSA"),
                  String::fromUTF8 ("QUAZI v1.0  \xc2\xb7  4-BAND DISTORTION + WIDTH + POST EQ  \xc2\xb7  VST3 / AU  \xc2\xb7  EFFECT")),
      qp (p), bandView (p)
{
    // HIGH VOLTAGE: black bakelite, copper trim, fluted knobs, lit keys
    auto& t = skin::theme();
    t.face = skin::Theme::Face::Enamel; t.hardware = true;
    t.faceTop = Colour (0xff1a1511); t.faceBottom = Colour (0xff100d0a); t.faceGrain = 0.04f;
    t.trim = Colour (0xffe8a86a); t.trim2 = Colour (0xffa5592a);
    t.knob = skin::Theme::KnobStyle::Fluted; t.tick = Colour (0xffbfa983);
    t.panelTop = Colour (0xff1d1a16); t.panelBottom = Colour (0xff171411); t.panelEdge = Colour (0xff3a3128);
    t.panelTitle = Colour (0xffeadcc0); t.bigPanelTitles = true;
    t.title1 = Colour (0xffeadcc0); t.title2 = Colour (0xffff3324); t.subtitle = Colour (0xffb8a582); t.footerInk = Colour (0xff8d7a5c);
    t.engraveLight = false;
    t.label = Colour (0xffc9b48d); t.valueText = Colour (0xffeadcc0);
    t.buttonTop = Colour (0xff36302a); t.buttonBottom = Colour (0xff1b1714); t.buttonText = Colour (0xffbba684); t.buttonEdge = Colour (0xff050403);
    t.accent = Colour (0xffff3b2a); t.accentText = Colour (0xff1b1206);
    t.lamps = true; t.filledChoices = true;
    t.meterBg = Colour (0xff080605); t.meterLow = Colour (0xffffb347); t.meterMid = Colour (0xffff7a2a); t.meterHigh = Colour (0xffff3b2a);
    t.ledMeters = true;
    t.screwLight = Colour (0xffc08a5a); t.screwDark = Colour (0xff3b2412); t.screwSlot = Colour (0xff2a1a0e);
    t.screwHi = Colour (0xfff2d2a8); t.screwMid = Colour (0xffa5683a); t.screwLo = Colour (0xff3b2412);
    t.logoBezel = Colour (0xff6e5a3e);
    t.comboBg = Colour (0xff080706); t.comboText = Colour (0xffffb347); t.comboEdge = Colour (0xff3b3127);
    t.titleCap = 29.0f; t.titleBaseline = 38.0f; t.monoReadouts = true; t.footerRight = String::fromUTF8 ("SKAZI  \xc2\xb7  HIGH VOLTAGE");
    applyTheme();

    setSubtitleSize (15.0f);
    addAndMakeVisible (bandView);

    for (int b = 0; b < NumBands; ++b)
    {
        auto& c = bands[(size_t) b];
        c.on = &addToggle (bandId (b, "On"), "ON");
        c.on->setColour (TextButton::buttonOnColourId, kBand[b]);
        c.mode = &addChoiceRow (bandId (b, "Mode"), {}, kBand[b]);
        c.drive = &addKnob (bandId (b, "Drive"), "DRIVE", kBand[b], "dB", 50);
        c.level = &addKnob (bandId (b, "Level"), "LEVEL", kBand[b], "dB", 34);
    }

    xLo = &addKnob ("xLo", "LOW", skin::white, "Hz", 34);
    xMid = &addKnob ("xMid", "MID", skin::white, "Hz", 34);
    xHi = &addKnob ("xHi", "HIGH", skin::white, "Hz", 34);

    width = &addKnob ("width", "WIDTH", skin::red2, "%", 44);
    width->setFormatter ([] (double v) { return v < 0.5 ? String ("MONO") : String (roundToInt (v)) + " %"; });
    monoBass = &addToggle ("monoBass", "MONO BASS");
    monoBass->setColour (TextButton::buttonOnColourId, Colour (0xffffb000));
    monoBass->setTooltip ("Keeps the low band in the middle however wide the rest goes");

    const auto eqCol = Colour (0xffd8d8dc);
    lowDb = &addKnob ("eqLowDb", "LOW", eqCol, "dB", 34);
    lowF = &addKnob ("eqLowF", "FREQ", eqCol, "Hz", 34);
    midDb = &addKnob ("eqMidDb", "MID", eqCol, "dB", 34);
    midF = &addKnob ("eqMidF", "FREQ", eqCol, "Hz", 34);
    midQ = &addKnob ("eqMidQ", "Q", eqCol, "", 34);
    midQ->setFormatter ([] (double v) { return String (v, 2); });
    highDb = &addKnob ("eqHighDb", "HIGH", eqCol, "dB", 34);
    highF = &addKnob ("eqHighF", "FREQ", eqCol, "Hz", 34);

    inGain = &addKnob ("in", "INPUT", skin::white, "dB", 34);
    mix = &addKnob ("mix", "MIX", skin::white, "%", 34);
    outGain = &addKnob ("out", "OUTPUT", skin::white, "dB", 34);
    inMeter = &addMeter (p.engine.uiIn);
    outMeter = &addMeter (p.engine.uiOut);

    setSize (1120, 650);
}

void QuaziEditor::layout()
{
    bandView.setBounds (20, 66, 1080, 178);

    int y = 252;
    const int bw = 264, bh = 198;
    for (int b = 0; b < NumBands; ++b)
    {
        const int x = 20 + b * (bw + 8);
        auto& c = bands[(size_t) b];
        panel ({ x, y, bw, bh }, kBandName[b]);
        c.on->setBounds (x + bw - 52, y + 7, 44, 20);
        c.mode->setBounds (x + 10, y + 34, bw - 20, 30);
        put (*c.drive, x + 28, y + 80, 50, 92);
        put (*c.level, x + 150, y + 88, 34, 84);
    }

    y = 458;
    const int h = 148;
    panel ({ 20, y, 236, h }, "CROSSOVER");
    int kx = 30;
    for (auto* k : { xLo, xMid, xHi }) { put (*k, kx, y + 48, 34, 70); kx += 74; }

    panel ({ 264, y, 180, h }, "STEREO WIDTH");
    put (*width, 272, y + 44, 44, 76);
    monoBass->setBounds (356, y + 62, 80, 24);

    panel ({ 452, y, 446, h }, "POST EQ");
    label ({ 466, y + 30, 120, 14 }, "LOW SHELF");
    label ({ 590, y + 30, 120, 14 }, "BELL");
    label ({ 776, y + 30, 120, 14 }, "HIGH SHELF");
    kx = 458;
    for (auto* k : { lowDb, lowF, midDb, midF, midQ, highDb, highF }) { put (*k, kx, y + 48, 34, 60); kx += 62; }

    panel ({ 906, y, 194, h }, "OUTPUT");
    kx = 910;
    for (auto* k : { inGain, mix, outGain }) { put (*k, kx, y + 48, 34, 50); kx += 50; }
    inMeter->setBounds (1064, y + 34, 10, 92);
    outMeter->setBounds (1080, y + 34, 10, 92);
    label ({ 1062, y + 128, 20, 12 }, "IN");
    label ({ 1076, y + 128, 24, 12 }, "OUT");
}

void QuaziEditor::tick()
{
    bandView.repaint();
}

void QuaziEditor::paintExtras (Graphics& g)
{
    // copper-edged bezel the tube chamber sits in
    const auto r = bandView.getBounds().toFloat();
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.expanded (5.0f).translated (0, 3.0f), 14.0f);
    g.setColour (Colour (0xff6e5131));
    g.fillRoundedRectangle (r.expanded (5.0f), 14.0f);
    g.setColour (Colour (0xff2b2118));
    g.fillRoundedRectangle (r.expanded (4.0f), 13.0f);
}
