#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace Theme
{
    // Pop-art print: a sunburst face, one paint per module, thick navy outlines.
    const juce::Colour faceTop     { 0xffffb224 };
    const juce::Colour faceBottom  { 0xffff7d1c };
    const juce::Colour cream       { 0xfffff7e2 };   // knob dials, caps
    const juce::Colour ink         { 0xff101a38 };   // outlines and printing
    const juce::Colour inkSoft     { 0xff38415c };
    const juce::Colour background  { 0xff0a1230 };   // screen glass
    const juce::Colour panel       { 0xff0c1a3a };
    const juce::Colour panelHi     { 0xff1c3263 };
    const juce::Colour edge        { 0xff2b4684 };
    const juce::Colour mid         { 0xff2391ff };   // blue: mid, left
    const juce::Colour side        { 0xffff6a1a };   // tangerine: side, right
    const juce::Colour safe        { 0xff1fc48a };   // in-phase, mono safe
    const juce::Colour bass        { 0xffffc21f };   // yellow: everything below the crossover
    const juce::Colour red         { 0xffee2f2a };
    const juce::Colour text        { 0xfffff7e2 };
    const juce::Colour dim         { 0xff8ea2d0 };
    const juce::Colour facePrint   { 0xff101a38 };
    const juce::Colour faceAccent  { 0xff0f55d8 };
    const juce::Colour capTop      { 0xff1f2d57 };
    const juce::Colour capLow      { 0xff0b1330 };
    const juce::Colour capText     { 0xfffff7e2 };
    const juce::Colour skirtTop    { 0xff1f2d57 };
    const juce::Colour skirtLow    { 0xff0b1330 };
    const juce::Colour pointer     { 0xfffff7e2 };
    const juce::Colour keyTop      { 0xfffff7e2 };
    const juce::Colour keyLow      { 0xffefdcae };
    const juce::Colour keyText     { 0xff101a38 };

    inline juce::Colour printOn (juce::Colour c) { return c.getPerceivedBrightness() > 0.62f ? juce::Colour (0xff101f40) : juce::Colours::white; }

    // Width meters step blue, yellow, orange like an LED ladder (a blend would pass through mauve).
    inline juce::Colour ladder (float t) { return t < 0.45f ? mid : t < 0.75f ? bass : side; }

    inline juce::Font mono (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, bold ? juce::Font::bold : juce::Font::plain));
    }

    inline juce::Font sans (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultSansSerifFontName(), size, bold ? juce::Font::bold : juce::Font::plain));
    }

    // Printed legends: DIN where the system has it, like real test gear.
    inline juce::Font face (float size, float tracking = 0.08f)
    {
        static const juce::String family = []
        {
            const auto names = juce::Font::findAllTypefaceNames();
            for (auto* f : { "Bahnschrift", "DIN Alternate", "DIN Condensed" })
                if (names.contains (f)) return juce::String (f);
            return juce::Font::getDefaultSansSerifFontName();
        }();
        return juce::Font (juce::FontOptions (family, size, juce::Font::bold)).withExtraKerningFactor (tracking);
    }

    // The bundle's title face: Impact on Mac and Windows, a condensed stand-in where it is missing.
    inline juce::Font title (float size)
    {
        static const juce::String family = []
        {
            const auto names = juce::Font::findAllTypefaceNames();
            for (auto* f : { "Impact", "Anton", "Oswald", "Bebas Neue" })
                if (names.contains (f)) return juce::String (f);
            return juce::String();
        }();
        return family.isEmpty() ? sans (size, true) : juce::Font (juce::FontOptions (family, size, juce::Font::plain));
    }

    // Phosphor trace: a tight bloom under a clean core.
    inline void glowStroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width, float intensity = 1.0f)
    {
        const float extra[] { 5.0f, 2.2f };
        const float alpha[] { 0.06f, 0.16f };
        for (int i = 0; i < 2; ++i)
        {
            g.setColour (c.withAlpha (alpha[i] * intensity));
            g.strokePath (p, juce::PathStrokeType (width + extra[i], juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (c.withAlpha (juce::jmin (1.0f, intensity)));
        g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    inline void glowDot (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour c, float intensity = 1.0f)
    {
        juce::ColourGradient halo (c.withAlpha (0.3f * intensity), centre, c.withAlpha (0.0f), centre.translated (radius * 3.0f, 0.0f), true);
        g.setGradientFill (halo);
        g.fillEllipse (juce::Rectangle<float> (radius * 6.0f, radius * 6.0f).withCentre (centre));
        g.setColour (c.brighter (0.3f).withAlpha (intensity));
        g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre));
    }

    // Text printed on the cobalt enamel, with a thin shadow.
    inline void engrave (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Justification just, juce::Colour c = facePrint)
    {
        const bool darkInk = facePrint.getPerceivedBrightness() < 0.5f;
        g.setColour (darkInk ? juce::Colours::white.withAlpha (0.4f) : juce::Colours::black.withAlpha (0.35f));
        g.drawText (s, r.translated (0.0f, 1.3f), just);
        g.setColour (c);
        g.drawText (s, r, just);
    }

    inline void screw (juce::Graphics& g, juce::Point<float> c, float r, float angle)
    {
        const auto head = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (head.expanded (1.5f).translated (0.0f, 0.5f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe4e6e2), c.translated (-r * 0.4f, -r * 0.6f), juce::Colour (0xff6d716c), c.translated (r, r), true));
        g.fillEllipse (head);
        const auto d = juce::Point<float> (std::cos (angle), std::sin (angle)) * (r * 0.75f);
        g.setColour (juce::Colour (0xff262925));
        g.drawLine ({ c - d, c + d }, r * 0.32f);
    }

    // The cobalt enamel faceplate: soft light from above, fine speckle, a machined edge.
    inline void drawFace (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setGradientFill (juce::ColourGradient (faceTop, 0.0f, r.getY(), faceBottom, 0.0f, r.getBottom(), false));
        g.fillRect (r);
        {
            // Sunburst: the whole face opens out from the middle.
            const auto c = r.getCentre();
            for (int i = 0; i < 36; ++i)
            {
                const float a0 = juce::MathConstants<float>::twoPi * (float) i / 36.0f, a1 = a0 + juce::MathConstants<float>::pi / 36.0f;
                juce::Path ray;
                ray.addTriangle (c, c.translated (std::cos (a0) * 1200.0f, std::sin (a0) * 1200.0f), c.translated (std::cos (a1) * 1200.0f, std::sin (a1) * 1200.0f));
                g.setColour (juce::Colour (0xffffd75e).withAlpha (0.6f));
                g.fillPath (ray);
            }
        }
        juce::Random rnd (20261222);
        const int specks = (int) (r.getWidth() * r.getHeight() * 0.09f);
        for (int i = 0; i < specks; ++i)
        {
            g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.03f + rnd.nextFloat() * 0.06f));
            g.fillRect (r.getX() + rnd.nextFloat() * r.getWidth(), r.getY() + rnd.nextFloat() * r.getHeight(), 1.2f, 1.2f);
        }
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.fillRect (r.withHeight (1.0f));
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRect (r.withTop (r.getBottom() - 1.5f));
    }

    // Glass sunk into a module; the live displays paint on top of it.
    inline void drawScreen (juce::Graphics& g, juce::Rectangle<float> r, float corner = 5.0f)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colours::black, 0.0f, r.getY() - 3.0f, ink, 0.0f, r.getBottom() + 3.0f, false));
        g.fillRoundedRectangle (r.expanded (2.5f), corner + 2.5f);
        g.setGradientFill (juce::ColourGradient (background.brighter (0.05f), r.getCentre(), background.darker (0.5f), r.getTopLeft(), true));
        g.fillRoundedRectangle (r, corner);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.7f), 0.0f, r.getY(), juce::Colours::transparentBlack, 0.0f, r.getY() + 10.0f, false));
        g.fillRoundedRectangle (r.withHeight (12.0f), corner);
    }

    // One hardware key: a cream cap that turns into its colour when it is on.
    inline void drawKey (juce::Graphics& g, juce::Rectangle<float> r, bool on, float hover, juce::Colour lit = mid)
    {
        g.setColour (juce::Colour (0xff0a1430).withAlpha (1.0f));
        g.fillRoundedRectangle (r.expanded (1.6f).translated (0.0f, 1.0f), 4.0f);
        const auto top = on ? lit : keyTop.brighter (0.3f * hover);
        g.setGradientFill (juce::ColourGradient (top, 0.0f, r.getY(), on ? lit.darker (0.18f) : keyLow.brighter (0.3f * hover), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (juce::Colours::white.withAlpha (on ? 0.45f : 0.3f));
        g.fillRect (r.reduced (3.0f, 0.0f).withHeight (1.0f));
    }

    // Cream module bolted onto the face, with a printed title and a rule.
    inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& index, const juce::String& name, juce::Colour accent)
    {
        // Offset print shadow, outline, then the paint.
        g.setColour (ink);
        g.fillRoundedRectangle (r.expanded (2.5f).withTrimmedBottom (-2.5f), 9.0f);
        static const juce::uint32 paint[] { 0xff5cb6ff, 0xffffd23c, 0xffff8f5e, 0xff56d6b0, 0xffffefc9, 0xff5cb6ff, 0xffffd23c, 0xffff8f5e };
        const auto top = juce::Colour (paint[(size_t) juce::jlimit (0, 7, index.getIntValue() - 1)]);
        g.setColour (top);
        g.fillRoundedRectangle (r, 6.0f);

        // Halftone dots fading in towards the bottom corner, like a cheap poster.
        {
            juce::Graphics::ScopedSaveState clip (g);
            juce::Path shape;
            shape.addRoundedRectangle (r, 6.0f);
            g.reduceClipRegion (shape);
            g.setColour (top.darker (0.22f).withAlpha (0.75f));
            const float step = 7.0f, reach = juce::jmin (r.getWidth(), 300.0f) * 0.9f;
            int row = 0;
            for (float y = r.getBottom(); y > r.getY() + 32.0f; y -= step, ++row)
                for (float x = r.getRight() - (row % 2 ? step * 0.5f : 0.0f); x > r.getX(); x -= step)
                {
                    const float d = ((r.getRight() - x) + (r.getBottom() - y) * 1.1f) / reach;
                    const float dot = 3.1f * (1.0f - d);
                    if (dot > 0.35f)
                        g.fillEllipse (juce::Rectangle<float> (dot * 2.0f, dot * 2.0f).withCentre ({ x, y }));
                }
        }

        g.setColour (juce::Colours::white.withAlpha (0.65f));
        g.fillRect (r.reduced (6.0f, 0.0f).withHeight (1.5f));

        const auto head = r.withHeight (30.0f);
        g.setFont (title (17.0f).withExtraKerningFactor (0.05f));
        const auto tag = juce::Rectangle<float> (24.0f, 18.0f).withCentre ({ r.getX() + 22.0f, head.getCentreY() });
        g.setColour (ink);
        g.fillRoundedRectangle (tag, 3.0f);
        g.setColour (accent == ink ? cream : accent.brighter (0.25f));
        g.drawText (index, tag, juce::Justification::centred);
        g.setColour (ink);
        g.drawText (name, head.withTrimmedLeft (42.0f), juce::Justification::centredLeft);

        g.setColour (ink);
        g.fillRect (r.getX() + 10.0f, head.getBottom(), r.getWidth() - 20.0f, 1.5f);
        screw (g, { r.getRight() - 14.0f, head.getCentreY() }, 4.0f, 0.4f + r.getX() * 0.01f);
    }
}
