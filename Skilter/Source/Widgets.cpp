#include "Widgets.h"

namespace
{
    juce::Point<float> polar (juce::Point<float> centre, float radius, float angle)
    {
        return centre.translated (radius * std::sin (angle), -radius * std::cos (angle));
    }
}

//==============================================================================
NeonKnob::NeonKnob (const juce::String& labelText, juce::Colour accentColour, bool isBipolar)
    : juce::Slider (RotaryHorizontalVerticalDrag, NoTextBox),
      label (labelText.toUpperCase()), accent (accentColour), bipolar (isBipolar)
{
    setRotaryParameters (juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
    setMouseDragSensitivity (240);
    setRepaintsOnMouseActivity (true);
}

void NeonKnob::paint (juce::Graphics& g)
{
    // a fluted bakelite knob on a printed scale, the name and the value underneath
    const auto bounds = getLocalBounds().toFloat();
    const float textH = compact ? 22.0f : 30.0f;
    const auto textArea = bounds.withTop (bounds.getBottom() - textH);
    const auto knobArea = bounds.withTrimmedBottom (textH + 2.0f);
    const float size = juce::jmin (knobArea.getWidth(), knobArea.getHeight());
    const auto centre = knobArea.getCentre();
    const float radius = size * 0.5f - 7.0f;

    const bool active = isEnabled();
    const bool hot = isMouseOverOrDragging() && active;
    const float alpha = active ? 1.0f : 0.35f;
    const auto rotary = getRotaryParameters();
    const float a0 = rotary.startAngleRadians, a1 = rotary.endAngleRadians;
    const float norm = (float) valueToProportionOfLength (getValue());
    const float angle = a0 + norm * (a1 - a0);

    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 10.0f;
        g.setColour (juce::Colour (0xffbfa983).withAlpha (alpha));
        g.drawLine ({ polar (centre, radius + 2.5f, a), polar (centre, radius + 6.0f, a) }, i % 5 == 0 ? 1.6f : 1.1f);
    }
    if (bipolar)
    {
        g.setColour (accent.withAlpha (0.8f * alpha));
        g.fillEllipse (juce::Rectangle<float> (3.0f, 3.0f).withCentre (polar (centre, radius + 9.0f, 0.0f)));
    }

    g.setColour (juce::Colours::black.withAlpha (0.55f * alpha));
    g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre.translated (0.0f, juce::jmax (2.0f, radius * 0.12f))));
    const int flutes = 52;
    for (int i = 0; i < flutes; ++i)
    {
        juce::Path wedge;
        wedge.addPieSegment (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f,
                             (float) i * juce::MathConstants<float>::twoPi / (float) flutes,
                             (float) (i + 1) * juce::MathConstants<float>::twoPi / (float) flutes + 0.01f, 0.0f);
        g.setColour ((i % 2 ? juce::Colour (0xff2d2824) : juce::Colour (0xff0c0a09)).withAlpha (alpha));
        g.fillPath (wedge);
    }
    g.setColour (juce::Colour (0xff3d352d).withAlpha (alpha));
    g.drawEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre), 1.6f);
    const float capR = radius * 0.68f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a5149).withAlpha (alpha), centre.translated (-capR * 0.35f, -capR * 0.45f),
                                             juce::Colour (0xff181512).withAlpha (alpha), centre.translated (capR * 0.8f, capR * 0.9f), true));
    g.fillEllipse (juce::Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (centre));

    // where modulation has the knob right now: a lit bead on the scale
    if (modulation && active)
    {
        const float mod = juce::jlimit (0.0f, 1.0f, modulation());
        const float modAngle = a0 + mod * (a1 - a0);
        if (std::abs (modAngle - angle) > 0.02f)
        {
            juce::Path modArc;
            modArc.addCentredArc (centre.x, centre.y, radius + 4.0f, radius + 4.0f, 0.0f, angle, modAngle, true);
            g.setColour (Theme::cyan.withAlpha (0.55f));
            g.strokePath (modArc, juce::PathStrokeType (1.6f));
        }
        Theme::glowDot (g, polar (centre, radius + 4.0f, modAngle), 2.2f, Theme::cyan);
    }

    const auto p1 = polar (centre, capR * 0.2f, angle), p2 = polar (centre, capR * 0.94f, angle);
    g.setColour (accent.withAlpha ((hot ? 0.5f : 0.3f) * alpha));
    g.drawLine ({ p1, p2 }, juce::jmax (3.5f, capR * 0.22f));
    g.setColour (accent.withAlpha (alpha));
    g.drawLine ({ p1, p2 }, juce::jmax (2.0f, capR * 0.12f));

    auto t = textArea;
    g.setFont (Theme::sans (compact ? 9.5f : 10.5f, true).withExtraKerningFactor (0.12f));
    g.setColour ((hot ? accent : juce::Colour (0xffc9b48d)).withAlpha (alpha));
    g.drawText (label, t.removeFromTop (textH * 0.5f), juce::Justification::centred);
    g.setFont (Theme::mono (compact ? 9.5f : 11.5f));
    g.setColour (Theme::text.withAlpha (alpha));
    g.drawFittedText (getTextFromValue (getValue()), t.toNearestInt(), juce::Justification::centred, 1, 0.7f);
}

//==============================================================================
SegmentedSelector::SegmentedSelector (juce::RangedAudioParameter& parameter, juce::StringArray labelTexts, juce::Colour accentColour)
    : labels (std::move (labelTexts)), accent (accentColour),
      attachment (parameter, [this] (float v) { value = v; repaint(); })
{
    attachment.sendInitialUpdate();
}

int SegmentedSelector::indexAt (juce::Point<float> p) const
{
    if (labels.isEmpty())
        return -1;
    return juce::jlimit (0, labels.size() - 1, (int) (p.x / ((float) getWidth() / (float) labels.size())));
}

void SegmentedSelector::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float cellWidth = bounds.getWidth() / (float) labels.size();
    for (int i = 0; i < labels.size(); ++i)
    {
        const auto cell = juce::Rectangle<float> (bounds.getX() + cellWidth * (float) i, bounds.getY(), cellWidth, bounds.getHeight()).reduced (2.0f, 1.0f).withTrimmedBottom (2.0f);
        const float weight = juce::jlimit (0.0f, 1.0f, 1.0f - std::abs (value - (float) i));   // Morph lights its two neighbours
        const bool hasIcon = i < (int) icons.size() && icons[(size_t) i] != nullptr;
        const bool lamp = ! hasIcon && cell.getWidth() >= (float) labels[i].length() * 7.0f + 22.0f;
        const auto textArea = Theme::drawKey (g, cell, weight, i == hovered, accent, lamp);
        const auto ink = Theme::keyInk (accent, weight);
        if (hasIcon)
            icons[(size_t) i] (g, cell.reduced (cell.getWidth() * 0.2f, cell.getHeight() * 0.28f), ink);
        else
        {
            g.setColour (ink);
            g.setFont (Theme::sans (juce::jmin (12.5f, cell.getHeight() * 0.48f), true));
            g.drawFittedText (labels[i], textArea.toNearestInt().reduced (2, 0), juce::Justification::centred, 1, 0.7f);
        }
    }
}

void SegmentedSelector::mouseDown (const juce::MouseEvent& e)
{
    const int index = indexAt (e.position);
    if (index >= 0 && std::abs (value - (float) index) > 0.001f)
        attachment.setValueAsCompleteGesture ((float) index);
}

void SegmentedSelector::mouseMove (const juce::MouseEvent& e)
{
    const int index = indexAt (e.position);
    if (index != hovered)
    {
        hovered = index;
        repaint();
    }
}

void SegmentedSelector::mouseExit (const juce::MouseEvent&)
{
    hovered = -1;
    repaint();
}

//==============================================================================
NeonToggle::NeonToggle (const juce::String& text, juce::Colour accentColour)
    : juce::ToggleButton (text), accent (accentColour)
{
}

void NeonToggle::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    const auto bounds = getLocalBounds().toFloat().reduced (1.0f);
    const bool on = getToggleState();
    const auto text = Theme::drawKey (g, bounds, on ? 1.0f : 0.0f, highlighted, accent, true);
    g.setColour (Theme::keyInk (accent, on ? 1.0f : 0.0f));
    g.setFont (Theme::sans (13.0f, true));
    g.drawText (getButtonText(), text, juce::Justification::centred);
}

//==============================================================================
NeonButton::NeonButton (const juce::String& text, juce::Colour accentColour, bool drawDice)
    : juce::Button (text), accent (accentColour), dice (drawDice)
{
}

void NeonButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    // a red lit key; it flares when pressed
    auto bounds = getLocalBounds().toFloat().reduced (2.0f);
    const float glow = juce::jlimit (0.0f, 1.0f, flash + (down ? 0.6f : highlighted ? 0.25f : 0.0f));
    if (glow > 0.0f)
    {
        g.setColour (accent.withAlpha (0.25f * glow));
        g.fillRoundedRectangle (bounds.expanded (3.0f), bounds.getHeight() * 0.5f + 3.0f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (bounds.translated (0, 2.0f), bounds.getHeight() * 0.5f);
    if (down) bounds = bounds.translated (0, 1.0f);
    juce::ColourGradient body (accent.brighter (0.5f + 0.3f * glow), bounds.getCentreX(), bounds.getY(), accent.darker (0.7f), bounds.getCentreX(), bounds.getBottom(), false);
    body.addColour (0.6, accent.darker (0.1f));
    g.setGradientFill (body);
    g.fillRoundedRectangle (bounds, bounds.getHeight() * 0.5f);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawHorizontalLine ((int) bounds.getY() + 2, bounds.getX() + bounds.getHeight() * 0.5f, bounds.getRight() - bounds.getHeight() * 0.5f);

    auto content = bounds;
    if (dice)
    {
        const auto die = content.removeFromLeft (bounds.getHeight()).reduced (6.0f);
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::rotation (0.25f + flash * 1.5f, die.getCentreX(), die.getCentreY()));
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.fillRoundedRectangle (die, 3.0f);
        g.setColour (accent.darker (0.5f));
        const float pip = die.getWidth() * 0.16f;
        const float pips[5][2] { { 0.25f, 0.25f }, { 0.75f, 0.25f }, { 0.5f, 0.5f }, { 0.25f, 0.75f }, { 0.75f, 0.75f } };
        for (const auto& pp : pips)
            g.fillEllipse (juce::Rectangle<float> (pip, pip).withCentre ({ die.getX() + die.getWidth() * pp[0], die.getY() + die.getHeight() * pp[1] }));
    }
    g.setColour (juce::Colours::white);
    g.setFont (Theme::titleForCap (juce::jmin (13.0f, bounds.getHeight() * 0.42f)).withExtraKerningFactor (0.12f));
    g.drawText (getButtonText(), content, juce::Justification::centred);
}

//==============================================================================
NeonLookAndFeel::NeonLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, Theme::cyan);
    setColour (juce::ComboBox::arrowColourId, Theme::cyan);
    setColour (juce::PopupMenu::backgroundColourId, Theme::panel);
    setColour (juce::PopupMenu::textColourId, Theme::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::copperDark);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void NeonLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    // an amber LCD window
    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.0f);
    const float alpha = box.isEnabled() ? 1.0f : 0.35f;
    g.setColour (Theme::lcd.withAlpha (alpha));
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::black, 0, bounds.getY(), juce::Colours::transparentBlack, 0, bounds.getY() + 5.0f, false));
    g.fillRoundedRectangle (bounds.withHeight (6.0f), 4.0f);
    g.setColour ((box.isMouseOver() ? Theme::copper : juce::Colour (0xff3b3127)).withAlpha (alpha));
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

    juce::Path arrow;
    const float cx = bounds.getRight() - 14.0f, cy = bounds.getCentreY();
    arrow.addTriangle (cx - 4.0f, cy - 2.5f, cx + 4.0f, cy - 2.5f, cx, cy + 3.5f);
    g.setColour (Theme::cyan.withAlpha (0.8f * alpha));
    g.fillPath (arrow);
}

juce::Font NeonLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return Theme::mono (13.0f, true);
}

juce::Font NeonLookAndFeel::getPopupMenuFont()
{
    return Theme::mono (14.0f, true);
}

void NeonLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (Theme::panel);
    g.setColour (Theme::copper.withAlpha (0.6f));
    g.drawRect (0, 0, width, height, 1);
}
