#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace skin
{
const juce::Colour red     { 0xffe10600 };
const juce::Colour red2    { 0xffff2a1f };
const juce::Colour panel   { 0xff141416 };
const juce::Colour panel2  { 0xff1b1b1e };
const juce::Colour line    { 0xff2a2a2e };
const juce::Colour textDim { 0xff8b8b92 };
const juce::Colour white   { 0xfff4f4f4 };

inline juce::Colour fxColour (int fx)
{
    static const juce::uint32 c[] = { 0xffe10600, 0xffff5a1f, 0xffffb000, 0xffff2d7a, 0xffc084fc, 0xff38bdf8,
                                      0xfff4f4f4, 0xff22e3a5, 0xffffe14d, 0xffff7ad9, 0xff7aa2ff };
    return juce::Colour (c[fx]);
}

// Per-plugin skin. Every plugin starts on the classic brushed-metal look; a plugin that wants its own
// machine sets skin::theme() at the top of its editor constructor, before it adds any control.
struct Theme
{
    enum class Face { Brushed, Enamel };
    enum class KnobStyle { Ring, Fluted, Chrome, Cream, Gold, Aviation, Military };

    Face face = Face::Brushed;
    bool hardware = false;                        // keycaps, lamps, themed panels (false = the classic SKAZI controls)
    bool hammertone = true;                       // dimpled paint on the themed panels
    juce::Colour faceTop { 0xffc4c7cb }, faceBottom { 0xffb9bdc2 };
    float faceGrain = 0.05f;                      // speckle strength for enamel faces
    juce::Colour trim { 0x00000000 };             // a metal strip along the top edge (copper, chrome...)
    juce::Colour trim2 { 0x00000000 };

    KnobStyle knob = KnobStyle::Ring;
    juce::Colour tick { 0x00000000 };             // printed scale around the knobs

    juce::Colour panelTop { 0xff111113 }, panelBottom { 0xff18181b }, panelEdge { 0x00000000 }, panelHairline { 0x00000000 };
    juce::Colour panelTitle { 0xfff4f4f4 };
    bool bigPanelTitles = false, monoPanelTitles = false;
    bool panelInset = false;                      // panels sunk into the face (shadow along the top)
    juce::Colour caption { 0x00000000 };          // small printed captions in the panels (transparent = label colour)
    juce::Colour knobRing { 0xff5a6048 };         // the thin ring around MILITARY knobs
    juce::Colour stripeA { 0x00000000 }, stripeB { 0xff151510 };   // hazard stripes along the top and bottom edge
    float faceShade = 0.3f;                       // how much darker the enamel gets towards the bottom
    int chromeRuleY = -1;                         // a chrome strip across the face at this height (-1 = none)
    int pinstripeY = -1;                          // a thin line in the trim colour that fades out at both ends
    juce::Colour frame { 0x00000000 };            // a thin frame line set 4 px in from the edge
    float panelCorner = 7.0f;
    juce::Colour lampOff { 0x00000000 };          // an unlit pilot lamp (transparent = a dark shade of the lamp colour)

    juce::Colour title1 { 0xff26282c }, title2 { 0xffe10600 }, subtitle { 0xff3b3e43 }, footerInk { 0xff4a4d52 };
    bool engraveLight = true;                     // light emboss under engraved text: right on a light face only

    juce::Colour label { 0xff8b8b92 }, valueText { 0xfff4f4f4 };

    juce::Colour buttonTop { 0xff1b1b1e }, buttonBottom { 0xff1b1b1e }, buttonText { 0xfff4f4f4 }, buttonEdge { 0xff2a2a2e };
    juce::Colour accent { 0xffe10600 }, accentText { 0xffffffff };
    bool lamps = false;                           // a small pilot lamp on every toggle
    bool filledChoices = false;                   // selected choice button filled with its colour (else outlined)

    juce::Colour meterBg { 0xff0b0b0c }, meterLow { 0xff22e3a5 }, meterMid { 0xffffe14d }, meterHigh { 0xffe10600 };
    bool ledMeters = false;

    juce::Colour screwLight { 0xfff2f3f5 }, screwDark { 0xff6b6e73 }, screwSlot { 0xff2b2c2f };   // countersink ring, slot
    juce::Colour screwHi { 0xfffbfbfc }, screwMid { 0xffc3c6cb }, screwLo { 0xff7d8086 };        // the domed head
    juce::Colour logoBezel { 0x00000000 };
    juce::Colour comboBg { 0xff0f0f10 }, comboText { 0xfff4f4f4 }, comboEdge { 0xff2a2a2e };

    float titleSize = 34.0f;                      // the big plugin name
    float titleCap = 0.0f, titleBaseline = 40.0f; // or: its capital height in pixels and where it sits
    bool monoReadouts = false;                    // values and the preset display in a typewriter face
    juce::String footerRight { "SKAZI" };
};

inline Theme& theme() { static Theme t; return t; }

inline juce::Font font (float size, bool bold = true)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font monoFont (float size)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, juce::Font::plain));
}

inline juce::Font titleFont (float size)
{
    // Impact on Mac and Windows; a condensed stand-in (or the default bold) where it is missing
    static const juce::String family = []
    {
        const auto names = juce::Font::findAllTypefaceNames();
        for (auto* f : { "Impact", "Anton", "Oswald", "Bebas Neue" })
            if (names.contains (f)) return juce::String (f);
        return juce::String();
    }();
    if (family.isEmpty()) return font (size);
    return juce::Font (juce::FontOptions (family, size, juce::Font::plain));
}

// A machined screw head: recessed hole, domed head, cross-head slot
inline void drawScrew (juce::Graphics& g, juce::Point<float> c, float r, float angle)
{
    using namespace juce;
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillEllipse (c.x - r - 1.5f, c.y - r - 0.5f, (r + 1.5f) * 2, (r + 1.5f) * 2);
    g.setGradientFill (ColourGradient (theme().screwDark, c.x, c.y - r, theme().screwLight, c.x, c.y + r, false));
    g.fillEllipse (c.x - r - 1, c.y - r - 1, (r + 1) * 2, (r + 1) * 2);

    ColourGradient head (theme().screwHi, c.x - r * 0.4f, c.y - r * 0.5f, theme().screwLo, c.x + r, c.y + r, true);
    head.addColour (0.55, theme().screwMid);
    g.setGradientFill (head);
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (Colour (0xff4a4c50).withAlpha (0.7f));
    g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 0.8f);

    for (int i = 0; i < 2; ++i)
    {
        const float a = angle + i * MathConstants<float>::halfPi;
        const auto d = Point<float> (std::cos (a), std::sin (a)) * (r * 0.72f);
        g.setColour (theme().screwSlot);
        g.drawLine ({ c - d, c + d }, r * 0.28f);
        g.setColour (Colours::white.withAlpha (0.55f));
        g.drawLine ({ c - d + Point<float> (0.6f, 0.9f), c + d + Point<float> (0.6f, 0.9f) }, 0.7f);
    }
}

// Recessed dark panel set into the metal faceplate
inline void drawInsetPanel (juce::Graphics& g, juce::Rectangle<float> r, float corner = 6.0f)
{
    using namespace juce;
    g.setColour (Colours::white.withAlpha (0.55f));                   // lower bevel catches light
    g.fillRoundedRectangle (r.translated (0, 1.5f).expanded (1.0f), corner + 1);
    g.setColour (Colours::black.withAlpha (0.55f));                   // upper bevel in shadow
    g.fillRoundedRectangle (r.translated (0, -1.0f).expanded (1.0f), corner + 1);
    g.setGradientFill (ColourGradient (Colour (0xff111113), r.getX(), r.getY(), Colour (0xff18181b), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);
    // inner shadow along the top edge
    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.6f), r.getX(), r.getY(), Colours::transparentBlack, r.getX(), r.getY() + 10, false));
    g.fillRoundedRectangle (r.withHeight (12.0f), corner);
}

// Panel set into the faceplate, in the current theme
inline void drawThemedPanel (juce::Graphics& g, juce::Rectangle<float> r, float corner = -1.0f)
{
    using namespace juce;
    const auto& t = theme();
    if (corner < 0.0f) corner = t.hardware ? t.panelCorner : 7.0f;
    if (! t.hardware) { drawInsetPanel (g, r, corner - 1.0f); return; }
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r.translated (0, 3.0f).expanded (1.0f), corner + 1);
    g.setGradientFill (ColourGradient (t.panelTop, r.getX(), r.getY(), t.panelBottom, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);
    if (t.hammertone)
    {
        // hammertone: overlapping dimples, each lit from the top left
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (r.toNearestInt());
        Random rnd ((int) (r.getX() * 31 + r.getY()));
        const int dimples = (int) (r.getWidth() * r.getHeight() / 55.0f);
        for (int i = 0; i < dimples; ++i)
        {
            const float d = 5.0f + rnd.nextFloat() * 9.0f;
            const float x = r.getX() - d * 0.5f + rnd.nextFloat() * (r.getWidth() + d), y = r.getY() - d * 0.5f + rnd.nextFloat() * (r.getHeight() + d);
            g.setColour (Colours::black.withAlpha (0.07f + rnd.nextFloat() * 0.05f));
            g.fillEllipse (x - d * 0.5f + 0.8f, y - d * 0.5f + 0.8f, d, d);
            g.setColour (Colours::white.withAlpha (0.025f + rnd.nextFloat() * 0.02f));
            g.fillEllipse (x - d * 0.5f - 0.6f, y - d * 0.5f - 0.6f, d * 0.8f, d * 0.8f);
        }
    }
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.07f), r.getX(), r.getY(), Colours::transparentWhite, r.getX(), r.getY() + 14, false));
    g.fillRoundedRectangle (r.withHeight (16.0f), corner);
    if (t.panelInset)
    {
        Graphics::ScopedSaveState ss (g);
        Path clip; clip.addRoundedRectangle (r, corner);
        g.reduceClipRegion (clip);
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.6f), 0, r.getY(), Colours::transparentBlack, 0, r.getY() + 8.0f, false));
        g.fillRect (r.withHeight (8.0f));
    }
    if (! t.panelEdge.isTransparent())   { g.setColour (t.panelEdge);     g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f); }
    if (! t.panelHairline.isTransparent()) { g.setColour (t.panelHairline); g.drawRoundedRectangle (r.reduced (2.0f), corner - 1.5f, 1.0f); }
}

// Enamel or bakelite faceplate: a vertical gradient, fine grain and a soft top light
inline juce::Image renderEnamel (int w, int h)
{
    using namespace juce;
    const auto& t = theme();
    Image img (Image::ARGB, w, h, true);
    Graphics g (img);
    g.setGradientFill (ColourGradient (t.faceTop, 0, 0, t.faceBottom, 0, (float) h, false));
    g.fillRect (0, 0, w, h);
    Random rnd (20261214);
    const int specks = (int) (w * h * t.faceGrain);
    for (int i = 0; i < specks; ++i)
    {
        g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.03f + rnd.nextFloat() * 0.05f));
        g.fillRect (rnd.nextFloat() * w, rnd.nextFloat() * h, 1.0f, 1.0f);
    }
    ColourGradient top (Colours::white.withAlpha (0.07f), 0, 0, Colours::transparentWhite, 0, h * 0.35f, false);
    g.setGradientFill (top);
    g.fillRect (0, 0, w, h);
    ColourGradient bottom (Colours::transparentBlack, 0, h * 0.6f, Colours::black.withAlpha (t.faceShade), 0, (float) h, false);
    g.setGradientFill (bottom);
    g.fillRect (0, 0, w, h);
    if (t.pinstripeY >= 0 && ! t.trim.isTransparent())
    {
        ColourGradient line (t.trim.withAlpha (0.0f), 14.0f, 0, t.trim.withAlpha (0.0f), (float) w - 14.0f, 0, false);
        line.addColour (0.2, t.trim);
        line.addColour (0.5, t.trim2.isTransparent() ? t.trim : t.trim2);
        line.addColour (0.8, t.trim);
        g.setGradientFill (line);
        g.fillRect (14, t.pinstripeY, w - 28, 1);
    }
    if (! t.frame.isTransparent())
    {
        g.setColour (t.frame);
        g.drawRect (4, 4, w - 8, h - 8, 1);
    }
    if (t.chromeRuleY >= 0)
    {
        ColourGradient rule (Colours::white, 0, (float) t.chromeRuleY, Colour (0xffe8ecee), 0, (float) t.chromeRuleY + 4.0f, false);
        rule.addColour (0.45, Colour (0xff9aa3a8));
        g.setGradientFill (rule);
        g.fillRect (0, t.chromeRuleY, w, 4);
    }
    if (! t.stripeA.isTransparent())
    {
        // diagonal hazard stripes, 6 px on top and 8 px at the bottom
        for (auto [y0, sh] : { std::pair<int, int> { 0, 6 }, { h - 8, 8 } })
        {
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (0, y0, w, sh);
            g.setColour (t.stripeB);
            g.fillRect (0, y0, w, sh);
            g.setColour (t.stripeA);
            for (int x = -24; x < w + 24; x += 24)
            {
                Path p;
                p.addQuadrilateral ((float) x, (float) (y0 + sh), (float) x + 12.0f, (float) (y0 + sh),
                                    (float) x + 12.0f + (float) sh, (float) y0, (float) x + (float) sh, (float) y0);
                g.fillPath (p);
            }
        }
    }
    if (! t.trim.isTransparent() && t.pinstripeY < 0)
    {
        ColourGradient strip (t.trim.darker (0.6f), 0, 0, t.trim.darker (0.6f), (float) w, 0, false);
        strip.addColour (0.3, t.trim.brighter (0.4f));
        strip.addColour (0.6, t.trim2.isTransparent() ? t.trim : t.trim2);
        g.setGradientFill (strip);
        g.fillRect (0, 0, w, 4);
    }
    g.setColour (Colours::black.withAlpha (0.5f));
    g.drawRect (0, 0, w, h, 2);
    return img;
}

// The title face at the size whose capitals are capPx tall
inline juce::Font titleFontForCap (float capPx)
{
    static const float capPerHeight = []
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (titleFont (100.0f), "H", 0.0f, 0.0f);
        juce::Path ink;
        ga.createPath (ink);                                  // the inked shape, not the line box
        const auto h = ink.getBounds().getHeight();
        return h > 1.0f ? h / 100.0f : 0.7f;
    }();
    return titleFont (capPx / capPerHeight);
}

// Engraved text placed on a baseline
inline void engraveAt (juce::Graphics& g, const juce::String& text, float x, float baseline, const juce::Font& f, juce::Colour ink)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, text, x, baseline);
    g.setColour (theme().engraveLight ? juce::Colours::white.withAlpha (0.65f) : juce::Colours::black.withAlpha (0.7f));
    ga.draw (g, juce::AffineTransform::translation (0.0f, 1.5f));
    g.setColour (ink);
    ga.draw (g);
}

// One hardware key (choice rows, chips): lit and filled when on, with an optional pilot lamp on the left.
// Returns the area left for the key's text.
inline juce::Rectangle<float> drawKeycap (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool hover, juce::Colour colour,
                                          bool lamp, float corner = 4.0f)
{
    using namespace juce;
    const auto& t = theme();
    const bool filled = on && t.filledChoices;
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), corner);
    if (filled) g.setGradientFill (ColourGradient (colour.brighter (0.2f), 0, r.getY(), colour.darker (0.3f), 0, r.getBottom(), false));
    else        g.setGradientFill (ColourGradient (hover ? t.buttonTop.brighter (0.12f) : t.buttonTop, 0, r.getY(), t.buttonBottom, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);
    g.setColour (Colours::white.withAlpha (filled ? 0.3f : 0.1f));
    g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 3, r.getRight() - 3);
    g.setColour (on ? colour : t.buttonEdge);
    g.drawRoundedRectangle (r, corner, on ? 1.4f : 1.0f);
    if (on && ! filled)
    {
        g.setColour (colour.withAlpha (0.16f));
        g.fillRoundedRectangle (r.reduced (1.5f), corner - 1.0f);
    }
    auto text = r;
    if (lamp && t.lamps)
    {
        const float d = 5.0f;
        const auto lc = Point<float> (r.getX() + 10.0f, r.getCentreY());
        if (on) { g.setColour ((filled ? Colours::white : colour).withAlpha (0.45f)); g.fillEllipse (lc.x - d, lc.y - d, d * 2, d * 2); }
        g.setColour (on ? (filled ? colour.brighter (0.8f) : colour) : t.lampOff.isTransparent() ? colour.darker (2.2f).withAlpha (0.9f) : t.lampOff);
        g.fillEllipse (lc.x - d * 0.5f, lc.y - d * 0.5f, d, d);
        text.removeFromLeft (10.0f);
    }
    return text;
}

// Text stamped into the metal: a light edge below, then the ink
inline void engrave (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> r, const juce::Font& f,
                     juce::Colour ink, juce::Justification just)
{
    g.setFont (f);
    g.setColour (theme().engraveLight ? juce::Colours::white.withAlpha (0.65f) : juce::Colours::black.withAlpha (0.7f));
    g.drawText (text, r.translated (0, 1), just);
    g.setColour (ink);
    g.drawText (text, r, just);
}

// Brushed silver faceplate, rendered once per size
inline juce::Image renderBrushedMetal (int w, int h)
{
    using namespace juce;
    Image img (Image::ARGB, w, h, true);
    Graphics g (img);

    // base: satin silver with soft horizontal banding
    ColourGradient base (Colour (0xffc4c7cb), 0, 0, Colour (0xffb9bdc2), 0, (float) h, false);
    base.addColour (0.18, Colour (0xffe9ebed));
    base.addColour (0.45, Colour (0xffc9ccd0));
    base.addColour (0.72, Colour (0xffdfe1e4));
    base.addColour (0.90, Colour (0xffa9adb2));
    g.setGradientFill (base);
    g.fillRect (0, 0, w, h);

    // brushed grain: full-width hairlines plus random streaks
    Random rnd (20261023);
    for (int y = 0; y < h; ++y)
    {
        const float a = rnd.nextFloat() * 0.06f;
        g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (a));
        g.drawHorizontalLine (y, 0.0f, (float) w);
    }
    const int streaks = w * h / 77;
    for (int i = 0; i < streaks; ++i)
    {
        const float y = rnd.nextFloat() * h;
        const float x = rnd.nextFloat() * w;
        const float len = 20.0f + rnd.nextFloat() * 260.0f;
        g.setColour ((rnd.nextFloat() < 0.55f ? Colours::white : Colours::black).withAlpha (0.03f + rnd.nextFloat() * 0.07f));
        g.fillRect (x, y, len, 0.6f);
    }

    // diagonal light sheen
    ColourGradient sheen (Colours::white.withAlpha (0.0f), 0, 0, Colours::white.withAlpha (0.0f), (float) w, (float) h, false);
    sheen.addColour (0.35, Colours::white.withAlpha (0.22f));
    sheen.addColour (0.5, Colours::white.withAlpha (0.0f));
    sheen.addColour (0.7, Colours::white.withAlpha (0.12f));
    g.setGradientFill (sheen);
    g.fillRect (0, 0, w, h);

    // machined edge bevel
    g.setColour (Colours::white.withAlpha (0.8f));
    g.drawHorizontalLine (0, 0.0f, (float) w);
    g.drawVerticalLine (0, 0.0f, (float) h);
    g.setColour (Colours::black.withAlpha (0.45f));
    g.drawHorizontalLine (h - 1, 0.0f, (float) w);
    g.drawVerticalLine (w - 1, 0.0f, (float) h);
    g.setColour (Colours::black.withAlpha (0.18f));
    g.drawRect (2, 2, w - 4, h - 4, 1);
    return img;
}

// SKAZI logo on a black anodised badge; draws a vector stand-in when no logo image is given
inline void drawLogoBadge (juce::Graphics& g, juce::Rectangle<float> r, const juce::Image& logo)
{
    using namespace juce;
    if (! theme().logoBezel.isTransparent())
    {
        g.setColour (theme().logoBezel);
        g.fillRoundedRectangle (r.expanded (3.0f), 8.0f);
    }
    g.setColour (Colours::white.withAlpha (theme().engraveLight ? 0.6f : 0.15f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), 6.0f);
    g.setGradientFill (ColourGradient (Colour (0xff1c1c1e), r.getX(), r.getY(), Colour (0xff000000), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 6.0f);

    auto in = r.reduced (8.0f, 4.0f);
    if (logo.isValid())
    {
        g.drawImage (logo, r.reduced (4.0f, 2.0f), RectanglePlacement::centred);
        return;
    }

    const float h = in.getHeight();
    const auto f = Font (FontOptions ("Arial Black", h * 0.86f, Font::bold));
    g.setFont (f);
    g.setColour (Colours::white);
    const float skW = GlyphArrangement::getStringWidth (f, "SK");
    const float ziW = GlyphArrangement::getStringWidth (f, "ZI");
    const float ring = h * 0.62f;
    const float total = skW + ring * 1.2f + ziW;
    float x = in.getCentreX() - total * 0.5f;
    g.drawText ("SK", Rectangle<float> (x, in.getY(), skW + 2, h), Justification::centredLeft);
    x += skW;
    const auto c = Point<float> (x + ring * 0.6f, in.getCentreY() + h * 0.05f);
    g.setColour (red);
    g.drawEllipse (c.x - ring * 0.5f, c.y - ring * 0.5f, ring, ring, h * 0.09f);
    g.setColour (Colours::white);
    g.drawLine (c.x, in.getY() + 1, c.x - ring * 0.42f, in.getBottom() - 1, h * 0.12f);
    g.drawLine (c.x, in.getY() + 1, c.x + ring * 0.42f, in.getBottom() - 1, h * 0.12f);
    x += ring * 1.2f;
    g.drawText ("ZI", Rectangle<float> (x, in.getY(), ziW + 2, h), Justification::centredLeft);
}

class MetalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MetalLookAndFeel()
    {
        using namespace juce;
        setColour (Slider::textBoxTextColourId, white);
        setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
        setColour (Slider::rotarySliderFillColourId, red);
        setColour (ComboBox::backgroundColourId, Colour (0xff0f0f10));
        setColour (ComboBox::outlineColourId, line);
        setColour (ComboBox::textColourId, white);
        setColour (ComboBox::arrowColourId, textDim);
        setColour (PopupMenu::backgroundColourId, Colour (0xff141416));
        setColour (PopupMenu::textColourId, white);
        setColour (PopupMenu::highlightedBackgroundColourId, red);
        setColour (PopupMenu::highlightedTextColourId, Colours::white);
        setColour (TextButton::textColourOffId, white);
        setColour (TextButton::textColourOnId, Colours::white);
        setColour (Label::textColourId, textDim);
    }

    // lit buttons and menu highlight (red on the metal skin; the neon skin swaps it)
    juce::Colour lit = red, litEdge = red2;
    void setLitColour (juce::Colour c)
    {
        lit = c; litEdge = c.brighter (0.3f);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, c.darker (0.2f));
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0d0818));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3a2c66));
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0d0818));
    }

    // Re-read the colours that live in the look-and-feel after a plugin picked its theme
    void applyTheme()
    {
        using namespace juce;
        const auto& t = theme();
        setColour (ComboBox::backgroundColourId, t.comboBg);
        setColour (ComboBox::outlineColourId, t.comboEdge);
        setColour (ComboBox::textColourId, t.comboText);
        setColour (PopupMenu::highlightedBackgroundColourId, t.accent);
        setColour (TextButton::textColourOffId, t.buttonText);
        setColour (TextButton::textColourOnId, t.accentText);
        setColour (Label::textColourId, t.label);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider& s) override
    {
        using namespace juce;
        const auto accent = s.findColour (Slider::rotarySliderFillColourId);
        // a knob can carry its own style ("knobStyle", "tick" properties), otherwise the theme's
        const auto& props = s.getProperties();
        const auto style = props.contains ("knobStyle") ? (Theme::KnobStyle) (int) props["knobStyle"] : theme().knob;
        if (style != Theme::KnobStyle::Ring)
        {
            const auto tick = props.contains ("tick") ? Colour ((uint32) (int64) props["tick"]) : theme().tick;
            drawHardwareKnob (g, Rectangle<float> ((float) x, (float) y, (float) w, (float) h), pos, a0, a1, accent, style, tick);
            return;
        }
        const float size = (float) jmin (w, h);
        const auto c = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
        const float r = size * 0.5f - 4.0f;
        const float thick = jmax (3.0f, r * 0.13f);
        const float ang = a0 + pos * (a1 - a0);

        Path track;
        track.addCentredArc (c.x, c.y, r, r, 0, a0, a1, true);
        g.setColour (Colour (0xff26262a));
        g.strokePath (track, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

        if (pos > 0.0f)
        {
            Path val;
            val.addCentredArc (c.x, c.y, r, r, 0, a0, ang, true);
            for (int i = 3; i > 0; --i)
            {
                g.setColour (accent.withAlpha (0.10f));
                g.strokePath (val, PathStrokeType (thick + i * 3.0f, PathStrokeType::curved, PathStrokeType::rounded));
            }
            g.setColour (accent);
            g.strokePath (val, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));
        }

        const float kr = r * 0.66f;
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillEllipse (c.x - kr, c.y - kr + 2, kr * 2, kr * 2);
        g.setGradientFill (ColourGradient (Colour (0xff3a3a3f), c.x - kr * 0.3f, c.y - kr * 0.6f, Colour (0xff0d0d0f), c.x + kr, c.y + kr, true));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        g.setColour (Colour (0xff333336));
        g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);

        const auto p1 = c.getPointOnCircumference (kr * 0.25f, ang);
        const auto p2 = c.getPointOnCircumference (kr * 0.92f, ang);
        g.setColour (Colours::white);
        g.drawLine ({ p1, p2 }, jmax (2.0f, kr * 0.12f));
    }


    // Real-world knobs: a printed scale, a skirt (fluted bakelite, chrome, cream or black) and a cap with a pointer
    static void drawHardwareKnob (juce::Graphics& g, juce::Rectangle<float> box, float pos, float a0, float a1, juce::Colour accent,
                                  Theme::KnobStyle style, juce::Colour tick)
    {
        using namespace juce;
        const auto c = box.getCentre();
        const float r = jmin (box.getWidth(), box.getHeight()) * 0.5f - 6.0f;
        const float ang = a0 + pos * (a1 - a0);
        if (r < 4.0f) return;

        if (! tick.isTransparent())
            for (int i = 0; i <= 10; ++i)
            {
                const float a = a0 + (a1 - a0) * i / 10.0f;
                g.setColour (tick);
                g.drawLine ({ c.getPointOnCircumference (r + 2.0f, a), c.getPointOnCircumference (r + 5.5f, a) }, i % 5 == 0 ? 1.6f : 1.1f);
            }

        g.setColour (Colours::black.withAlpha (0.55f));                       // drop shadow
        g.fillEllipse (c.x - r, c.y - r + jmax (2.0f, r * 0.12f), r * 2, r * 2);

        auto conic = [&] (float radius, std::initializer_list<juce::uint32> stops, int segs)
        {
            std::vector<Colour> cs; for (auto v : stops) cs.push_back (Colour (v));
            const float step = MathConstants<float>::twoPi / (float) segs;
            for (int i = 0; i < segs; ++i)
            {
                const float f = (float) i / segs * (float) (cs.size() - 1);
                const int k = jmin ((int) f, (int) cs.size() - 2);
                Path wedge;
                wedge.addPieSegment (c.x - radius, c.y - radius, radius * 2, radius * 2, i * step, (i + 1) * step + 0.01f, 0.0f);
                g.setColour (cs[(size_t) k].interpolatedWith (cs[(size_t) k + 1], f - (float) k));
                g.fillPath (wedge);
            }
        };
        auto radialCap = [&] (float radius, Colour hi, Colour lo)
        {
            ColourGradient cg (hi, c.x - radius * 0.35f, c.y - radius * 0.45f, lo, c.x + radius * 0.8f, c.y + radius * 0.9f, true);
            g.setGradientFill (cg);
            g.fillEllipse (c.x - radius, c.y - radius, radius * 2, radius * 2);
        };

        float capR = r * 0.68f;
        Colour pointer = accent;
        switch (style)
        {
            case Theme::KnobStyle::Fluted:
            {
                const int flutes = 52;                                     // 7 degree flutes
                const float step = MathConstants<float>::twoPi / (float) flutes;
                for (int i = 0; i < flutes; ++i)
                {
                    Path wedge;
                    wedge.addPieSegment (c.x - r, c.y - r, r * 2, r * 2, i * step, (i + 1) * step + 0.01f, 0.0f);
                    g.setColour (i % 2 ? Colour (0xff2d2824) : Colour (0xff0c0a09));
                    g.fillPath (wedge);
                }
                g.setColour (Colour (0xff3d352d));
                g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.6f);
                radialCap (capR, Colour (0xff5a5149), Colour (0xff181512));
                break;
            }
            case Theme::KnobStyle::Chrome:
                conic (r, { 0xffe6eaee, 0xff8c939a, 0xfff7f9fa, 0xff7f868d, 0xffe2e6ea, 0xff878e95, 0xfff1f4f6, 0xffe6eaee }, 64);
                g.setColour (Colour (0xff0f1d14).withAlpha (0.8f));
                g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.6f);
                capR = r * 0.72f;
                radialCap (capR, Colour (0xffffffff), Colour (0xffb6bcc2));
                break;
            case Theme::KnobStyle::Cream:
                radialCap (r, Colour (0xfffffaf0), Colour (0xffbfb293));
                g.setColour (Colour (0xffa99c7d));
                g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.6f);
                capR = r * 0.42f;
                conic (capR, { 0xfff2f4f5, 0xff9aa3a8, 0xffffffff, 0xff8e979c, 0xfff0f2f3, 0xffa4adb1, 0xfff2f4f5 }, 40);
                break;
            case Theme::KnobStyle::Gold:
                radialCap (r, Colour (0xff3a3632), Colour (0xff0c0b0a));
                g.setColour (Colour (0xffd4af5a));
                g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.8f);
                capR = r * 0.56f;
                radialCap (capR, Colour (0xfffff6dc), Colour (0xffb9a77e));
                break;
            case Theme::KnobStyle::Military:
                // black bakelite with a thin coloured ring and a cream line
                g.setColour (Colour (0xff0a0a08));
                g.fillEllipse (c.x - r - 2.0f, c.y - r - 2.0f, (r + 2.0f) * 2, (r + 2.0f) * 2);
                g.setColour (theme().knobRing);
                g.drawEllipse (c.x - r - 2.5f, c.y - r - 2.5f, (r + 2.5f) * 2, (r + 2.5f) * 2, 1.0f);
                radialCap (r, Colour (0xff3b3b36), Colour (0xff0d0d0b));
                capR = r * 0.8f;
                radialCap (capR, Colour (0xff2e2e2a), Colour (0xff101010));
                pointer = Colour (0xfff4efe2);
                break;
            case Theme::KnobStyle::Ring:
            case Theme::KnobStyle::Aviation:
            default:
                // a big black broadcast knob with a cream line (the leveler's GAIN and PEAK REDUCTION)
                g.setColour (Colour (0xff1a1a1a));
                g.fillEllipse (c.x - r - 2.5f, c.y - r - 2.5f, (r + 2.5f) * 2, (r + 2.5f) * 2);
                {
                    ColourGradient cg (Colour (0xff4a4a4a), c.x - r * 0.24f, c.y - r * 0.4f, Colour (0xff0d0d0d), c.x - r * 0.24f + r * 1.4f, c.y - r * 0.4f, true);
                    g.setGradientFill (cg);
                    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
                }
                {
                    Path rim;                                              // light catching the top edge
                    rim.addCentredArc (c.x, c.y, r - 1.0f, r - 1.0f, 0.0f, -0.9f, 0.9f, true);
                    g.setColour (Colours::white.withAlpha (0.25f));
                    g.strokePath (rim, PathStrokeType (1.0f));
                }
                capR = r;
                pointer = Colour (0xfff4efe2);
                break;
        }

        const bool fromEdge = style == Theme::KnobStyle::Aviation;
        const auto p1 = c.getPointOnCircumference (style == Theme::KnobStyle::Cream ? r * 0.5f : fromEdge ? r * 0.36f : capR * 0.18f, ang);
        const auto p2 = c.getPointOnCircumference (style == Theme::KnobStyle::Cream ? r * 0.95f : fromEdge ? r * 0.9f : capR * 0.94f, ang);
        g.setColour (pointer.withAlpha (0.35f));
        g.drawLine ({ p1, p2 }, jmax (3.5f, capR * 0.2f));
        g.setColour (pointer);
        g.drawLine ({ p1, p2 }, jmax (2.0f, capR * 0.12f));
    }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (font (11.5f));
        l->setColour (juce::Label::textColourId, white);
        return l;
    }

    // Only the seed box uses a linear slider: a dark display with a red fill
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                           juce::Slider::SliderStyle, juce::Slider& s) override
    {
        using namespace juce;
        auto r = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        g.setColour (Colour (0xff0f0f10));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (red.withAlpha (0.35f));
        g.fillRoundedRectangle (r.withRight (pos), 4.0f);
        g.setColour (s.isMouseOver (true) ? red : line);
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace juce;
        auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (box.findColour (ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (box.isMouseOver (true) ? theme().accent : box.findColour (ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        g.setColour (! theme().hardware ? textDim : theme().comboText.withAlpha (0.7f));
        g.drawText (String::fromUTF8 ("\xe2\x96\xbe"), Rectangle<int> (w - 20, 0, 16, h), Justification::centred);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return theme().monoReadouts ? monoFont (13.0f) : font (12.0f, false); }
    juce::Font getPopupMenuFont() override { return font (13.0f, false); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 0, box.getWidth() - 24, box.getHeight());
        label.setFont (getComboBoxFont (box));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        using namespace juce;
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        const auto& t = theme();
        if (! t.hardware)
        {
            if (on)
            {
                g.setColour (lit.withAlpha (0.35f));
                g.fillRoundedRectangle (r.expanded (2.0f), 6.0f);
            }
            g.setColour (on ? lit : (down ? Colour (0xff26262a) : panel2));
            g.fillRoundedRectangle (r, 5.0f);
            g.setColour (on ? litEdge : (over ? textDim : line));
            g.drawRoundedRectangle (r, 5.0f, 1.0f);
            return;
        }
        const auto accent = onColour (b);
        g.setColour (Colours::black.withAlpha (0.55f));                                   // keycap shadow
        g.fillRoundedRectangle (r.translated (0, down ? 0.5f : 2.0f), 4.5f);
        auto cap = r.translated (0, down ? 1.0f : 0.0f);
        if (on) g.setGradientFill (ColourGradient (accent.brighter (0.25f), 0, cap.getY(), accent.darker (0.35f), 0, cap.getBottom(), false));
        else    g.setGradientFill (ColourGradient (over ? t.buttonTop.brighter (0.12f) : t.buttonTop, 0, cap.getY(), t.buttonBottom, 0, cap.getBottom(), false));
        g.fillRoundedRectangle (cap, 4.5f);
        g.setColour (Colours::white.withAlpha (on ? 0.35f : 0.12f));
        g.drawHorizontalLine ((int) cap.getY() + 1, cap.getX() + 3, cap.getRight() - 3);
        g.setColour (on ? accent.darker (0.5f) : t.buttonEdge);
        g.drawRoundedRectangle (cap, 4.5f, 1.0f);
        if (lampFits (b))
        {
            const float d = jmin (7.0f, cap.getHeight() * 0.32f);
            const auto lc = Point<float> (cap.getX() + 8.0f, cap.getCentreY());
            if (on) { g.setColour (accent.brighter (0.6f).withAlpha (0.45f)); g.fillEllipse (lc.x - d, lc.y - d, d * 2, d * 2); }
            g.setColour (on ? Colours::white.interpolatedWith (accent, 0.3f) : t.lampOff.isTransparent() ? Colours::black.withAlpha (0.5f) : t.lampOff);
            g.fillEllipse (lc.x - d * 0.5f, lc.y - d * 0.5f, d, d);
        }
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool down) override
    {
        using namespace juce;
        const auto& t = theme();
        if (! t.hardware) { LookAndFeel_V4::drawButtonText (g, b, over, down); return; }
        const bool on = b.getToggleState();
        const bool small = t.hardware && b.getWidth() < b.getButtonText().length() * 6.4f + 10.0f;
        g.setFont (small ? font (9.5f) : getTextButtonFont (b, b.getHeight()));
        auto ink = b.findColour (on ? TextButton::textColourOnId : TextButton::textColourOffId);
        if (on && t.hardware) ink = inkOn (onColour (b));
        g.setColour (ink.withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.5f));
        auto r = b.getLocalBounds().reduced (3, 0);
        if (lampFits (b)) r.removeFromLeft (10);
        g.drawFittedText (b.getButtonText(), r.translated (0, b.isDown() && t.hardware ? 1 : 0), Justification::centred, 1);
    }

    // Text on a lit key: dark on bright colours, white on deep ones
    static juce::Colour inkOn (juce::Colour fill) { return fill.getPerceivedBrightness() > 0.58f ? theme().accentText : juce::Colours::white; }

    static juce::Colour onColour (juce::Button& b)
    {
        return b.isColourSpecified (juce::TextButton::buttonOnColourId) ? b.findColour (juce::TextButton::buttonOnColourId) : theme().accent;
    }

    // A pilot lamp goes on toggles that have room for it next to their text
    static bool lampFits (juce::Button& b)
    {
        return theme().lamps && theme().hardware && b.getClickingTogglesState()
            && b.getWidth() >= b.getButtonText().length() * 6.4f + 22.0f;
    }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return font (12.0f); }

    // Small pill switch, used for the FX on/off toggles
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        using namespace juce;
        auto r = b.getLocalBounds().toFloat().withSizeKeepingCentre (28.0f, 12.0f);
        const auto accent = b.findColour (ToggleButton::tickColourId);
        const bool on = b.getToggleState();
        g.setColour (on ? accent : Colour (0xff2a2a2e));
        g.fillRoundedRectangle (r, 6.0f);
        const float kx = on ? r.getRight() - 11.0f : r.getX() + 1.0f;
        g.setColour (on ? Colours::white : Colour (0xff6b6b70));
        g.fillEllipse (kx, r.getY() + 1.0f, 10.0f, 10.0f);
    }
};
} // namespace skin
