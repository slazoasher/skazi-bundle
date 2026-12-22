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
    const auto bounds = getLocalBounds().toFloat();
    const auto labelArea = bounds.withTop (bounds.getBottom() - 16.0f);
    const auto knobArea = bounds.withTrimmedBottom (18.0f);
    const float size = juce::jmin (knobArea.getWidth(), knobArea.getHeight());
    const auto centre = knobArea.getCentre();
    const float radius = size * 0.5f - 3.0f;

    const bool active = isEnabled();
    const bool hot = isMouseOverOrDragging() && active;
    const float alpha = active ? 1.0f : 0.3f;
    const auto rotary = getRotaryParameters();
    const float a0 = rotary.startAngleRadians, a1 = rotary.endAngleRadians;
    const float norm = (float) valueToProportionOfLength (getValue());
    const float angle = a0 + norm * (a1 - a0);
    const float origin = bipolar ? 0.5f : 0.0f;

    // The dial: a cream disc that fills with solid colour as the knob opens.
    {
        const float o = origin * (a1 - a0) + a0, disc = radius * 0.98f;
        g.setColour (Theme::ink.withAlpha (alpha));
        g.fillEllipse (juce::Rectangle<float> (disc * 2.0f, disc * 2.0f).withCentre (centre).expanded (2.0f));
        g.setColour (Theme::cream.withAlpha (alpha));
        g.fillEllipse (juce::Rectangle<float> (disc * 2.0f, disc * 2.0f).withCentre (centre));
        if (std::abs (angle - o) > 0.01f)
        {
            juce::Path wedge;
            wedge.addPieSegment (juce::Rectangle<float> (disc * 2.0f, disc * 2.0f).withCentre (centre), juce::jmin (o, angle), juce::jmax (o, angle), 0.0f);
            g.setColour ((hot ? accent.brighter (0.25f) : accent).withAlpha (alpha));
            g.fillPath (wedge);
            g.setColour (Theme::ink.withAlpha (alpha));
            g.drawLine ({ centre, polar (centre, disc, angle) }, 2.0f);
        }
    }

    // Printed scale.
    for (int i = 0; i <= 8; ++i)
    {
        const float a = a0 + (float) i / 8.0f * (a1 - a0);
        g.setColour (Theme::ink.withAlpha (alpha));
        g.drawLine ({ polar (centre, radius * 0.85f, a), polar (centre, radius * 0.97f, a) }, i % 4 == 0 ? 2.2f : 1.4f);
    }

    // Live modulation marker.
    if (modulation && active)
    {
        const float mod = juce::jlimit (0.0f, 1.0f, modulation());
        const float modAngle = a0 + mod * (a1 - a0);
        if (std::abs (modAngle - angle) > 0.02f)
        {
            juce::Path modArc;
            modArc.addCentredArc (centre.x, centre.y, radius * 0.62f, radius * 0.62f, 0.0f, angle, modAngle, true);
            g.setColour (Theme::side.withAlpha (0.8f));
            g.strokePath (modArc, juce::PathStrokeType (1.6f));
        }
        Theme::glowDot (g, polar (centre, radius * 0.62f, modAngle), 2.2f, Theme::side);
    }

    // Body: a fluted navy skirt under a satin cap.
    const float bodyRadius = radius * 0.54f, skirt = radius * 0.65f;
    const auto body = juce::Rectangle<float> (bodyRadius * 2.0f, bodyRadius * 2.0f).withCentre (centre);
    const auto skirtArea = juce::Rectangle<float> (skirt * 2.0f, skirt * 2.0f).withCentre (centre);
    g.setColour (juce::Colours::black.withAlpha (0.45f * alpha));
    g.fillEllipse (skirtArea.translated (0.0f, 2.5f).expanded (0.8f));
    g.setGradientFill (juce::ColourGradient (Theme::skirtTop, centre.x, skirtArea.getY(), Theme::skirtLow, centre.x, skirtArea.getBottom(), false));
    g.fillEllipse (skirtArea);
    const int flutes = 36;
    for (int i = 0; i < flutes; ++i)
    {
        const float a = angle + juce::MathConstants<float>::twoPi * (float) i / (float) flutes;
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawLine ({ polar (centre, bodyRadius, a), polar (centre, skirt, a) }, 1.2f);
    }
    g.setGradientFill (juce::ColourGradient (hot ? Theme::capTop.brighter (0.15f) : Theme::capTop, centre.translated (-bodyRadius * 0.4f, -bodyRadius * 0.8f),
                                             Theme::capLow, centre.translated (bodyRadius * 0.3f, bodyRadius), false));
    g.fillEllipse (body);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.3f), centre.x, body.getY(), juce::Colours::black.withAlpha (0.4f), centre.x, body.getBottom(), false));
    g.drawEllipse (body, 1.0f);

    // Pointer: a painted line running down the skirt.
    g.setColour (Theme::pointer.withAlpha (alpha));
    g.drawLine ({ polar (centre, bodyRadius * 0.9f, angle), polar (centre, skirt, angle) }, 2.4f);

    // Readout. Compact knobs show it above the knob while hovered, since the body is too small.
    if (! compact)
    {
        g.setColour (Theme::capText.withAlpha (alpha));
        g.setFont (Theme::mono (juce::jlimit (9.0f, 11.5f, size * 0.1f), true));
        g.drawFittedText (getTextFromValue (getValue()), body.reduced (4.0f).toNearestInt(), juce::Justification::centred, 2, 0.7f);
    }
    else if (hot)
    {
        const auto tag = bounds.withHeight (14.0f);
        g.setColour (Theme::background.withAlpha (0.9f));
        g.fillRect (tag);
        g.setColour (accent);
        g.setFont (Theme::mono (10.0f, true));
        g.drawFittedText (getTextFromValue (getValue()), tag.toNearestInt(), juce::Justification::centred, 1, 0.6f);
    }

    g.setFont (Theme::face (compact ? 10.0f : 11.0f));
    g.setColour ((Theme::ink).withAlpha (alpha));
    g.drawText (label, labelArea, juce::Justification::centred);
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
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    const float cellWidth = bounds.getWidth() / (float) labels.size();

    g.setColour (Theme::background.withAlpha (0.8f));
    g.fillRect (bounds);

    for (int i = 0; i < labels.size(); ++i)
    {
        const auto cell = juce::Rectangle<float> (bounds.getX() + cellWidth * (float) i, bounds.getY(), cellWidth, bounds.getHeight()).reduced (2.0f);
        const float weight = juce::jlimit (0.0f, 1.0f, 1.0f - std::abs (value - (float) i));
        const bool isOn = weight > 0.5f;
        const bool isHover = i == hovered;

        if (weight > 0.02f)
        {
            g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.45f * weight), cell.getTopLeft(), accent.withAlpha (0.12f * weight), cell.getBottomLeft(), false));
            g.fillRect (cell);
            juce::Path outline;
            outline.addRectangle (cell);
            Theme::glowStroke (g, outline, accent, 1.0f, 0.7f * weight);
        }
        if (weight < 0.98f)
        {
            g.setColour ((isHover ? accent.withAlpha (0.12f) : Theme::panelHi).withMultipliedAlpha (1.0f - weight));
            g.fillRect (cell);
            g.setColour (Theme::edge);
            g.drawRect (cell, 1.0f);
        }

        const auto colour = isOn ? Theme::text : (isHover ? accent : Theme::dim.brighter (0.4f));
        if (i < (int) icons.size() && icons[(size_t) i] != nullptr)
            icons[(size_t) i] (g, cell.reduced (cell.getWidth() * 0.2f, cell.getHeight() * 0.28f), colour);
        else
        {
            g.setColour (colour);
            g.setFont (Theme::mono (12.0f, true));
            g.drawText (labels[i], cell, juce::Justification::centred);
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
    const auto bounds = getLocalBounds().toFloat().reduced (2.0f);
    const bool on = getToggleState();
    const float alpha = isEnabled() ? 1.0f : 0.45f;
    juce::Graphics::ScopedSaveState save (g);
    if (alpha < 1.0f)
        g.beginTransparencyLayer (alpha);

    Theme::drawKey (g, bounds, on, highlighted ? 1.0f : 0.0f, accent);

    // Pilot lamp.
    const auto led = juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ bounds.getX() + 12.0f, bounds.getCentreY() });
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.fillEllipse (led.expanded (1.2f));
    g.setColour (on ? juce::Colours::white : juce::Colour (0xffa99f88));
    g.fillEllipse (led);

    g.setColour (on ? Theme::printOn (accent) : Theme::keyText);
    g.setFont (Theme::face (12.0f));
    g.drawText (getButtonText(), bounds.withTrimmedLeft (20.0f), juce::Justification::centred);
    if (alpha < 1.0f)
        g.endTransparencyLayer();
}

//==============================================================================
NeonButton::NeonButton (const juce::String& text, juce::Colour accentColour, bool drawDice)
    : juce::Button (text), accent (accentColour), dice (drawDice)
{
}

void NeonButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const auto bounds = getLocalBounds().toFloat().reduced (2.0f);
    const float glow = juce::jlimit (0.0f, 1.0f, flash + (down ? 0.6f : highlighted ? 0.25f : 0.0f));

    if (dice)
        Theme::drawKey (g, bounds, true, 0.0f, accent.brighter (0.35f * glow));
    else
        Theme::drawKey (g, bounds, false, 2.0f * glow);

    auto content = bounds;
    if (dice)
    {
        // A tilted die with five pips; it spins when the button flashes.
        const auto die = content.removeFromLeft (bounds.getHeight()).reduced (5.0f);
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::rotation (0.25f + flash * 1.5f, die.getCentreX(), die.getCentreY()));
        g.setColour (Theme::text);
        g.fillRoundedRectangle (die, 3.0f);
        g.setColour (juce::Colour (0xff101f40));
        const float pip = die.getWidth() * 0.16f;
        const float pips[5][2] { { 0.25f, 0.25f }, { 0.75f, 0.25f }, { 0.5f, 0.5f }, { 0.25f, 0.75f }, { 0.75f, 0.75f } };
        for (const auto& pp : pips)
            g.fillEllipse (juce::Rectangle<float> (pip, pip).withCentre ({ die.getX() + die.getWidth() * pp[0], die.getY() + die.getHeight() * pp[1] }));
    }

    g.setColour (dice ? Theme::printOn (accent) : Theme::keyText);
    g.setFont (Theme::face (13.0f));
    g.drawText (getButtonText(), content, juce::Justification::centred);
}

//==============================================================================
NeonLookAndFeel::NeonLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, Theme::text);
    setColour (juce::ComboBox::arrowColourId, Theme::side);
    setColour (juce::PopupMenu::backgroundColourId, Theme::panel);
    setColour (juce::PopupMenu::textColourId, Theme::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::side.withAlpha (0.35f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void NeonLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (2.0f);
    const auto accent = Theme::bass;
    const float alpha = box.isEnabled() ? 1.0f : 0.35f;

    Theme::drawScreen (g, bounds.reduced (1.0f), 3.0f);
    if (box.isMouseOver())
    {
        g.setColour (accent.withAlpha (0.5f * alpha));
        g.drawRoundedRectangle (bounds.reduced (1.0f), 3.0f, 1.0f);
    }

    juce::Path arrow;
    const float cx = bounds.getRight() - 14.0f, cy = bounds.getCentreY();
    arrow.addTriangle (cx - 5.0f, cy - 3.0f, cx + 5.0f, cy - 3.0f, cx, cy + 4.0f);
    g.setColour (accent.withAlpha (alpha));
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
    g.setColour (Theme::side.withAlpha (0.6f));
    g.drawRect (0, 0, width, height, 1);
}
