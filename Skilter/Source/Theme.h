#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace Theme
{
    // HIGH VOLTAGE: black bakelite and copper, with amber phosphor screens (the QUAZI family look).
    // "cyan" and "magenta" keep their names for the screens' main and second traces, now amber and copper.
    const juce::Colour background { 0xff0e0b09 };
    const juce::Colour panel      { 0xff171411 };
    const juce::Colour panelHi    { 0xff1f1b17 };
    const juce::Colour edge       { 0xff3a3128 };
    const juce::Colour cyan       { 0xffffb347 };
    const juce::Colour magenta    { 0xffff7a3a };
    const juce::Colour lime       { 0xff9dff5a };
    const juce::Colour amber      { 0xffffb000 };
    const juce::Colour red        { 0xffff3324 };
    const juce::Colour text       { 0xffeadcc0 };
    const juce::Colour dim        { 0xff9b8463 };

    // module colours on the panels and keys
    const juce::Colour blue       { 0xff5aa0ff };
    const juce::Colour pink       { 0xffff5ad0 };
    const juce::Colour green      { 0xff22e3a5 };
    const juce::Colour copper     { 0xffe8a86a };
    const juce::Colour copperDark { 0xffa5592a };
    const juce::Colour face       { 0xff14110e };
    const juce::Colour lcd        { 0xff080706 };

    inline juce::Font title (float size)
    {
        static const juce::String family = []
        {
            const auto names = juce::Font::findAllTypefaceNames();
            for (auto* f : { "Impact", "Anton", "Oswald", "Bebas Neue" })
                if (names.contains (f)) return juce::String (f);
            return juce::String();
        }();
        if (family.isEmpty()) return juce::Font (juce::FontOptions (size, juce::Font::bold));
        return juce::Font (juce::FontOptions (family, size, juce::Font::plain));
    }

    // the title face at the size whose capitals are capPx tall
    inline juce::Font titleForCap (float capPx)
    {
        static const float capPerHeight = []
        {
            juce::GlyphArrangement ga;
            ga.addLineOfText (title (100.0f), "H", 0.0f, 0.0f);
            juce::Path ink;
            ga.createPath (ink);
            const auto h = ink.getBounds().getHeight();
            return h > 1.0f ? h / 100.0f : 0.7f;
        }();
        return title (capPx / capPerHeight);
    }

    // a hardware key: lit and filled with its colour when on (weight 0..1), with a pilot lamp
    inline juce::Rectangle<float> drawKey (juce::Graphics& g, juce::Rectangle<float> r, float weight, bool hover, juce::Colour c, bool lamp)
    {
        using namespace juce;
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r.translated (0, 2.0f), 4.5f);
        g.setGradientFill (ColourGradient (hover ? Colour (0xff423a32) : Colour (0xff36302a), 0, r.getY(), Colour (0xff1b1714), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.5f);
        if (weight > 0.02f)
        {
            g.setGradientFill (ColourGradient (c.brighter (0.25f).withAlpha (weight), 0, r.getY(), c.darker (0.3f).withAlpha (weight), 0, r.getBottom(), false));
            g.fillRoundedRectangle (r, 4.5f);
        }
        g.setColour (Colours::white.withAlpha (0.12f + 0.2f * weight));
        g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 3, r.getRight() - 3);
        g.setColour (Colour (0xff050403));
        g.drawRoundedRectangle (r, 4.5f, 1.0f);
        auto text = r;
        if (lamp)
        {
            const auto lc = Point<float> (r.getX() + 10.0f, r.getCentreY());
            const bool on = weight > 0.5f;
            if (on) { g.setColour (Colours::white.withAlpha (0.35f)); g.fillEllipse (lc.x - 5.0f, lc.y - 5.0f, 10.0f, 10.0f); }
            g.setColour (on ? c.brighter (0.7f) : Colour (0xff3c120d));
            g.fillEllipse (lc.x - 3.0f, lc.y - 3.0f, 6.0f, 6.0f);
            text.removeFromLeft (10.0f);
        }
        return text;
    }

    // text on a key: dark on bright colours, white on deep ones
    inline juce::Colour keyInk (juce::Colour fill, float weight)
    {
        if (weight < 0.5f) return juce::Colour (0xffbba684);
        return fill.getPerceivedBrightness() > 0.58f ? juce::Colour (0xff1b1206) : juce::Colours::white;
    }

    inline juce::Font mono (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, bold ? juce::Font::bold : juce::Font::plain));
    }

    inline juce::Font sans (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultSansSerifFontName(), size, bold ? juce::Font::bold : juce::Font::plain));
    }

    // Neon look: a few wide translucent passes under a bright core.
    inline void glowStroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width, float intensity = 1.0f)
    {
        const float extra[] { 10.0f, 5.0f, 2.0f };
        const float alpha[] { 0.07f, 0.13f, 0.28f };
        for (int i = 0; i < 3; ++i)
        {
            g.setColour (c.withAlpha (alpha[i] * intensity));
            // Beveled joints: a soft halo looks the same, and curved joints on wide strokes cost a lot every frame.
            g.strokePath (p, juce::PathStrokeType (width + extra[i], juce::PathStrokeType::beveled, juce::PathStrokeType::rounded));
        }
        g.setColour (c.brighter (0.35f).withAlpha (juce::jmin (1.0f, intensity)));
        g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    inline void glowDot (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour c, float intensity = 1.0f)
    {
        juce::ColourGradient halo (c.withAlpha (0.5f * intensity), centre, c.withAlpha (0.0f), centre.translated (radius * 4.0f, 0.0f), true);
        g.setGradientFill (halo);
        g.fillEllipse (juce::Rectangle<float> (radius * 8.0f, radius * 8.0f).withCentre (centre));
        g.setColour (c.brighter (0.7f).withAlpha (intensity));
        g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre));
    }

    // Rectangle with the top-right and bottom-left corners cut off.
    inline juce::Path chamfered (juce::Rectangle<float> r, float cut)
    {
        juce::Path p;
        p.startNewSubPath (r.getX(), r.getY());
        p.lineTo (r.getRight() - cut, r.getY());
        p.lineTo (r.getRight(), r.getY() + cut);
        p.lineTo (r.getRight(), r.getBottom());
        p.lineTo (r.getX() + cut, r.getBottom());
        p.lineTo (r.getX(), r.getBottom() - cut);
        p.closeSubPath();
        return p;
    }

    // the screens sit behind glass in a copper bezel: a dark rounded window with a warm glow at the bottom
    inline void screen (juce::Graphics& g, juce::Rectangle<float> r, float corner = 10.0f)
    {
        using namespace juce;
        g.setColour (Colour (0xff2b2118));
        g.fillRoundedRectangle (r, corner);
        g.setColour (Colour (0xff6e5131));
        g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
        const auto in = r.reduced (4.0f);
        ColourGradient bg (Colour (0xff1f140b), in.getCentreX(), in.getBottom() + in.getHeight() * 0.3f, Colour (0xff0a0807), in.getCentreX(), in.getY() - in.getHeight() * 0.4f, true);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (in, corner - 3.0f);
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawRoundedRectangle (in.reduced (1.0f), corner - 3.0f, 2.0f);
    }

    inline void cornerBrackets (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float len = 10.0f)
    {
        juce::ignoreUnused (g, r, c, len);   // the HIGH VOLTAGE screens have a bezel instead
        return;
        juce::Path p;
        p.startNewSubPath (r.getX(), r.getY() + len);           p.lineTo (r.getX(), r.getY());           p.lineTo (r.getX() + len, r.getY());
        p.startNewSubPath (r.getRight() - len, r.getY());       p.lineTo (r.getRight(), r.getY());       p.lineTo (r.getRight(), r.getY() + len);
        p.startNewSubPath (r.getRight(), r.getBottom() - len);  p.lineTo (r.getRight(), r.getBottom());  p.lineTo (r.getRight() - len, r.getBottom());
        p.startNewSubPath (r.getX() + len, r.getBottom());      p.lineTo (r.getX(), r.getBottom());      p.lineTo (r.getX(), r.getBottom() - len);
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (1.5f));
    }

    // Module panel: hammertone black paint with a copper hairline, "01 · FILTER CORE" in condensed caps
    // and a pilot lamp in the module's colour
    inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& index, const juce::String& titleText, juce::Colour accent)
    {
        using namespace juce;
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (0, 4.0f), 9.0f);
        g.setGradientFill (ColourGradient (Colour (0xff1f1b17), 0, r.getY(), Colour (0xff15120f), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, 8.0f);
        {
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (r.toNearestInt());
            Random rnd ((int) (r.getX() * 31 + r.getY()));
            for (int i = 0; i < (int) (r.getWidth() * r.getHeight() / 55.0f); ++i)
            {
                const float d = 5.0f + rnd.nextFloat() * 9.0f, x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
                g.setColour (Colours::black.withAlpha (0.07f + rnd.nextFloat() * 0.05f));
                g.fillEllipse (x - d * 0.5f + 0.8f, y - d * 0.5f + 0.8f, d, d);
                g.setColour (Colours::white.withAlpha (0.025f + rnd.nextFloat() * 0.02f));
                g.fillEllipse (x - d * 0.5f - 0.6f, y - d * 0.5f - 0.6f, d * 0.8f, d * 0.8f);
            }
        }
        g.setColour (Colours::white.withAlpha (0.06f));
        g.drawHorizontalLine ((int) r.getY() + 2, r.getX() + 6, r.getRight() - 6);
        g.setColour (edge);
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

        GlyphArrangement ga;
        ga.addLineOfText (titleForCap (15.0f).withExtraKerningFactor (0.08f), index + String::fromUTF8 (" \xc2\xb7 ") + titleText, r.getX() + 12.0f, r.getY() + 24.0f);
        g.setColour (Colours::black.withAlpha (0.6f));
        ga.draw (g, AffineTransform::translation (0.0f, 1.5f));
        g.setColour (text);
        ga.draw (g);

        const auto lamp = Point<float> (r.getRight() - 16.0f, r.getY() + 16.0f);
        g.setColour (accent.withAlpha (0.35f));
        g.fillEllipse (lamp.x - 7.0f, lamp.y - 7.0f, 14.0f, 14.0f);
        g.setColour (accent);
        g.fillEllipse (lamp.x - 4.0f, lamp.y - 4.0f, 8.0f, 8.0f);
    }
}
