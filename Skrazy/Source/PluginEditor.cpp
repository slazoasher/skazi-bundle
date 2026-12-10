#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    const juce::Colour bg { 0xff0c0c0e }, panel { 0xff17171a }, edge { 0xff2a2a30 }, red { 0xffe8192c }, hot { 0xffff5a3c }, txt { 0xffe6e6ea }, dim { 0xff7b7b86 };
}

SkrazyEditor::LnF::LnF()
{
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::outlineColourId, edge);
    setColour (juce::ComboBox::textColourId, txt);
    setColour (juce::ComboBox::arrowColourId, red);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, txt);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, red);
    setColour (juce::ToggleButton::textColourId, txt);
    setColour (juce::ToggleButton::tickColourId, red);
    setColour (juce::Slider::textBoxTextColourId, txt);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void SkrazyEditor::LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const auto c = r.getCentre();
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
    const bool big = rad > 60.0f;
    const float ang = a0 + pos * (a1 - a0);
    const float tw = big ? 9.0f : 4.0f;

    juce::Path track, val;
    track.addCentredArc (c.x, c.y, rad - tw, rad - tw, 0.0f, a0, a1, true);
    val.addCentredArc (c.x, c.y, rad - tw, rad - tw, 0.0f, a0, ang, true);
    g.setColour (edge);
    g.strokePath (track, juce::PathStrokeType (tw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (big)
        for (int i = 0; i < 3; ++i)
        {
            g.setColour (red.withAlpha (0.08f + 0.06f * (float) i));
            g.strokePath (val, juce::PathStrokeType (tw + 12.0f - 4.0f * (float) i, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    g.setColour (red.interpolatedWith (hot, pos));
    g.strokePath (val, juce::PathStrokeType (tw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float kr = rad - tw * 2.4f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a42), c.x, c.y - kr, juce::Colour (0xff111114), c.x, c.y + kr, false));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (edge.brighter (0.2f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.5f);
    juce::Path tick;
    tick.addRoundedRectangle (-2.5f, -kr + 5.0f, 5.0f, kr * 0.38f, 2.0f);
    g.setColour (red.interpolatedWith (hot, pos).brighter (0.2f));
    g.fillPath (tick, juce::AffineTransform::rotation (ang).translated (c));
    juce::ignoreUnused (s);
}

SkrazyEditor::SkrazyEditor (SkrazyProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    logo = juce::ImageCache::getFromMemory (BinaryData::skazi_logo_png, BinaryData::skazi_logo_pngSize);
    auto setupKnob = [this] (juce::Slider& s, bool textBox)
    {
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setPopupDisplayEnabled (textBox, true, this);
        s.setDoubleClickReturnValue (true, s.getDoubleClickReturnValue());
        addAndMakeVisible (s);
    };
    setupKnob (hero, true); setupKnob (mix, true);
    hero.setMouseDragSensitivity (260);
    hero.setNumDecimalPlacesToDisplay (2);
    heroA = std::make_unique<SA> (proc.apvts, "crazy", hero);
    mixA = std::make_unique<SA> (proc.apvts, "mix", mix);
    mix.setTextValueSuffix (""); 
    for (auto* cb : { &range, &mode, &div }) addAndMakeVisible (*cb);
    range.addItemList ({ "12 st", "24 st", "48 st", "96 st", "144 st" }, 1);
    mode.addItemList ({ "Up", "Down", "Zigzag", "Rise" }, 1);
    div.addItemList ({ "Auto", "1/8", "1/16", "1/32", "1/64" }, 1);
    rangeA = std::make_unique<CA> (proc.apvts, "range", range);
    modeA = std::make_unique<CA> (proc.apvts, "mode", mode);
    divA = std::make_unique<CA> (proc.apvts, "div", div);
    addAndMakeVisible (pitchOn); addAndMakeVisible (stutOn);
    pitchA = std::make_unique<BA> (proc.apvts, "pitchOn", pitchOn);
    stutA = std::make_unique<BA> (proc.apvts, "stutOn", stutOn);
    addAndMakeVisible (grabB); addAndMakeVisible (quantB); addAndMakeVisible (smoothB);
    int ty = 198;
    for (auto [b, id, ap] : { std::tuple<juce::ToggleButton*, const char*, std::unique_ptr<BA>*> { &revB, "rev", &revA }, { &crushB, "crush", &crushA }, { &filtB, "filt", &filtA }, { &chaosB, "chaos", &chaosA } })
    { addAndMakeVisible (*b); b->setBounds (440, ty, 110, 24); ty += 25; *ap = std::make_unique<BA> (proc.apvts, id, *b); }
    smoothA = std::make_unique<BA> (proc.apvts, "smooth", smoothB);
    grabA = std::make_unique<BA> (proc.apvts, "grab", grabB);
    quantA = std::make_unique<BA> (proc.apvts, "quant", quantB);
    setSize (560, 420);
    startTimerHz (30);
}

SkrazyEditor::~SkrazyEditor() { setLookAndFeel (nullptr); }

void SkrazyEditor::resized()
{
    hero.setBounds (160, 60, 240, 240);
    heroArea = hero.getBounds().toFloat();
    mix.setBounds (448, 126, 70, 70);
    grabB.setBounds (26, 96, 110, 34);
    quantB.setBounds (26, 140, 100, 24);
    smoothB.setBounds (26, 168, 100, 24);
    pitchOn.setBounds (26, 320, 90, 24);
    stutOn.setBounds (26, 348, 100, 24);
    range.setBounds (170, 322, 100, 26);
    mode.setBounds (284, 322, 100, 26);
    div.setBounds (398, 322, 120, 26);
}

void SkrazyEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c1c20), 280, 0, bg, 280, 420, false));
    g.fillRect (getLocalBounds());
    if (logo.isValid())
    {
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (14, 10, 82, 44, 6.0f);
        g.drawImage (logo, juce::Rectangle<float> (18, 14, 74, 36), juce::RectanglePlacement::centred);
    }
    g.setColour (txt);
    g.setFont (juce::Font (juce::FontOptions (28.0f, juce::Font::bold)));
    g.drawText ("SKRAZY", getLocalBounds().withTrimmedTop (14).withHeight (34), juce::Justification::centred);
    g.setColour (dim);
    g.setFont (11.0f);
    g.drawText ("ONE KNOB  PITCH + STUTTER", getLocalBounds().withTrimmedTop (44).withHeight (14), juce::Justification::centred);

    const auto c = heroArea.getCentre();
    const float semis = proc.shownSemis.load(), loop = proc.shownLoop.load(), beat = proc.shownBeat.load();
    const int dv = proc.shownDiv.load();
    const float a = (float) hero.getValue();

    // slice ring: lights up while the stutter loops
    if (dv > 0)
    {
        g.setColour (hot.withAlpha (0.25f));
        juce::Path ring;
        ring.addCentredArc (c.x, c.y, 124.0f, 124.0f, 0.0f, 0.0f, juce::MathConstants<float>::twoPi, true);
        g.strokePath (ring, juce::PathStrokeType (1.5f));
        const float ang = loop * juce::MathConstants<float>::twoPi;
        g.setColour (hot);
        g.fillEllipse (c.x + 124.0f * std::sin (ang) - 4.0f, c.y - 124.0f * std::cos (ang) - 4.0f, 8.0f, 8.0f);
    }
    // beat dot
    g.setColour (red.withAlpha (0.2f + 0.8f * (1.0f - beat)));
    g.fillEllipse (c.x - 4.0f, heroArea.getY() - 2.0f, 8.0f, 8.0f);

    g.setColour (dim);
    g.setFont (11.0f);
    g.drawText ("MIX", 448, 100, 70, 16, juce::Justification::centred);
    g.drawText ("RANGE", 170, 304, 100, 16, juce::Justification::centred);
    g.drawText ("MODE", 284, 304, 100, 16, juce::Justification::centred);
    g.drawText ("STUTTER RATE", 398, 304, 120, 16, juce::Justification::centred);
}

void SkrazyEditor::paintOverChildren (juce::Graphics& g)
{
    const auto c = heroArea.getCentre();
    const float semis = proc.shownSemis.load();
    const int dv = proc.shownDiv.load();
    const float a = (float) hero.getValue();
    g.setColour (txt);
    g.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    g.drawText (juce::String (semis > 0.05f ? "+" : "") + juce::String (semis, 1) + " st", juce::Rectangle<float> (c.x - 60, c.y - 14, 120, 28), juce::Justification::centred);
    g.setColour (dim);
    g.setFont (12.0f);
    g.drawText (dv > 0 ? "1/" + juce::String (dv) + " STUTTER" : "NO STUTTER", juce::Rectangle<float> (c.x - 60, c.y + 12, 120, 16), juce::Justification::centred);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.setColour (juce::Colours::white.withAlpha (0.5f + 0.5f * a));
    g.drawText ("CRAZY", juce::Rectangle<float> (c.x - 60, heroArea.getBottom() - 16, 120, 18), juce::Justification::centred);

}
