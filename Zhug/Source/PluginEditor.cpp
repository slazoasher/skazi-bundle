#include "PluginEditor.h"

using namespace juce;
using namespace zhug;

namespace
{
    const Colour kBand[3] = { Colour (0xffffb000), Colour (0xffff5a1f), Colour (0xffff2d7a) };
    const char* const kModeName[] = { "TUBE", "TAPE", "TRANSISTOR", "DIGITAL", "FOLD", "FUZZ", "BIT CRUSH", "RECTIFY" };
    const Colour kInk { 0xff23272a };          // print on the WARMER's grey panel

    Font mono (float size) { return skin::monoFont (size); }

    Colour mixRgb (Colour a, Colour b, float f) { return a.interpolatedWith (b, jlimit (0.0f, 1.0f, f)); }

    // glowing metal: dark red -> red -> orange -> amber -> white-hot
    Colour heatColour (float h)
    {
        static const Colour st[] = { Colour (70, 18, 12), Colour (200, 30, 10), Colour (255, 70, 15), Colour (255, 150, 40), Colour (255, 225, 150) };
        const float x = jlimit (0.0f, 1.0f, h) * 4.0f;
        const int i = jmin (3, (int) x);
        return st[i].interpolatedWith (st[i + 1], x - (float) i);
    }

    void glowStroke (Graphics& g, const Path& p, Colour c, float width, float glow = 1.0f)
    {
        g.setColour (c.withAlpha (0.12f * glow)); g.strokePath (p, PathStrokeType (width * 5.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (c.withAlpha (0.25f * glow)); g.strokePath (p, PathStrokeType (width * 2.5f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (c);                          g.strokePath (p, PathStrokeType (width, PathStrokeType::curved, PathStrokeType::rounded));
    }

    void tag (Graphics& g, float x, float y, const String& text, Colour ink, Colour bg)
    {
        const auto f = mono (11.0f).withExtraKerningFactor (0.1f);
        g.setFont (f);
        const float tw = GlyphArrangement::getStringWidth (f, text) + 12.0f;
        if (! bg.isTransparent()) { g.setColour (bg); g.fillRoundedRectangle (x, y, tw, 17.0f, 3.0f); }
        g.setColour (ink);
        g.drawText (text, Rectangle<float> (x + 6.0f, y, tw, 17.0f), Justification::centredLeft);
    }

    // a soft round light: colour in the middle fading out at `edge` of the radius
    void softEllipse (Graphics& g, Rectangle<float> r, Colour c, float edge = 0.72f)
    {
        ColourGradient cg (c, r.getCentreX(), r.getCentreY(), c.withAlpha (0.0f), r.getCentreX() + r.getWidth() * 0.5f * edge, r.getCentreY(), true);
        g.saveState();
        g.addTransform (AffineTransform::scale (1.0f, r.getHeight() / jmax (1.0f, r.getWidth()), r.getCentreX(), r.getCentreY()));
        g.setGradientFill (cg);
        g.fillEllipse (r.withSizeKeepingCentre (r.getWidth(), r.getWidth()));
        g.restoreState();
    }

    void shimmerHaze (Graphics& g, Rectangle<float> r, Colour c, float opacity, float time)
    {
        const float ph = std::fmod (time / 1.5f, 1.0f);
        const float a = ph < 0.4f ? ph / 0.4f * 0.6f : 0.6f * (1.0f - ph) / 0.6f;
        auto rr = r.translated (0.0f, 16.0f - 86.0f * ph);
        rr = rr.withSizeKeepingCentre (rr.getWidth() * (1.0f + 0.3f * ph), rr.getHeight());
        softEllipse (g, rr, c.withAlpha (jlimit (0.0f, 1.0f, opacity * a)), 0.7f);
    }

    void embers (Graphics& g, int count, float left, float spread, float bottom, float rise, float intensity, float time, float rate)
    {
        for (int e = 0; e < count; ++e)
        {
            const float ph = std::fmod (time * rate * (1.0f + (float) (e % 3)) + (float) e * 0.37f, 1.0f);
            const float x = left + std::fmod ((float) e * 53.0f, spread) + std::sin (ph * 6.0f + (float) e) * 6.0f;
            const float y = bottom - ph * rise;
            const float sz = 2.0f + (float) (e % 2);
            const float o = jlimit (0.0f, 1.0f, intensity * (1.0f - ph));
            if (o <= 0.01f) continue;
            g.setColour (Colour (0xffff7a20).withAlpha (0.35f * o));
            g.fillEllipse (x - 3.0f, y - 3.0f, sz + 6.0f, sz + 6.0f);
            g.setColour (Colour (0xffffd08a).withAlpha (o));
            g.fillEllipse (x, y, sz, sz);
        }
    }

    // where a VU reading sits along the scale (0 = -20, 1 = +3)
    float vuPos (float db)
    {
        static const float pts[][2] = { { -20, 0.0f }, { -10, 0.2f }, { -7, 0.3f }, { -5, 0.4f }, { -3, 0.52f }, { -2, 0.6f }, { -1, 0.66f }, { 0, 0.73f }, { 1, 0.8f }, { 2, 0.88f }, { 3, 1.0f } };
        db = jlimit (-20.0f, 3.0f, db);
        for (int i = 0; i < 10; ++i)
            if (db <= pts[i + 1][0])
                return jmap (db, pts[i][0], pts[i + 1][0], pts[i][1], pts[i + 1][1]);
        return 1.0f;
    }

    float now() { return (float) (Time::getMillisecondCounterHiRes() * 0.001); }
}

//==============================================================================
void CurveView::resized()
{
    // a perforated grille in front of the heater: dark everywhere but round holes on an 8 px grid
    grille = Image (Image::ARGB, jmax (1, getWidth()), jmax (1, getHeight()), true);
    Graphics g (grille);
    Path mask;
    mask.addRectangle (getLocalBounds().toFloat());
    for (float y = 4.0f; y < (float) getHeight() + 4.0f; y += 8.0f)
        for (float x = 4.0f; x < (float) getWidth() + 4.0f; x += 8.0f)
            mask.addEllipse (x - 3.2f, y - 3.2f, 6.4f, 6.4f);
    mask.setUsingNonZeroWinding (false);
    g.setColour (Colour (16, 18, 20).withAlpha (0.6f));
    g.fillPath (mask);
}

void CurveView::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto s = proc.settings();
    time = now();
    Path clip; clip.addRoundedRectangle (b, 8.0f);
    g.saveState();
    g.reduceClipRegion (clip);
    g.fillAll (Colour (0xff0a0605));

    const float drive = s.mode == BitCrush ? 1.0f : Decibels::decibelsToGain (s.driveDb);
    const float live = jlimit (0.0f, 1.0f, proc.engine.uiDriven.load() / jmax (1.0f, drive));
    const float hh = jlimit (0.0f, 1.0f, s.driveDb / 36.0f * (0.9f + 0.1f * live) + 0.04f * live);

    const float cx = b.getWidth() * 0.5f, cy = b.getHeight() * 0.5f;
    softEllipse (g, b.withSizeKeepingCentre (b.getWidth(), b.getHeight()).translated (0, b.getHeight() * 0.05f), mixRgb (Colour (20, 6, 4), Colour (150, 45, 12), hh));
    softEllipse (g, { 30.0f, 30.0f, b.getWidth() - 60.0f, b.getHeight() - 46.0f }, Colour (200, 120, 60).withAlpha (0.35f * hh * 0.8f));
    embers (g, 14, 40.0f, 220.0f, b.getHeight() - 26.0f, 150.0f, hh * (hh > 0.35f ? 1.0f : 0.2f), time, 0.75f);
    shimmerHaze (g, { 40.0f, 60.0f, b.getWidth() - 80.0f, 80.0f }, mixRgb (Colour (60, 20, 10), Colour (255, 150, 60), hh), hh * 0.8f, time);

    g.setColour (Colour (255, 190, 140).withAlpha (0.12f));
    g.drawVerticalLine ((int) cx, 20.0f, b.getHeight() - 20.0f);
    g.drawHorizontalLine ((int) cy, 30.0f, b.getWidth() - 30.0f);
    g.drawLine (40.0f, b.getHeight() - 20.0f, b.getWidth() - 40.0f, 20.0f, 1.0f);

    // the coil follows the real drive curve, normalised so its shape fills the window
    const float q = std::pow (2.0f, 16.0f - s.driveDb / 36.0f * 14.0f - 1.0f);
    auto out = [&] (float x) { return s.mode == BitCrush ? std::round (x * q) / q : shape (s.mode, x * drive, s.bias); };
    float peak = 0.05f;
    for (int i = 0; i <= 64; ++i) peak = jmax (peak, std::abs (out (-1.0f + (float) i / 32.0f)));
    Path coil;
    const float sx = (b.getWidth() - 80.0f) * 0.5f, sy = (b.getHeight() - 56.0f) * 0.5f;
    for (int i = 0; i <= 160; ++i)
    {
        const float x = -1.0f + (float) i / 80.0f;
        const float y = jlimit (-1.1f, 1.1f, out (x) / peak);
        const float wig = std::sin ((float) i * 1.9f) * 3.2f;          // the turns of the coil
        const float px = cx + x * sx + wig * 0.4f, py = cy - y * sy + wig;
        if (i == 0) coil.startNewSubPath (px, py); else coil.lineTo (px, py);
    }
    glowStroke (g, coil, heatColour (hh), 4.0f, 1.2f);
    g.setColour (heatColour (jmin (1.0f, hh + 0.25f)));
    g.strokePath (coil, PathStrokeType (1.4f, PathStrokeType::curved, PathStrokeType::rounded));

    g.drawImageAt (grille, 0, 0);
    tag (g, 10.0f, 9.0f, String (kModeName[jlimit (0, 7, s.mode)]) + String::fromUTF8 (" \xc2\xb7 ")
                         + (s.mode == BitCrush ? String (roundToInt (16.0f - s.driveDb / 36.0f * 14.0f)) + " BITS" : "DRIVE " + skazi::formatValue (s.driveDb, "dB")),
         Colour (0xffffb070), Colour (0xff0a0605));
    g.restoreState();
}

//==============================================================================
void BandView::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto s = proc.settings();
    const float t = now();
    Path clip; clip.addRoundedRectangle (b, 8.0f);
    g.saveState();
    g.reduceClipRegion (clip);
    g.fillAll (Colour (0xff07100a));

    const float x0 = 10.0f, xw = b.getWidth() - 20.0f;
    auto X = [&] (double f) { return x0 + (float) (std::log (f / 20.0) / std::log (1000.0)) * xw; };
    const float driveNorm = s.driveDb / 36.0f;

    struct Rod { float x, w, amount, level; Colour c; const char* label; };
    std::vector<Rod> rods;
    if (s.multiband)
    {
        const float edges[4] = { x0, X (s.xLow), X (jmax (s.xHigh, s.xLow * 1.5f)), x0 + xw };
        const float amt[3] = { s.lowDrive, s.midDrive, s.highDrive };
        const char* names[3] = { "LOW", "MID", "HIGH" };
        for (int i = 0; i < 3; ++i)
            rods.push_back ({ edges[i], edges[i + 1] - edges[i], amt[i] * (0.3f + 0.7f * driveNorm), proc.engine.uiBand[(size_t) i].load(), kBand[i], names[i] });
    }
    else
        rods.push_back ({ x0, xw, 0.3f + 0.7f * driveNorm, proc.engine.uiBand[1].load(), kBand[1], "FULL BAND" });

    const float top = 40.0f, height = b.getHeight() - 66.0f;
    for (size_t i = 0; i < rods.size(); ++i)
    {
        const auto& r = rods[i];
        const float cx = r.x + r.w * 0.5f;
        // the glass
        const Rectangle<float> glass (cx - 13.0f, top, 26.0f, height);
        ColourGradient gl (Colours::white.withAlpha (0.04f), glass.getX(), 0, Colours::white.withAlpha (0.1f), glass.getRight(), 0, false);
        gl.addColour (0.3, Colours::white.withAlpha (0.18f));
        gl.addColour (0.6, Colours::white.withAlpha (0.03f));
        g.setGradientFill (gl);
        g.fillRoundedRectangle (glass, 13.0f);
        g.setColour (Colours::white.withAlpha (0.14f));
        g.drawRoundedRectangle (glass, 13.0f, 1.0f);

        // the glowing liquid: as high as the band is driven
        const float lh = 10.0f + (height - 18.0f) * jlimit (0.0f, 1.0f, r.amount);
        const Rectangle<float> liquid (cx - 8.0f, glass.getBottom() - 4.0f - lh, 16.0f, lh);
        softEllipse (g, liquid.expanded (16.0f, 10.0f), r.c.withAlpha (0.35f), 0.9f);
        g.setGradientFill (ColourGradient (r.c, 0, liquid.getBottom(), Colour (0xffffe0b0), 0, liquid.getY(), false));
        g.fillRoundedRectangle (liquid, 8.0f);

        // the bright core and the bubbles move with the signal
        const float lv = jlimit (0.0f, 1.0f, r.level * 2.0f);
        const float ch = (lh - 6.0f) * lv;
        if (ch > 1.0f)
        {
            g.setColour (Colours::white.withAlpha (0.55f));
            g.fillRoundedRectangle (cx - 2.5f, liquid.getBottom() - 3.0f - ch, 5.0f, ch, 2.5f);
        }
        for (int k = 0; k < 4; ++k)
        {
            const float ph = std::fmod (t * (0.3f + 0.9f * lv) * (1.0f + 0.3f * (float) k) + (float) k * 0.27f + (float) i * 0.13f, 1.0f);
            const float by = liquid.getBottom() - 6.0f - ph * (lh - 10.0f);
            g.setColour (Colours::white.withAlpha (0.5f * lv * (1.0f - ph)));
            g.fillEllipse (cx - 4.0f + (float) ((k * 5) % 7), by, 2.5f, 2.5f);
        }
        g.setColour (r.c);
        g.setFont (mono (10.0f));
        g.drawText (r.label, Rectangle<float> (r.x, top - 16.0f, r.w, 13.0f), Justification::centred);
    }
    if (s.multiband)
        for (float x : { X (s.xLow), X (jmax (s.xHigh, s.xLow * 1.5f)) })
        {
            g.setColour (Colour (255, 230, 200).withAlpha (0.35f));
            g.fillRect (x, 34.0f, 1.0f, b.getHeight() - 56.0f);
        }

    g.setFont (mono (10.0f));
    g.setColour (Colour (200, 255, 215).withAlpha (0.5f));
    for (auto [f, txt] : { std::pair<double, const char*> { 100.0, "100" }, { 1000.0, "1k" }, { 10000.0, "10k" } })
        g.drawText (txt, Rectangle<float> (X (f) - 20.0f, b.getHeight() - 20.0f, 40.0f, 13.0f), Justification::centred);

    tag (g, 10.0f, 9.0f, s.multiband ? "MULTIBAND ON" + String::fromUTF8 (" \xc2\xb7 ") + skazi::formatValue (s.xLow, "Hz") + " / " + skazi::formatValue (s.xHigh, "Hz")
                                     : String::fromUTF8 ("FULL BAND \xc2\xb7 MULTIBAND OFF"),
         Colour (0xffffb070), Colours::transparentBlack);
    g.restoreState();
}

//==============================================================================
void StereoScope::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto s = proc.settings();
    Path clip; clip.addRoundedRectangle (b, 8.0f);
    g.saveState();
    g.reduceClipRegion (clip);
    g.fillAll (Colour (0xff06110a));

    const float cx = b.getWidth() * 0.5f, cy = b.getHeight() * 0.5f + 10.0f, half = 66.0f;
    Path grid;
    grid.startNewSubPath (cx, cy - 80.0f); grid.lineTo (cx, cy + 80.0f);
    grid.startNewSubPath (cx - 80.0f, cy); grid.lineTo (cx + 80.0f, cy);
    grid.startNewSubPath (cx - 70.0f, cy - 70.0f); grid.lineTo (cx + 70.0f, cy + 70.0f);
    grid.startNewSubPath (cx + 70.0f, cy - 70.0f); grid.lineTo (cx - 70.0f, cy + 70.0f);
    g.setColour (Colour (109, 255, 154).withAlpha (0.16f));
    g.strokePath (grid, PathStrokeType (1.0f));

    // the trace, oldest to newest
    auto& e = proc.engine;
    float peak = 0.05f;
    for (int i = 0; i < Engine::kScope; ++i)
        peak = jmax (peak, std::abs (e.scope[(size_t) i * 2].load()), std::abs (e.scope[(size_t) i * 2 + 1].load()));
    Path trace;
    const int start = e.scopeWrite.load();
    for (int k = 0; k < Engine::kScope; ++k)
    {
        const int i = (start + k) % Engine::kScope;
        const float l = e.scope[(size_t) i * 2].load() / peak, r = e.scope[(size_t) i * 2 + 1].load() / peak;
        const float px = cx + (l - r) * 0.7071f * half, py = cy - (l + r) * 0.7071f * half;
        if (k == 0) trace.startNewSubPath (px, py); else trace.lineTo (px, py);
    }
    g.setColour (Colour (0xff3dff7a).withAlpha (0.12f));
    g.strokePath (trace, PathStrokeType (4.0f));
    g.setColour (Colour (0xff8dffb0).withAlpha (0.85f));
    g.strokePath (trace, PathStrokeType (1.2f));

    for (float y = 1.0f; y < b.getHeight(); y += 3.0f)          // scan lines
    {
        g.setColour (Colours::black.withAlpha (0.2f));
        g.fillRect (0.0f, y, b.getWidth(), 1.0f);
    }
    tag (g, 10.0f, 9.0f, "WIDTH " + String (roundToInt (s.width * 100)) + "%" + String::fromUTF8 (" \xc2\xb7 BASS MONO ")
                             + (s.bassMono > 21.0f ? skazi::formatValue (s.bassMono, "Hz") : String ("OFF")),
         Colour (0xff6dff9a), Colours::transparentBlack);
    g.restoreState();
}

//==============================================================================
void HeaterView::advance (float dt)
{
    // the heater takes its time: about a second to warm up, a few to cool down
    const float target = proc.v ("wOn") > 0.5f ? proc.v ("warm") * 0.01f : 0.0f;
    heat += (target - heat) * (1.0f - std::exp (-dt / (target > heat ? 1.2f : 2.5f)));
    const float gr = proc.v ("wOn") > 0.5f ? jlimit (0.0f, 1.0f, proc.engine.uiWarmGr.load() / 20.0f) : 0.0f;
    cell += (gr - cell) * (1.0f - std::exp (-dt / 0.08f));
    repaint();
}

void HeaterView::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    time = now();
    Path clip; clip.addRoundedRectangle (b, 8.0f);
    g.saveState();
    g.reduceClipRegion (clip);
    g.fillAll (Colour (0xff0b0605));
    softEllipse (g, b.withSizeKeepingCentre (b.getWidth() * 1.2f, b.getHeight() * 1.2f).translated (0, b.getHeight() * 0.25f), mixRgb (Colour (20, 8, 4), Colour (120, 40, 12), heat));

    // two little tubes
    for (float tx : { 12.0f, 60.0f })
    {
        const Rectangle<float> env (tx, 8.0f, 38.0f, 74.0f);
        Path glass;
        glass.startNewSubPath (env.getX(), env.getBottom() - 5);
        glass.lineTo (env.getX(), env.getY() + 24);
        glass.quadraticTo (env.getX(), env.getY(), env.getCentreX(), env.getY());
        glass.quadraticTo (env.getRight(), env.getY(), env.getRight(), env.getY() + 24);
        glass.lineTo (env.getRight(), env.getBottom() - 5);
        glass.quadraticTo (env.getRight(), env.getBottom(), env.getRight() - 5, env.getBottom());
        glass.lineTo (env.getX() + 5, env.getBottom());
        glass.quadraticTo (env.getX(), env.getBottom(), env.getX(), env.getBottom() - 5);
        glass.closeSubPath();
        ColourGradient sheen (Colours::white.withAlpha (0.05f), env.getX(), 0, Colours::white.withAlpha (0.0f), env.getRight(), 0, false);
        sheen.addColour (0.18, Colours::white.withAlpha (0.24f));
        sheen.addColour (0.36, Colours::white.withAlpha (0.04f));
        sheen.addColour (0.86, Colours::white.withAlpha (0.12f));
        g.setGradientFill (sheen);
        g.fillPath (glass);
        for (int i = 0; i < 10; ++i)
        {
            g.setColour (i % 2 ? Colour (0xff2c2a29) : Colour (0xff5b5856));
            g.fillRect (env.getX() + 9.0f + (float) i * 2.0f, env.getY() + 22.0f, 2.0f, 36.0f);
        }
        const float fil = 0.2f + 0.8f * heat;
        const Rectangle<float> fl (env.getX() + 16.0f, env.getY() + 26.0f, 6.0f, 28.0f);
        g.setColour (Colour (0xffff781e).withAlpha (0.35f * fil));
        g.fillRoundedRectangle (fl.expanded (6.0f, 5.0f), 6.0f);
        g.setGradientFill (ColourGradient (Colour (0xffffe0a0), 0, fl.getY(), Colour (0xffff8a2a), 0, fl.getBottom(), false));
        g.setOpacity (fil);
        g.fillRoundedRectangle (fl, 3.0f);
        g.setOpacity (1.0f);
        g.setColour (Colours::white.withAlpha (0.2f));
        g.strokePath (glass, PathStrokeType (1.0f));
    }

    // the heating coil along the bottom
    Path coil;
    for (int q = 0; q <= 200; q += 2)
    {
        const float a = (float) q / 200.0f * MathConstants<float>::pi * 20.0f;
        const float x = 14.0f + (float) q * 0.76f + std::cos (a) * 3.0f, y = 88.0f + std::sin (a) * 7.0f;
        if (q == 0) coil.startNewSubPath (x, y); else coil.lineTo (x, y);
    }
    glowStroke (g, coil, heatColour (heat), 3.0f, 0.4f + heat);

    // the opto cell: lit by gain reduction
    const Rectangle<float> oc (120.0f, 12.0f, 44.0f, 44.0f);
    softEllipse (g, oc, Colour (120, 255, 200).withAlpha (0.15f + 0.75f * cell), 0.7f);
    g.setColour (Colours::white.withAlpha (0.18f));
    g.drawRoundedRectangle (oc, 6.0f, 1.0f);
    g.setColour (Colour (0xff9fc8b8));
    g.setFont (mono (8.5f));
    g.drawText ("OPTO CELL", Rectangle<float> (112.0f, 58.0f, 60.0f, 11.0f), Justification::centred);

    embers (g, 10, 14.0f, 150.0f, 92.0f, 84.0f, heat, time, 0.75f);
    shimmerHaze (g, { 10.0f, 30.0f, 160.0f, 50.0f }, mixRgb (Colour (60, 20, 10), Colour (255, 150, 60), heat), heat * 0.7f, time);

    // thermometer
    const Rectangle<float> bar (8.0f, b.getHeight() - 11.0f, b.getWidth() - 16.0f, 5.0f);
    g.setColour (Colour (0xff1a1512));
    g.fillRoundedRectangle (bar, 2.5f);
    ColourGradient tg (Colour (0xff6a1a0c), bar.getX(), 0, Colour (0xffffd28a), bar.getRight(), 0, false);
    tg.addColour (0.5, Colour (0xffff4a14));
    g.setGradientFill (tg);
    g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (0.08f + 0.92f * heat)), 2.5f);
    g.setColour (Colour (0xffffb070));
    g.setFont (mono (10.0f));
    g.drawText (String (roundToInt (25.0f + heat * 175.0f)) + String::fromUTF8 ("\xc2\xb0" "C"), Rectangle<float> (b.getWidth() - 60.0f, 4.0f, 52.0f, 13.0f), Justification::right);
    g.restoreState();
}

//==============================================================================
void VuMeter::advance (float dt)
{
    float target = 0.0f;                                     // power off: the needle rests on the left
    if (proc.v ("wOn") > 0.5f)
    {
        const int mode = (int) proc.v ("wMeter");
        if (mode == 0) target = vuPos (-proc.engine.uiWarmGr.load());
        else
        {
            const float db = Decibels::gainToDecibels (proc.engine.uiWarmOut.load(), -100.0f);
            target = vuPos (db + (mode == 1 ? 8.0f : 18.0f));   // 0 VU = -8 dBFS (+10) or -18 dBFS (+4)
        }
    }
    needle += (target - needle) * (1.0f - std::exp (-dt / 0.08f));
    repaint();
}

void VuMeter::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (Colour (0xff1c1e20));
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (Colour (0xff0c0d0e));
    g.drawRoundedRectangle (b.reduced (1.0f), 6.0f, 2.0f);

    const auto face = Rectangle<float> (10.0f, 10.0f, b.getWidth() - 20.0f, b.getHeight() - 34.0f);
    softEllipse (g, face.expanded (18.0f), Colour (255, 200, 110).withAlpha (jlimit (0.0f, 1.0f, 0.15f + 0.35f * glow)), 0.9f);
    {
        ColourGradient cg (Colour (0xfffff4d6), face.getCentreX(), face.getY() + face.getHeight() * 0.85f, Colour (0xffd9b770), face.getRight() + 20.0f, face.getY(), true);
        cg.addColour (0.7, Colour (0xfff2d79c));
        g.setGradientFill (cg);
        g.fillRoundedRectangle (face, 4.0f);
    }
    g.saveState();
    g.reduceClipRegion (face.toNearestInt());
    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.3f), 0, face.getY(), Colours::transparentBlack, 0, face.getY() + 16.0f, false));
    g.fillRect (face);

    const Point<float> pivot (face.getCentreX(), face.getY() + 120.0f);
    const float a0 = degreesToRadians (-48.0f), a1 = degreesToRadians (48.0f), R = 92.0f;
    auto angleAt = [&] (float pos) { return a0 + (a1 - a0) * pos; };
    Path arc;
    arc.addCentredArc (pivot.x, pivot.y, R, R, 0.0f, a0, a1, true);
    g.setColour (Colour (0xff2a2217));
    g.strokePath (arc, PathStrokeType (2.0f));
    Path red;
    red.addCentredArc (pivot.x, pivot.y, R + 2.0f, R + 2.0f, 0.0f, angleAt (vuPos (0.0f)), a1, true);
    g.setColour (Colour (0xffc8180a));
    g.strokePath (red, PathStrokeType (6.0f));
    for (float db : { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f })
    {
        const float a = angleAt (vuPos (db));
        g.setColour (db > 0.0f ? Colour (0xffc8180a) : Colour (0xff2a2217));
        g.drawLine ({ pivot.getPointOnCircumference (R + 4.0f, a), pivot.getPointOnCircumference (R + 14.0f, a) }, 2.0f);
    }
    g.setColour (Colour (0xff2a2217));
    g.setFont (skin::titleFont (18.0f).withExtraKerningFactor (0.2f));
    g.drawText ("VU", Rectangle<float> (face.getX(), face.getY() + 56.0f, face.getWidth(), 22.0f), Justification::centred);

    const float na = angleAt (needle);
    g.setColour (Colours::black.withAlpha (0.18f));
    g.drawLine ({ pivot.translated (3.0f, 2.0f), pivot.getPointOnCircumference (104.0f, na).translated (3.0f, 2.0f) }, 2.0f);
    g.setColour (Colour (0xff111111));
    g.drawLine ({ pivot, pivot.getPointOnCircumference (104.0f, na) }, 2.0f);

    ColourGradient glare (Colours::white.withAlpha (0.25f), face.getX(), face.getY(), Colours::transparentWhite, face.getX() + face.getWidth() * 0.4f, face.getY() + face.getHeight() * 0.4f, false);
    g.setGradientFill (glare);
    g.fillRect (face);
    g.restoreState();

    const int mode = (int) proc.v ("wMeter");
    const String what = mode == 0 ? "GAIN REDUCTION" : mode == 1 ? "OUTPUT +10" : "OUTPUT +4";
    g.setColour (Colour (0xffd9c9a3));
    g.setFont (mono (10.0f).withExtraKerningFactor (0.16f));
    g.drawText (what + String::fromUTF8 (" \xc2\xb7 ") + (proc.v ("wMode") > 0.5f ? "LIMIT" : "COMPRESS"),
                Rectangle<float> (0.0f, b.getHeight() - 20.0f, b.getWidth(), 14.0f), Justification::centred);
}

//==============================================================================
ZhugEditor::ZhugEditor (ZhugProcessor& p)
    : EditorBase (p, "ZH", "UG", String::fromUTF8 ("SATURATOR + WIDENER  \xc2\xb7  BY ASHER SWISSA"),
                  String::fromUTF8 ("ZHUG v1.0  \xc2\xb7  4X OVERSAMPLED  \xc2\xb7  VST3 / AU  \xc2\xb7  EFFECT")),
      zp (p), curve (p), bands (p), scope (p), heater (p), vu (p)
{
    // brushed silver, racing-green panels, chrome knobs, brass-framed windows; a grey leveler underneath
    auto& t = skin::theme();
    t.hardware = true; t.hammertone = false;
    t.knob = skin::Theme::KnobStyle::Chrome; t.tick = Colour (0xffcfe3d4);
    t.panelTop = Colour (0xff1f3e2e); t.panelBottom = Colour (0xff132c1f);
    t.panelEdge = Colour (0x73d6ae62); t.panelHairline = Colour (0xff12291c);
    t.panelTitle = Colour (0xffe8efe0); t.bigPanelTitles = true;
    t.title1 = Colour (0xff16241b); t.title2 = Colour (0xffd4160a); t.subtitle = Colour (0xff3b4a40); t.footerInk = Colour (0xff2f3a33);
    t.titleCap = 29.0f; t.titleBaseline = 38.0f;
    t.label = Colour (0xffcfe3d4); t.valueText = Colours::white; t.monoReadouts = true;
    t.buttonTop = Colour (0xff2b4a38); t.buttonBottom = Colour (0xff15261c); t.buttonText = Colour (0xffe8efe0); t.buttonEdge = Colour (0xff0b140e);
    t.accent = Colour (0xffe8301e); t.accentText = Colours::white;
    t.lamps = true; t.filledChoices = true;
    t.meterBg = Colour (0xff050a07); t.meterLow = Colour (0xff4dff8a); t.meterMid = Colour (0xffffc23d); t.meterHigh = Colour (0xffff3b2a);
    t.ledMeters = true;
    t.logoBezel = Colour (0xffe9ecef);
    t.comboBg = Colour (0xff0d1a12); t.comboText = Colour (0xff9dffb7); t.comboEdge = Colour (0xff6d747a);
    applyTheme();

    addAndMakeVisible (curve);
    addAndMakeVisible (heater);
    addAndMakeVisible (vu);
    addAndMakeVisible (bands);
    addAndMakeVisible (scope);
    modeRow = &addChoiceRow ("mode");
    autoGain = &addToggle ("auto", "AUTO GAIN");
    autoGain->setTooltip ("Keeps the output as loud as the input, so you hear the tone, not just more volume");
    mb = &addToggle ("mb", "ON");
    mb->setTooltip ("Drive lows, mids and highs separately");

    const auto red = skin::red2, blue = Colour (0xff7aa2ff);
    drive = &addKnob ("drive", "DRIVE", red, "dB", 70);
    tone = &addKnob ("tone", "TONE", red, "%", 34);
    tone->setFormatter ([] (double v) { return std::abs (v) < 1 ? String ("FLAT") : (v < 0 ? "DARK " : "BRIGHT ") + String (roundToInt (std::abs (v))); });
    bias = &addKnob ("bias", "BIAS", red, "%", 34);
    lowd = &addKnob ("lowd", "LOW", kBand[0], "%", 40);
    midd = &addKnob ("midd", "MID", kBand[1], "%", 40);
    highd = &addKnob ("highd", "HIGH", kBand[2], "%", 40);
    xlow = &addKnob ("xlow", "X LOW", skin::white, "Hz", 34);
    xhigh = &addKnob ("xhigh", "X HIGH", skin::white, "Hz", 34);
    width = &addKnob ("width", "WIDTH", blue, "%", 40);
    bassmono = &addKnob ("bassmono", "BASS MONO", blue, "Hz", 40);
    bassmono->setFormatter ([] (double v) { return v <= 21.0 ? String ("OFF") : skazi::formatValue (v, "Hz"); });
    haas = &addKnob ("haas", "HAAS", blue, "ms", 40);
    mix = &addKnob ("mix", "MIX", skin::white, "%", 38);
    gain = &addKnob ("gain", "GAIN", skin::white, "dB", 38);
    inMeter = &addMeter (p.engine.uiIn);
    outMeter = &addMeter (p.engine.uiOut);

    // SKAZI WARMER
    const auto warmRed = Colour (0xffc8180a), dark = kInk;
    auto warmKnob = [&] (const char* id, const char* name, Colour c, const char* sfx, int size)
    {
        auto* k = &addKnob (id, name, c, sfx, size);
        k->setLook (skin::Theme::KnobStyle::Aviation, dark, dark, dark);
        return k;
    };
    wGain = warmKnob ("wgain", "GAIN", warmRed, "", 92);
    wGain->setFormatter ([] (double v) { return String (roundToInt (v)); });
    wGain->slider.setTooltip ("Output of the leveler: 50 = unity, up to 20 dB down or up");
    warmth = warmKnob ("warm", "WARMTH", Colour (0xffff6a1a), "%", 40);
    warmth->slider.setTooltip ("How hot the tube heater runs: more harmonics and a rounder top");
    emph = warmKnob ("emph", "EMPHASIS", warmRed, "", 40);
    emph->setFormatter ([] (double v) { return v > 98.0 ? String ("FLAT") : String (roundToInt (v)); });
    emph->slider.setTooltip ("Turn down to let the highs push the opto cell harder (de-essing, cymbals)");
    wMix = warmKnob ("wmix", "MIX", warmRed, "%", 40);
    peak = warmKnob ("peak", "PEAK REDUCTION", warmRed, "", 92);
    peak->setFormatter ([] (double v) { return String (roundToInt (v)); });
    peak->slider.setTooltip ("How hard the opto cell levels the sound: the LA-2A style compression amount");
    wOn = &addToggle ("wOn", "POWER");
    wOn->setColour (TextButton::buttonOnColourId, Colour (0xffff3b2a));
    wOn->setTooltip ("Switches the SKAZI WARMER on");
    wMode = &addChoiceRow ("wMode", {}, Colour (0xffb3170c));
    wMeter = &addChoiceRow ("wMeter", {}, Colour (0xffb3170c));

    setSize (1000, 794);
}

void ZhugEditor::layout()
{
    curve.setBounds (20, 68, 300, 196);
    bands.setBounds (328, 68, 344, 196);
    scope.setBounds (680, 68, 300, 196);
    modeRow->setBounds (20, 272, 960, 36);

    const int y = 316, h = 186;
    panel ({ 20, y, 250, h }, "DRIVE");
    autoGain->setBounds (82, y + 6, 92, 20);
    put (*drive, 28, y + 40, 70, 96);
    put (*tone, 150, y + 32, 34, 82);
    put (*bias, 150, y + 108, 34, 82);

    panel ({ 278, y, 330, h }, "MULTIBAND");
    mb->setBounds (378, y + 6, 40, 20);
    put (*lowd, 292, y + 34, 40, 70);
    put (*midd, 392, y + 34, 40, 70);
    put (*highd, 492, y + 34, 40, 70);
    put (*xlow, 344, y + 112, 34, 70);
    put (*xhigh, 444, y + 112, 34, 70);

    panel ({ 616, y, 190, h }, "WIDTH");
    put (*width, 622, y + 34, 40, 84);
    put (*bassmono, 712, y + 34, 40, 84);
    put (*haas, 668, y + 108, 40, 84);

    panel ({ 814, y, 166, h }, "OUTPUT");
    put (*mix, 818, y + 34, 38, 66);
    put (*gain, 818, y + 108, 38, 66);
    inMeter->setBounds (914, y + 36, 12, 128);
    outMeter->setBounds (944, y + 36, 12, 128);
    label ({ 906, y + 166, 30, 12 }, "IN");
    label ({ 935, y + 166, 30, 12 }, "OUT");

    // SKAZI WARMER
    const int wy = 512;
    put (*wGain, 34, wy + 44, 92, 130);
    heater.setBounds (178, 544, 180, 108);
    put (*warmth, 218, wy + 150, 40, 100);
    vu.setBounds (372, 544, 256, 150);
    wOn->setBounds (372, wy + 190, 100, 26);
    wMode->setBounds (504, wy + 190, 124, 26);
    wMeter->setBounds (644, wy + 44, 156, 26);
    put (*emph, 644, wy + 92, 40, 78);
    put (*wMix, 722, wy + 92, 40, 78);
    put (*peak, 816, wy + 44, 92, 150);

    // the leveler's grey hammertone plate, drawn once
    warmerPlate = Image (Image::ARGB, 960, 236, true);
    Graphics g (warmerPlate);
    const auto r = Rectangle<float> (0, 0, 960, 236);
    g.setGradientFill (ColourGradient (Colour (0xffa9adb0), 0, 0, Colour (0xff7d8184), 0, 236, false));
    g.fillRoundedRectangle (r, 8.0f);
    Random rnd (2026);
    for (int i = 0; i < 960 * 236 / 50; ++i)
    {
        const float d = 5.0f + rnd.nextFloat() * 9.0f, x = rnd.nextFloat() * 960.0f, yy = rnd.nextFloat() * 236.0f;
        g.setColour (Colours::black.withAlpha (0.05f + rnd.nextFloat() * 0.04f));
        g.fillEllipse (x - d * 0.5f + 0.8f, yy - d * 0.5f + 0.8f, d, d);
        g.setColour (Colours::white.withAlpha (0.06f + rnd.nextFloat() * 0.05f));
        g.fillEllipse (x - d * 0.5f - 0.6f, yy - d * 0.5f - 0.6f, d * 0.8f, d * 0.8f);
    }
    g.setColour (Colours::white.withAlpha (0.5f));
    g.drawHorizontalLine (1, 6.0f, 954.0f);
    g.setColour (Colour (0xff5b6064));
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
}

void ZhugEditor::tick()
{
    curve.repaint();
    bands.repaint();
    scope.repaint();
    heater.advance (1.0f / 30.0f);
    vu.glow = zp.v ("wOn") > 0.5f ? zp.v ("warm") * 0.01f : 0.0f;
    vu.advance (1.0f / 30.0f);
    const bool pilot = zp.v ("wOn") > 0.5f;
    if (pilot != pilotShown) { pilotShown = pilot; repaint (472, 701, 28, 28); }
    for (auto* k : { wGain, warmth, emph, wMix, peak })
        k->setAlpha (pilot ? 1.0f : 0.75f);
    const bool on = zp.v ("mb") > 0.5f;
    for (auto* k : { lowd, midd, highd, xlow, xhigh })
        k->setAlpha (on ? 1.0f : 0.4f);
}

void ZhugEditor::paintExtras (Graphics& g)
{
    // brass bezels around the three windows
    for (auto* c : { (Component*) &curve, (Component*) &bands, (Component*) &scope })
    {
        const auto r = c->getBounds().toFloat();
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.expanded (5.0f).translated (0, 2.0f), 12.0f);
        g.setColour (Colour (0xff4a3a1c));
        g.fillRoundedRectangle (r.expanded (5.0f), 12.0f);
        g.setGradientFill (ColourGradient (Colour (0xffd8b46a), 0, r.getY() - 4, Colour (0xff8a6a30), 0, r.getBottom() + 4, false));
        g.fillRoundedRectangle (r.expanded (4.0f), 11.0f);
    }

    // SKAZI WARMER
    g.setColour (Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (20.0f, 516.0f, 960.0f, 236.0f, 8.0f);
    g.drawImageAt (warmerPlate, 20, 512);
    skin::engraveAt (g, "SKAZI WARMER", 36.0f, 535.0f, skin::titleFontForCap (11.0f).withExtraKerningFactor (0.12f), kInk);
    g.setColour (Colour (0xff3a3f43));
    g.setFont (skin::font (10.0f).withExtraKerningFactor (0.24f));
    g.drawText (String::fromUTF8 ("OPTO LEVELING AMPLIFIER \xc2\xb7 TUBE HEATED"), 170, 523, 420, 14, Justification::left);
    g.setColour (kInk);
    g.drawText ("METER", 644, 540, 156, 14, Justification::centred);

    for (auto* c : { (Component*) &heater, (Component*) &vu })
    {
        const auto r = c->getBounds().toFloat();
        g.setColour (Colour (0xff4a4f53));
        g.fillRoundedRectangle (r.expanded (4.0f), c == &vu ? 9.0f : 11.0f);
        g.setGradientFill (ColourGradient (Colour (0xffe4e7e9), 0, r.getY() - 3, Colour (0xff9ea3a7), 0, r.getBottom() + 3, false));
        g.fillRoundedRectangle (r.expanded (3.0f), c == &vu ? 8.0f : 10.0f);
    }

    // pilot lamp
    const Rectangle<float> lamp (479.0f, 708.0f, 14.0f, 14.0f);
    if (pilotShown)
    {
        g.setColour (Colour (255, 50, 30).withAlpha (0.35f));
        g.fillEllipse (lamp.expanded (6.0f));
    }
    g.setColour (Colour (0xff4a4f53));
    g.fillEllipse (lamp.expanded (3.0f));
    g.setColour (Colour (0xffb9bdc0));
    g.fillEllipse (lamp.expanded (2.0f));
    g.setGradientFill (ColourGradient (pilotShown ? Colour (0xffffb0a0) : Colour (0xff6a2018), lamp.getCentreX() - 2, lamp.getCentreY() - 3,
                                       pilotShown ? Colour (0xffff3b2a) : Colour (0xff4a1410), lamp.getRight(), lamp.getBottom(), true));
    g.fillEllipse (lamp);
}
