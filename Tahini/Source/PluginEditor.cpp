#include "PluginEditor.h"

using namespace juce;
using namespace tahini;

namespace
{
    const char* tapIds[kTaps] = { "tap1", "tap2", "tap3", "tap4", "tap5", "tap6", "tap7", "tap8",
                                  "tap9", "tap10", "tap11", "tap12", "tap13", "tap14", "tap15", "tap16" };

    // The tail shapes on the SHAPES menu and right-click: 16 levels, 0..1
    struct Shape { const char* name; std::array<float, kTaps> v; };
    const std::vector<Shape>& shapes()
    {
        static const std::vector<Shape> s = [] {
            std::vector<Shape> l;
            auto add = [&l] (const char* n, std::function<float (int)> f)
            {
                Shape sh { n, {} };
                for (int k = 0; k < kTaps; ++k) sh.v[(size_t) k] = jlimit (0.0f, 1.0f, f (k));
                l.push_back (sh);
            };
            add ("Fade", [] (int k) { return k < 10 ? (float) std::pow (0.72, k) : 0.0f; });
            add ("Long fade", [] (int k) { return (float) std::pow (0.84, k); });
            add ("Swell into the drop", [] (int k) { return k < 8 ? 0.15f + 0.85f * std::pow (k / 7.0f, 1.6f) : 0.0f; });
            add ("Bloom (up, then away)", [] (int k) { return k < 12 ? std::sin (MathConstants<float>::pi * (k + 1) / 13.0f) * (k < 6 ? 1.0f : 0.9f) : 0.0f; });
            add ("Bounce", [] (int k) { return (k % 2 == 0 ? 1.0f : 0.35f) * (float) std::pow (0.86, k); });
            add ("Gate (on, off)", [] (int k) { return k < 12 ? (k % 2 == 0 ? 0.85f : 0.0f) : 0.0f; });
            add ("Psy gallop (1 . 1 1)", [] (int k) { return k < 12 ? ((k % 4 == 1) ? 0.0f : 0.9f * (float) std::pow (0.9, k)) : 0.0f; });
            add ("Late bloom", [] (int k) { return k < 3 ? 0.0f : (k < 13 ? 0.9f * (float) std::pow (0.82, k - 3) : 0.0f); });
            add ("Stairs down", [] (int k) { return k < 12 ? 1.0f - (k / 3) * 0.25f : 0.0f; });
            add ("Flat (no decay)", [] (int k) { return k < 8 ? 0.7f : 0.0f; });
            add ("Single slap", [] (int k) { return k == 0 ? 1.0f : 0.0f; });
            return l;
        }();
        return s;
    }

    String timeText (const Settings& s)
    {
        if (s.sync) return skazi::noteLengthNames()[s.time];
        return s.timeMs >= 1000.0f ? String (s.timeMs * 0.001f, 2) + " s" : String (roundToInt (s.timeMs)) + " ms";
    }
}

//==============================================================================
TahiniDisplay::Geometry TahiniDisplay::geometry() const
{
    Geometry g;
    const auto b = getLocalBounds().toFloat();
    g.in = b.reduced (7.0f);
    const auto s = proc.settings();
    g.echoSec = echoSeconds (s, proc.engine.uiBpm.load());
    g.span = s.draw ? jlimit (1.0, 17.0, g.echoSec * (kTaps + 0.7))
                    : jlimit (2.0, 12.0, jmax (g.echoSec * 9.0, (double) jmin (s.decay, 8.0f) + s.predelayMs * 0.001));
    g.mid = g.in.getCentreY() + 6.0f;
    g.full = g.in.getHeight() * 0.38f;
    return g;
}

int TahiniDisplay::tapAt (float x) const
{
    const auto g = geometry();
    const double t = (x - g.in.getX()) / g.in.getWidth() * g.span;
    const double sw = 0.5 * proc.settings().swing;
    int best = -1; double dist = g.echoSec * 0.5;
    for (int k = 0; k < kTaps; ++k)
    {
        const double tk = g.echoSec * (k + 1 + ((k & 1) == 0 ? sw : 0.0));
        if (tk < 16.9 && std::abs (tk - t) < dist) { dist = std::abs (tk - t); best = k; }
    }
    return best;
}

void TahiniDisplay::setTap (int k, float level)
{
    if (auto* p = proc.apvts.getParameter (tapIds[k]))
        p->setValueNotifyingHost (p->convertTo0to1 (jlimit (0.0f, 1.0f, level) * 100.0f));
}

void TahiniDisplay::drawAt (Point<float> p)
{
    const auto g = geometry();
    const int k = tapAt (p.x);
    if (k < 0) return;
    const float level = jlimit (0.0f, 1.0f, std::abs (p.y - g.mid) / g.full);
    // a fast drag skips repeats: fill the ones in between on a straight line
    if (lastTap >= 0 && std::abs (k - lastTap) > 1)
    {
        const int dir = k > lastTap ? 1 : -1;
        for (int j = lastTap + dir; j != k; j += dir)
            setTap (j, lastLevel + (level - lastLevel) * (float) (j - lastTap) / (float) (k - lastTap));
    }
    setTap (k, level);
    lastTap = k; lastLevel = level;
    repaint();
}

void TahiniDisplay::mouseDown (const MouseEvent& e)
{
    if (! proc.settings().draw) return;
    if (e.mods.isPopupMenu()) { showShapes(); return; }
    proc.undo.beginNewTransaction();
    lastTap = -1;
    drawAt (e.position);
}

void TahiniDisplay::mouseDrag (const MouseEvent& e)
{
    if (proc.settings().draw && ! e.mods.isPopupMenu()) drawAt (e.position);
}

void TahiniDisplay::mouseMove (const MouseEvent& e)
{
    const int k = proc.settings().draw ? tapAt (e.position.x) : -1;
    if (k != hoverTap) { hoverTap = k; repaint(); }
    setMouseCursor (k >= 0 ? MouseCursor::CrosshairCursor : MouseCursor::NormalCursor);
}

void TahiniDisplay::applyShape (int shape)
{
    if (shape < 0 || shape >= (int) shapes().size()) return;
    proc.undo.beginNewTransaction();
    for (int k = 0; k < kTaps; ++k) setTap (k, shapes()[(size_t) shape].v[(size_t) k]);
    if (auto* d = proc.apvts.getParameter ("tdraw")) d->setValueNotifyingHost (1.0f);
    repaint();
}

void TahiniDisplay::showShapes()
{
    PopupMenu m;
    m.addSectionHeader ("TAIL SHAPES");
    for (int i = 0; i < (int) shapes().size(); ++i) m.addItem (i + 1, shapes()[(size_t) i].name);
    m.addSeparator();
    m.addItem (100, "Random tail");
    m.addItem (101, "Copy from FEEDBACK");
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                     [safe = Component::SafePointer<TahiniDisplay> (this)] (int r)
                     {
                         if (safe == nullptr || r == 0) return;
                         auto& self = *safe;
                         if (r <= (int) shapes().size()) { self.applyShape (r - 1); return; }
                         self.proc.undo.beginNewTransaction();
                         if (r == 100)
                         {
                             Random rnd;
                             float lvl = 0.6f + 0.4f * rnd.nextFloat();
                             const int len = 4 + rnd.nextInt (12);
                             for (int k = 0; k < kTaps; ++k)
                             {
                                 self.setTap (k, k < len && rnd.nextFloat() > 0.2f ? lvl : 0.0f);
                                 lvl = jlimit (0.05f, 1.0f, lvl * (0.7f + 0.45f * rnd.nextFloat()));
                             }
                         }
                         else
                         {
                             const float fbk = self.proc.settings().feedback;
                             for (int k = 0; k < kTaps; ++k) self.setTap (k, (float) std::pow (fbk, k));
                         }
                         if (auto* d = self.proc.apvts.getParameter ("tdraw")) d->setValueNotifyingHost (1.0f);
                         self.repaint();
                     });
}

void TahiniDisplay::paint (Graphics& g)
{
    namespace c = tahini::ui;
    const auto geo = geometry();
    auto b = getLocalBounds().toFloat();
    skin::drawInsetPanel (g, b, 6.0f);
    const auto in = geo.in;
    g.setGradientFill (ColourGradient (c::glass.brighter (0.06f), in.getX(), in.getY(), c::glass, in.getX(), in.getBottom(), false));
    g.fillRoundedRectangle (in, 4.0f);

    const auto s = proc.settings();
    const double bpm = proc.engine.uiBpm.load();
    const double echoSec = geo.echoSec, span = geo.span;
    auto X = [&] (double sec) { return in.getX() + (float) (sec / span) * in.getWidth(); };
    const float mid = geo.mid, full = geo.full;

    // time grid every beat, brighter every bar
    const double beat = 60.0 / bpm;
    int n = 0;
    for (double t = 0; t <= span && n < 400; t += beat, ++n)
    {
        g.setColour (c::grid.withAlpha (n % 4 == 0 ? 0.11f : 0.045f));
        g.drawVerticalLine ((int) X (t), in.getY() + 26.0f, in.getBottom());
    }
    g.setColour (c::grid.withAlpha (0.14f));
    g.drawHorizontalLine ((int) mid, in.getX(), in.getRight());

    // reverb tail: pre-delay, then -60 dB over DECAY
    if (s.reverbMix > 0.0f)
    {
        auto amp = [&] (double t)
        {
            const double pre = s.predelayMs * 0.001;
            if (t <= pre) return 0.0f;
            const double tt = t - pre;
            return (float) (std::min (1.0, tt / 0.05) * (s.freeze ? 1.0 : std::pow (10.0, -3.0 * tt / s.decay)));
        };
        Path tail;
        tail.startNewSubPath (in.getX(), mid);
        for (int x = 0; x <= (int) in.getWidth(); x += 2)
            tail.lineTo (in.getX() + x, mid - amp (span * x / in.getWidth()) * s.reverbMix * full);
        tail.lineTo (in.getRight(), mid);
        for (int x = (int) in.getWidth(); x >= 0; x -= 2)
            tail.lineTo (in.getX() + x, mid + amp (span * x / in.getWidth()) * s.reverbMix * full);
        tail.closeSubPath();
        g.setGradientFill (ColourGradient (c::zaatar.withAlpha (0.24f), in.getX(), mid - full, c::zaatar.withAlpha (0.06f), in.getX(), mid, true));
        g.fillPath (tail);
        g.setColour (c::zaatar.withAlpha (0.65f));
        g.strokePath (tail, PathStrokeType (1.1f));
    }

    // echo taps: ping-pong alternates sides, DUAL puts the right side at 3/4, MULTI-TAP adds the in-between heads
    auto bar = [&] (double t, float h, bool up, Colour col, float w = 3.0f)
    {
        if (t > span || h < 0.5f) return;
        const float x = X (t);
        g.setColour (col.withAlpha (0.18f));
        if (up) g.fillRect (x - 4.5f, mid - h, 9.0f, h); else g.fillRect (x - 4.5f, mid, 9.0f, h);
        g.setColour (col);
        if (up) g.fillRect (x - w * 0.5f, mid - h, w, h); else g.fillRect (x - w * 0.5f, mid, w, h);
    };
    bar (0.0, 0.9f * full, true, c::cream);
    bar (0.0, 0.9f * full, false, c::cream);

    if (s.draw)
    {
        // the drawn tail: every repeat a handle, the shape traced over the tops
        Path shapeUp;
        bool started = false;
        for (int k = 0; k < kTaps; ++k)
        {
            const double t = echoSec * (k + 1 + ((k & 1) == 0 ? 0.5 * s.swing : 0.0));   // SWING: odd repeats late
            if (t > 16.9 || t > span) break;
            const float lvl = s.taps[(size_t) k], h = lvl * full;
            const float x = X (t);
            const bool hot = k == hoverTap;
            const Colour col = hot ? c::sesame : c::paprika;
            g.setColour (c::grid.withAlpha (hot ? 0.16f : 0.07f));
            g.drawVerticalLine ((int) x, mid - full, mid + full);
            // drawn bars are mirrored so the handle always sits on top; PING-PONG marks the side under each one
            const float hh = h;
            const bool right = s.mode == PingPong && (k & 1) == 1;
            const Colour side = right && ! hot ? c::sesame.withMultipliedBrightness (0.9f) : col;
            bar (t, hh, true, side, 4.0f);
            bar (t, hh * 0.55f, false, side.withMultipliedAlpha (0.55f), 4.0f);
            if (s.mode == Dual) bar (echoSec * 0.75 * (k + 1), hh * 0.55f, false, c::sesame.withMultipliedAlpha (0.6f), 2.0f);
            if (s.mode == PingPong)
            {
                g.setFont (skin::monoFont (9.0f));
                g.setColour (c::dim);
                g.drawText (right ? "R" : "L", Rectangle<float> (x - 6, mid + full * 0.62f, 12, 10), Justification::centred);
            }
            const float hy = mid - hh;
            g.setColour (lvl > 0.0005f ? c::cream : c::dim);
            g.fillEllipse (x - 3.5f, hy - 3.5f, 7.0f, 7.0f);
            g.setColour (c::glass);
            g.fillEllipse (x - 1.5f, hy - 1.5f, 3.0f, 3.0f);
            if (! started) { shapeUp.startNewSubPath (x, hy); started = true; } else shapeUp.lineTo (x, hy);
            if (hot)
            {
                g.setFont (skin::monoFont (10.0f));
                g.setColour (c::sesame);
                g.drawText (String (k + 1) + ": " + String (roundToInt (lvl * 100)) + "%", Rectangle<float> (x - 40, mid + full + 2.0f, 80, 12), Justification::centred);
            }
        }
        g.setColour (c::cream.withAlpha (0.45f));
        g.strokePath (shapeUp, PathStrokeType (1.0f, PathStrokeType::curved), AffineTransform());
    }
    else
    {
        float amp = 1.0f;
        for (int k = 1; k < 40; ++k)
        {
            if (echoSec * (k - 1) > span || amp < 0.01f) break;
            const float h = amp * s.delayMix * full;
            const double t = echoSec * (k + (k % 2 == 1 ? 0.5 * s.swing : 0.0));          // SWING: odd repeats late
            if (s.mode == PingPong) bar (t, h, k % 2 == 1, c::paprika);
            else if (s.mode == Dual) { bar (t, h, true, c::paprika); bar (t * 0.75, h, false, c::paprika); }
            else
            {
                bar (t, h, true, c::paprika);
                bar (t, h, false, c::paprika);
                if (s.mode == MultiTap)
                {
                    const Colour sub = c::sesame.withMultipliedBrightness (0.85f);
                    bar (t - echoSec * 0.75, h * 0.3f, true, sub);
                    bar (t - echoSec * 0.5, h * 0.45f, false, sub);
                    bar (t - echoSec * 0.25, h * 0.55f, true, sub);
                }
            }
            amp *= s.hold ? 1.0f : jmin (1.0f, s.feedback + s.swell * 0.3f);
        }
    }

    // scrolling wet level
    Path trace;
    for (size_t i = 0; i < history.size(); ++i)
    {
        const float x = in.getX() + in.getWidth() * i / (history.size() - 1);
        const float y = in.getBottom() - 4.0f - jmin (1.0f, history[i] * 2.0f) * in.getHeight() * 0.22f;
        if (i == 0) trace.startNewSubPath (x, y); else trace.lineTo (x, y);
    }
    g.setColour (c::sesame.withAlpha (0.4f));
    g.strokePath (trace, PathStrokeType (1.1f));

    g.setFont (skin::monoFont (10.0f));
    g.setColour (c::dim);
    g.drawText ("L", (int) in.getX() + 6, (int) (mid - full), 12, 12, Justification::left);
    g.drawText ("R", (int) in.getX() + 6, (int) (mid + full) - 12, 12, 12, Justification::left);

    // the status line: what you hear, in one row
    static const char* modes[] = { "PING-PONG", "STEREO", "TAPE", "DIGITAL", "BBD", "MULTI-TAP", "DUAL" };
    static const char* drives[] = { "TAPE", "TUBE", "FUZZ", "CRUSH" };
    const String dot = String::fromUTF8 ("  \xc2\xb7  ");
    String info = "DELAY " + timeText (s) + " " + modes[s.mode] + dot;
    info << (s.sync ? String ("SYNC ") + String (bpm, 1) + " BPM" : String ("FREE")) << dot;
    info << (s.draw ? String ("TAIL DRAWN") : "FB " + String (roundToInt (s.feedback * 100)) + "%");
    if (s.hold) info << dot << "HOLD";
    if (s.swing > 0.005f) info << dot << "SWING " << roundToInt (s.swing * 100) << "%";
    if (std::abs (s.feelMs) >= 0.5f) info << dot << "FEEL " << (s.feelMs > 0 ? "+" : "") << String (s.feelMs, 1) << " ms";
    if (s.swell > 0.005f) info << dot << "SWELL " << roundToInt (s.swell * 100) << "%";
    if (s.diffusion > 0.005f) info << dot << "DIFF " << roundToInt (s.diffusion * 100) << "%";
    if (s.throwOnly) info << dot << (s.throwOn ? "THROWING" : "THROW ONLY");
    info << dot << "REVERB " << (s.freeze ? String ("FROZEN") : String (s.decay, 1) + " s") << dot << "DUCK " << roundToInt (s.duck * 100) << "%";
    if (s.drive > 0.005f && (s.driveType != DriveTape || s.drive > 0.3f)) info << dot << drives[jlimit (0, 3, s.driveType)] << " " << roundToInt (s.drive * 100) << "%";
    const float st = s.pitchSnap ? (float) roundToInt (s.pitch) : s.pitch;
    if (std::abs (st) >= 0.05f)
        info << dot << (s.pitchMix < 0.99f ? "SHIMMER " : "PITCH ") << (st > 0 ? "+" : "") << (s.pitchSnap ? String (roundToInt (st)) : String (st, 2)) << " st";
    if (s.reverse > 0.01f) info << dot << "REVERSE";
    if (s.tapeStop > 0.01f) info << dot << "TAPE STOPS";
    g.setFont (skin::monoFont (11.0f));
    g.setColour (c::sesame);
    g.drawText (info, Rectangle<float> (in.getX() + 10, in.getY() + 7, in.getWidth() - 190, 14), Justification::left, true);
    if (s.draw && hoverTap < 0)
    {
        g.setFont (skin::font (9.0f));
        g.setColour (c::dim);
        g.drawText (String::fromUTF8 ("DRAG OVER THE REPEATS TO DRAW THE TAIL  \xc2\xb7  RIGHT-CLICK FOR SHAPES"),
                    Rectangle<float> (in.getX(), in.getBottom() - 15, in.getWidth() - 10, 12), Justification::right);
    }
}

void FilterCurve::paint (Graphics& g)
{
    namespace c = tahini::ui;
    auto b = getLocalBounds().toFloat();
    skin::drawInsetPanel (g, b, 5.0f);
    auto in = b.reduced (5.0f);
    g.setColour (c::glass);
    g.fillRoundedRectangle (in, 3.0f);

    const auto s = proc.settings();
    constexpr double top = 15.0, bottom = -30.0;
    auto X = [&] (double hz) { return in.getX() + (float) (std::log (hz / 20.0) / std::log (1000.0)) * in.getWidth(); };
    auto Y = [&] (double db) { return in.getY() + (float) ((top - jlimit (bottom, top, db)) / (top - bottom)) * in.getHeight(); };
    g.setColour (c::grid.withAlpha (0.07f));
    for (double hz : { 100.0, 1000.0, 10000.0 }) g.drawVerticalLine ((int) X (hz), in.getY(), in.getBottom());
    g.setColour (c::grid.withAlpha (0.15f));
    g.drawHorizontalLine ((int) Y (0.0), in.getX(), in.getRight());

    // repeat 1 bright, repeats 2-4 fading: the filters act again on every trip
    for (int rep = 4; rep >= 1; --rep)
    {
        Path p;
        for (int x = 0; x <= (int) in.getWidth(); ++x)
        {
            const double hz = 20.0 * std::pow (1000.0, x / in.getWidth());
            const float y = Y (rep * 20.0 * std::log10 (std::max (1.0e-6, echoFilterGain (s, hz))));
            if (x == 0) p.startNewSubPath (in.getX() + x, y); else p.lineTo (in.getX() + x, y);
        }
        g.setColour (c::paprika.withAlpha (rep == 1 ? 1.0f : 0.45f / rep));
        g.strokePath (p, PathStrokeType (rep == 1 ? 1.6f : 1.0f));
    }
    g.setFont (skin::monoFont (9.5f));
    g.setColour (c::dim);
    g.drawText ("REPEATS 1-4", in.reduced (4.0f, 2.0f), Justification::topRight);
}

//==============================================================================
TahiniEditor::TahiniEditor (TahiniProcessor& p)
    : EditorBase (p, "TAH", "INI", String::fromUTF8 ("SPACE DELAY + REVERB  \xc2\xb7  BY ASHER SWISSA"),
                  String::fromUTF8 ("TAHINI v1.3  \xc2\xb7  GROOVE  \xc2\xb7  DUB  \xc2\xb7  TAIL DRAW  \xc2\xb7  VST3 / AU")),
      tp (p), display (p), curve (p)
{
    namespace c = tahini::ui;
    // stone-ground sesame enamel, espresso panels with brass edges, chrome knobs, paprika lamps
    auto& t = skin::theme();
    t.face = skin::Theme::Face::Enamel; t.hardware = true; t.hammertone = false;
    t.faceTop = Colour (0xffdcc8a0); t.faceBottom = Colour (0xffc9b186); t.faceGrain = 0.07f; t.faceShade = 0.16f;
    t.trim = Colour (0xffc9a15a); t.trim2 = Colour (0xff7d5f2c); t.chromeRuleY = 60;
    t.knob = skin::Theme::KnobStyle::Chrome; t.tick = Colour (0xffc9b38c);
    t.panelTop = Colour (0xff2b221c); t.panelBottom = Colour (0xff1e1814); t.panelEdge = Colour (0xff9a7a4c); t.panelHairline = Colour (0xff3b3028);
    t.panelCorner = 8.0f; t.panelInset = true;
    t.panelTitle = Colour (0xffeedcb6); t.bigPanelTitles = true;
    t.title1 = Colour (0xff2a1c12); t.title2 = Colour (0xffcc3a20); t.subtitle = Colour (0xff5a4530); t.footerInk = Colour (0xff5a4530);
    t.titleCap = 29.0f; t.titleBaseline = 38.0f; t.engraveLight = true;
    t.label = Colour (0xffd8c39b); t.caption = Colour (0xffa08a66); t.valueText = Colour (0xfff4e6c6); t.monoReadouts = true;
    t.buttonTop = Colour (0xff3d3128); t.buttonBottom = Colour (0xff231b15); t.buttonText = Colour (0xffeedcb6); t.buttonEdge = Colour (0xff120d0a);
    t.accent = c::paprika; t.accentText = Colours::white; t.lampOff = Colour (0xff4a3a2e);
    t.lamps = true; t.filledChoices = true;
    t.meterBg = Colour (0xff0e0a08); t.meterLow = c::sesame; t.meterMid = Colour (0xffff9a3c); t.meterHigh = c::paprika;
    t.ledMeters = true;
    t.screwLight = Colour (0xfff3e2bd); t.screwDark = Colour (0xff6e5636); t.screwSlot = Colour (0xff3a2a18);
    t.screwHi = Colour (0xfffff3d6); t.screwMid = Colour (0xffc6a46a); t.screwLo = Colour (0xff6e5130);
    t.logoBezel = Colour (0xff2b221c);
    t.comboBg = Colour (0xff120d0a); t.comboText = c::sesame; t.comboEdge = Colour (0xff9a7a4c);
    t.footerRight = String::fromUTF8 ("SKAZI  \xc2\xb7  STONE GROUND");
    applyTheme();

    addAndMakeVisible (display);
    addAndMakeVisible (curve);
    const auto red = c::paprika, green = c::zaatar, gold = c::sesame;
    modeRow = &addChoiceRow ("dmode");
    timeBox = &addCombo ("dtime");
    freeze = &addToggle ("freeze", "FREEZE");
    freeze->setTooltip ("Hold the reverb tail forever");
    dry = &addToggle ("dry", "DRY");
    dry->setTooltip ("Turn off to use TAHINI on a send (wet only)");
    sync = &addToggle ("sync", "SYNC");
    sync->setTooltip ("On: the echo time is a note length at your DAW's tempo, and follows it. Off: set the time in ms");
    msTime = &addKnob ("dms", "", red, "ms", 40);
    msTime->slider.setTooltip ("Free echo time in ms (SYNC off)");
    drawBtn = &addToggle ("tdraw", "TAIL DRAW");
    drawBtn->setTooltip ("Draw the tail yourself: a level for each of 16 repeats instead of FEEDBACK. Swell into a drop, bounce, gate...");
    addAndMakeVisible (shapesBtn);
    shapesBtn.setTooltip ("Ready-made tail shapes (also on right-click in the screen)");
    shapesBtn.onClick = [this] { display.showShapes(); };

    fb = &addKnob ("fb", "FEEDBACK", red, "%", 66);

    // echo filters
    locut = &addKnob ("locut", "LOW CUT", red, "Hz", 40);
    hpres = &addKnob ("hpres", "RESO", red, "%", 40);
    hicut = &addKnob ("hicut", "HIGH CUT", red, "Hz", 40);
    lpres = &addKnob ("lpres", "RESO", red, "%", 40);
    locut->slider.setTooltip ("Low cut on the echoes, inside the loop: every repeat gets thinner");
    hicut->slider.setTooltip ("High cut on the echoes, inside the loop: every repeat gets darker");

    // drive
    distRow = &addChoiceRow ("dist", {}, gold);
    drive = &addKnob ("ddrive", "DRIVE", gold, "%", 56);
    drive->slider.setTooltip ("Distortion on the echoes, inside the loop: each pass grinds more. TAPE soft, TUBE warm and lopsided, FUZZ hard, CRUSH bits + sample rate");

    // pitch
    pitch = &addKnob ("pitch", "PITCH", c::rose, "st", 56);
    pmix = &addKnob ("pmix", "BLEND", c::rose, "%", 40);
    snap = &addToggle ("psnap", "SNAP");
    pitch->slider.setTooltip ("Every echo is shifted again: + spirals up, - spirals down (up to 2 octaves). With TAIL DRAW it moves the whole tail");
    pmix->slider.setTooltip ("100% = full spiral. Lower keeps the unshifted echo too: at +12 the octaves stack up (shimmer)");
    snap->setTooltip ("On: whole semitones. Off: free pitch for detune smears");

    // tape FX
    wow = &addKnob ("wow", "WOW", gold, "%", 32);
    age = &addKnob ("age", "AGE", gold, "%", 32);
    reverse = &addKnob ("reverse", "REVERSE", c::rose, "%", 32);
    tstop = &addKnob ("tstop", "TAPE STOP", c::cream, "%", 32);
    reverse->slider.setTooltip ("Blend in echoes played backwards");
    tstop->slider.setTooltip ("How often the tape drags to a halt and spins back up");
    age->slider.setTooltip ("Old tape: hiss, dropouts, extra wobble and a darker sound");
    size = &addKnob ("size", "SIZE", green, "%", 66);
    decay = &addKnob ("decay", "DECAY", green, "s", 32);
    predelay = &addKnob ("predelay", "PRE-DELAY", green, "ms", 32);
    damp = &addKnob ("damp", "DAMP", green, "%", 32);
    width = &addKnob ("width", "WIDTH", green, "%", 32);
    duck = &addKnob ("duck", "AMOUNT", c::cream, "%", 40);
    duckrel = &addKnob ("duckrel", "RELEASE", c::cream, "ms", 40);
    dmix = &addKnob ("dmix", "DELAY", red, "%", 36);
    rmix = &addKnob ("rmix", "REVERB", green, "%", 36);
    gain = &addKnob ("gain", "GAIN", c::cream, "dB", 36);
    outMeter = &addMeter (p.engine.uiOut);
    duckMeter = &addMeter (p.engine.uiDuck, true);
    duck->slider.setTooltip ("Pushes the echoes and reverb down while you play, so they swell in the gaps");

    // 1.3: GROOVE + DUB
    swing = &addKnob ("swing", "SWING", gold, "%", 40);
    swing->slider.setTooltip ("Pushes every other repeat late: 66% = triplet swing. The repeats stay on the beat in between");
    feel = &addKnob ("feel", "FEEL", gold, "ms", 40);
    feel->slider.setTooltip ("Every repeat a little ahead of (-) or behind (+) the beat");
    diffusion = &addKnob ("diff", "DIFFUSION", green, "%", 40);
    diffusion->slider.setTooltip ("Smears each repeat a little more than the last, from crisp echoes into a wash");
    swell = &addKnob ("swell", "DUB SWELL", red, "%", 40);
    swell->slider.setTooltip ("Feedback past 100%: the echoes grow instead of fading; a soft limiter in the loop keeps them in check");
    hold = &addToggle ("hold", "HOLD");
    hold->setTooltip ("Loops what is on the tape now, for ever, and lets no new sound in");
    throwOnly = &addToggle ("thonly", "THROW ONLY");
    throwOnly->setTooltip ("The delay only hears what you throw into it with THROW; the tail carries on");
    if (auto* tpParam = dynamic_cast<RangedAudioParameter*> (p.apvts.getParameter ("throw")))
    {
        throwBtn = std::make_unique<ThrowButton> (*tpParam);
        throwBtn->setClickingTogglesState (false);
        throwBtn->setTooltip ("Hold to send into the delay (dub throw). With THROW ONLY, nothing else goes in");
        throwBtn->setColour (TextButton::buttonOnColourId, c::paprika);
        addAndMakeVisible (*throwBtn);
    }

    setSize (1000, 812);
    tick();
}

void TahiniEditor::layout()
{
    display.setBounds (20, 68, 960, 196);
    drawBtn->setBounds (790, 79, 92, 20);
    shapesBtn.setBounds (888, 79, 82, 20);

    panel ({ 20, 272, 960, 36 }, "TYPE");
    modeRow->setBounds (84, 279, 888, 22);

    // GROOVE + DUB
    const int gy = 316, gh = 84;
    panel ({ 20, gy, 300, gh }, "GROOVE");
    put (*swing, 140, gy + 12, 40, 66);
    put (*feel, 230, gy + 12, 40, 66);
    panel ({ 328, gy, 652, gh }, "DUB");
    put (*diffusion, 410, gy + 12, 40, 66);
    put (*swell, 494, gy + 12, 40, 66);
    hold->setBounds (580, gy + 30, 84, 24);
    if (throwBtn != nullptr) throwBtn->setBounds (690, gy + 20, 140, 44);
    throwOnly->setBounds (848, gy + 30, 120, 24);

    // echo FX: everything here acts on the repeats, inside the feedback loop
    const int fy = 316 + 92, fh = 150;
    panel ({ 20, fy, 440, fh }, "ECHO FILTER");
    curve.setBounds (30, fy + 30, 180, 110);
    int kx = 216;
    for (auto* k : { locut, hpres, hicut, lpres })
    {
        put (*k, kx, fy + 46, 40, 60);
        kx += 60;
    }

    panel ({ 468, fy, 250, fh }, "ECHO DRIVE");
    distRow->setBounds (478, fy + 32, 230, 22);
    put (*drive, 548, fy + 60, 56, 90);

    panel ({ 726, fy, 254, fh }, "ECHO PITCH");
    put (*pitch, 740, fy + 40, 56, 84);
    put (*pmix, 832, fy + 46, 40, 64);
    snap->setBounds (906, fy + 70, 58, 22);

    const int y = 474 + 92, h = 196;
    panel ({ 20, y, 336, h }, "DELAY");
    sync->setBounds (32, y + 34, 84, 20);
    label ({ 32, y + 66, 84, 12 }, "TIME");
    timeBox->setBounds (32, y + 80, 84, 24);
    put (*msTime, 54, y + 80, 40, 56);
    put (*fb, 122, y + 40, 66, 90);
    label ({ 236, y + 8, 100, 12 }, "TAPE FX");
    put (*wow, 228, y + 30, 32, 56);
    put (*age, 290, y + 30, 32, 56);
    put (*reverse, 228, y + 110, 32, 56);
    put (*tstop, 290, y + 110, 32, 56);

    panel ({ 364, y, 300, h }, "REVERB");
    freeze->setBounds (452, y + 6, 70, 20);
    put (*size, 372, y + 40, 66, 90);
    put (*decay, 470, y + 34, 32, 60);
    put (*predelay, 536, y + 34, 32, 64);
    put (*damp, 470, y + 112, 32, 60);
    put (*width, 536, y + 112, 32, 64);

    panel ({ 672, y, 130, h }, "DUCK");
    put (*duck, 678, y + 32, 40, 56);
    put (*duckrel, 678, y + 112, 40, 56);
    duckMeter->setBounds (774, y + 36, 12, 140);

    panel ({ 810, y, 170, h }, "MIX");
    dry->setBounds (870, y + 6, 46, 20);
    put (*dmix, 814, y + 34, 36, 58);
    put (*rmix, 872, y + 34, 36, 58);
    put (*gain, 842, y + 112, 36, 58);
    outMeter->setBounds (950, y + 36, 12, 140);
}

void TahiniEditor::tick()
{
    const auto s = tp.settings();
    // SYNC swaps the note list for the free time knob; TAIL DRAW takes over from FEEDBACK
    if (timeBox->isVisible() != s.sync || msTime->isVisible() == s.sync)
    {
        shownSync = s.sync;
        timeBox->setVisible (s.sync);
        msTime->setVisible (! s.sync);
    }
    if (s.draw != shownDraw || fb->isEnabled() == s.draw)
    {
        shownDraw = s.draw;
        fb->setEnabled (! s.draw);
        fb->setAlpha (s.draw ? 0.35f : 1.0f);
        shapesBtn.setEnabled (true);
    }
    if (throwBtn != nullptr && throwBtn->getToggleState() != s.throwOn) throwBtn->setToggleState (s.throwOn, dontSendNotification);
    display.push (tp.engine.uiWet.load());
    display.repaint();
}
