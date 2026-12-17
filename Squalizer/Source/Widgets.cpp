#include "Widgets.h"

namespace
{
    juce::Point<float> polar (juce::Point<float> centre, float radius, float angle)
    {
        return centre.translated (radius * std::sin (angle), -radius * std::cos (angle));
    }
}

//==============================================================================
Knob::Knob (const juce::String& labelText, bool isBipolar)
    : juce::Slider (RotaryHorizontalVerticalDrag, NoTextBox),
      label (labelText.toUpperCase()), bipolar (isBipolar)
{
    setRotaryParameters (juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
    setMouseDragSensitivity (baseSensitivity);
    setVelocityBasedMode (false);
    setRepaintsOnMouseActivity (true);
}

void Knob::mouseUp (const juce::MouseEvent& e)
{
    juce::Slider::mouseUp (e);
    if (e.mouseWasClicked() && ! e.mods.isAnyModifierKeyDown() && e.position.y > (float) getHeight() - 17.0f && isEnabled())
        showTextEntry();
}

void Knob::showTextEntry()
{
    entry = std::make_unique<juce::TextEditor>();
    entry->setFont (Theme::mono (12.0f, true));
    entry->setJustification (juce::Justification::centred);
    entry->setColour (juce::TextEditor::backgroundColourId, Theme::glass);
    entry->setColour (juce::TextEditor::textColourId, accent);
    entry->setColour (juce::TextEditor::outlineColourId, accent.withAlpha (0.6f));
    entry->setColour (juce::TextEditor::focusedOutlineColourId, accent);
    entry->setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.35f));
    entry->setColour (juce::CaretComponent::caretColourId, accent);
    entry->setText (getTextFromValue (getValue()), false);
    entry->setBounds (getLocalBounds().removeFromBottom (18).reduced (4, 0));
    addAndMakeVisible (*entry);
    entry->selectAll();
    entry->grabKeyboardFocus();

    juce::Component::SafePointer<Knob> safe (this);
    auto close = [safe] (bool apply)
    {
        // Deferred: the editor must not be deleted from inside its own callback.
        juce::MessageManager::callAsync ([safe, apply] { if (safe != nullptr) safe->closeTextEntry (apply); });
    };
    entry->onReturnKey = [close] { close (true); };
    entry->onEscapeKey = [close] { close (false); };
    entry->onFocusLost = [close] { close (false); };
}

void Knob::closeTextEntry (bool apply)
{
    if (entry == nullptr)
        return;
    if (apply)
    {
        const auto text = entry->getText().trim();
        if (text.isNotEmpty())
            setValue (getValueFromText (text), juce::sendNotificationSync);
    }
    entry.reset();
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    // Shift held when grabbing = 8x finer for the whole drag.
    setMouseDragSensitivity (e.mods.isShiftDown() ? baseSensitivity * 8 : baseSensitivity);
    juce::Slider::mouseDown (e);
}

void Knob::paint (juce::Graphics& g)
{
    // Console-style knob: matte charcoal body with a soft 3D shade, a thin value ring in the band colour and a white pointer.
    const auto bounds = getLocalBounds().toFloat();
    const auto labelArea = bounds.withHeight (15.0f);
    const auto valueArea = bounds.withTop (bounds.getBottom() - 15.0f);
    const auto knobArea = bounds.withTrimmedTop (16.0f).withTrimmedBottom (16.0f);
    const float size = juce::jmin (knobArea.getWidth() - 12.0f, knobArea.getHeight());
    const auto centre = knobArea.getCentre();
    const float radius = size * 0.5f - 1.0f;

    const bool active = isEnabled();
    const bool hot = isMouseOverOrDragging() && active;
    const auto rotary = getRotaryParameters();
    const float a0 = rotary.startAngleRadians, a1 = rotary.endAngleRadians;
    const float norm = (float) valueToProportionOfLength (getValue());
    const float angle = a0 + norm * (a1 - a0);
    const float origin = bipolar ? 0.5f : 0.0f;

    if (! active)
        g.beginTransparencyLayer (0.35f);

    // A printed scale, a black skirt and a chrome cap with a line in the band's colour.
    const float tickR = radius - 1.0f;
    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 10.0f;
        const bool big = i % 5 == 0;
        g.setColour (Theme::legendDim.withAlpha (big ? 1.0f : 0.8f));
        g.drawLine ({ polar (centre, tickR - (big ? 6.0f : 4.5f), a), polar (centre, tickR, a) }, big ? 1.6f : 1.1f);
    }
    if (bipolar)
    {
        g.setColour (accent);
        g.fillEllipse (juce::Rectangle<float> (3.0f, 3.0f).withCentre (polar (centre, tickR + 3.0f, a0 + 0.5f * (a1 - a0))));
    }
    if (scaleMin.isNotEmpty() && size > 70.0f)
    {
        g.setFont (Theme::mono (10.0f));
        g.setColour (Theme::legendDim);
        const auto pMin = polar (centre, tickR, a0), pMax = polar (centre, tickR, a1);
        g.drawText (scaleMin, juce::Rectangle<float> (40.0f, 10.0f).withCentre (pMin.translated (-8.0f, 10.0f)), juce::Justification::centred);
        g.drawText (scaleMax, juce::Rectangle<float> (40.0f, 10.0f).withCentre (pMax.translated (8.0f, 10.0f)), juce::Justification::centred);
    }

    const float bodyR = radius * 0.74f;
    Theme::dome (g, centre, bodyR, hot ? 1.2f : 1.0f);
    const float capR = bodyR * 0.66f;
    {
        static const juce::uint32 stops[] = { 0xffe6e9ec, 0xff8c939a, 0xfff7f9fa, 0xff7f868d, 0xffe2e6ea, 0xff878e95, 0xfff1f4f6, 0xffe6e9ec };
        const int segs = 48;
        for (int i = 0; i < segs; ++i)
        {
            const float f = (float) i / (float) segs * 7.0f;
            const int k = juce::jmin ((int) f, 6);
            juce::Path wedge;
            wedge.addPieSegment (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, (float) i * juce::MathConstants<float>::twoPi / (float) segs,
                                 (float) (i + 1) * juce::MathConstants<float>::twoPi / (float) segs + 0.01f, 0.0f);
            g.setColour (juce::Colour (stops[k]).interpolatedWith (juce::Colour (stops[k + 1]), f - (float) k));
            g.fillPath (wedge);
        }
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (juce::Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (centre), 1.0f);
    }
    const auto p1 = polar (centre, capR * 0.25f, angle), p2 = polar (centre, capR * 0.95f, angle);
    g.setColour (accent.withAlpha (0.35f));
    g.drawLine ({ p1, p2 }, juce::jmax (3.5f, capR * 0.22f));
    g.setColour (hot ? accent.brighter (0.2f) : accent);
    g.drawLine ({ p1, p2 }, juce::jmax (2.0f, capR * 0.13f));

    Theme::legendText (g, label, labelArea, juce::Justification::centred, hot ? Theme::legend.brighter (0.3f) : Theme::legend.withAlpha (0.85f), 0.12f, 10.5f);
    g.setFont (Theme::mono (11.5f, true));
    g.setColour (hot ? accent.brighter (0.3f) : Theme::legend);
    g.drawFittedText (getTextFromValue (getValue()), valueArea.toNearestInt(), juce::Justification::centred, 1, 0.7f);

    if (! active)
        g.endTransparencyLayer();
}

//==============================================================================
LedSelector::LedSelector (juce::RangedAudioParameter& parameter, juce::StringArray labelTexts, bool isVertical)
    : labels (std::move (labelTexts)), vertical (isVertical),
      attachment (parameter, [this] (float v) { value = v; repaint(); })
{
    attachment.sendInitialUpdate();
}

int LedSelector::indexAt (juce::Point<float> p) const
{
    if (labels.isEmpty())
        return -1;
    const float along = vertical ? p.y / (float) getHeight() : p.x / (float) getWidth();
    return juce::jlimit (0, labels.size() - 1, (int) (along * (float) labels.size()));
}

void LedSelector::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float cellWidth = bounds.getWidth() / (float) labels.size();
    const int selected = juce::roundToInt (value);

    if (vertical)
    {
        const float cellHeight = bounds.getHeight() / (float) labels.size();
        for (int i = 0; i < labels.size(); ++i)
        {
            const auto cell = juce::Rectangle<float> (bounds.getX(), bounds.getY() + cellHeight * (float) i, bounds.getWidth(), cellHeight).reduced (0.0f, 4.0f);
            const bool isOn = i == selected;
            const auto capArea = cell.reduced (2.0f, 0.0f);
            Theme::buttonCap (g, capArea, isOn || i == pressed, i == hovered, Theme::amber, isOn ? 1.0f : 0.0f);
            const auto text = capArea.translated (0.0f, (isOn || i == pressed) ? 1.5f : 0.0f);
            if (isOn)
            {
                g.setFont (Theme::face (11.5f).withExtraKerningFactor (0.1f));
                g.setColour (Theme::keyInk (Theme::amber, true));
                g.drawText (labels[i], text, juce::Justification::centred);
            }
            else
                Theme::legendText (g, labels[i], text, juce::Justification::centred, Theme::legend.withAlpha (0.75f), 0.1f, 11.0f);
        }
        return;
    }

    for (int i = 0; i < labels.size(); ++i)
    {
        const auto cell = juce::Rectangle<float> (bounds.getX() + cellWidth * (float) i, bounds.getY(), cellWidth, bounds.getHeight()).reduced (5.0f, 0.0f);
        const bool isOn = i == selected;
        const auto capArea = cell.reduced (0.0f, 3.0f);
        Theme::buttonCap (g, capArea, isOn || i == pressed, i == hovered, Theme::amber, isOn ? 1.0f : 0.0f);
        const auto text = capArea.translated (0.0f, (isOn || i == pressed) ? 1.5f : 0.0f);
        if (isOn)
        {
            g.setFont (Theme::face (12.0f).withExtraKerningFactor (0.1f));
            g.setColour (Theme::keyInk (Theme::amber, true));
            g.drawText (labels[i], text, juce::Justification::centred);
        }
        else
            Theme::legendText (g, labels[i], text, juce::Justification::centred, Theme::legend.withAlpha (0.75f), 0.1f, 11.5f);
    }
}

void LedSelector::mouseDown (const juce::MouseEvent& e)
{
    pressed = indexAt (e.position);
    if (pressed >= 0 && std::abs (value - (float) pressed) > 0.001f)
        attachment.setValueAsCompleteGesture ((float) pressed);
    repaint();
}

void LedSelector::mouseUp (const juce::MouseEvent&)
{
    pressed = -1;
    repaint();
}

void LedSelector::mouseMove (const juce::MouseEvent& e)
{
    const int index = indexAt (e.position);
    if (index != hovered)
    {
        hovered = index;
        repaint();
    }
}

void LedSelector::mouseExit (const juce::MouseEvent&)
{
    hovered = -1;
    repaint();
}

//==============================================================================
LedToggle::LedToggle (const juce::String& text, juce::Colour colour)
    : juce::ToggleButton (text), ledColour (colour)
{
}

void LedToggle::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto cap = getLocalBounds().toFloat().reduced (2.0f, 3.0f);
    const bool on = getToggleState();
    Theme::buttonCap (g, cap, on || down, highlighted, ledColour, on ? 1.0f : 0.0f);
    if (on || down)
        cap = cap.translated (0.0f, 1.5f);

    Theme::led (g, { cap.getX() + 13.0f, cap.getCentreY() }, 3.4f, ledColour, on ? 1.0f : 0.0f);
    if (on)
    {
        g.setFont (Theme::face (11.5f).withExtraKerningFactor (0.12f));
        g.setColour (Theme::keyInk (ledColour, true));
        g.drawText (getButtonText(), cap.withTrimmedLeft (20.0f), juce::Justification::centred);
    }
    else
        Theme::legendText (g, getButtonText(), cap.withTrimmedLeft (20.0f), juce::Justification::centred, Theme::legend.withAlpha (0.8f), 0.12f, 11.5f);
}

//==============================================================================
PanelButton::PanelButton (const juce::String& text) : juce::Button (text)
{
}

void PanelButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto cap = getLocalBounds().toFloat().reduced (2.0f, 3.0f);
    const bool sunk = down || flash > 0.6f;
    Theme::buttonCap (g, cap, sunk, highlighted, Theme::amber, juce::jlimit (0.0f, 1.0f, flash));
    if (sunk)
        cap = cap.translated (0.0f, 1.5f);
    Theme::legendText (g, getButtonText(), cap, juce::Justification::centred,
                       Theme::legend.interpolatedWith (Theme::amber, juce::jlimit (0.0f, 1.0f, flash)), 0.12f, 11.5f);
}

//==============================================================================
PanelLookAndFeel::PanelLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, Theme::amber);
    setColour (juce::ComboBox::arrowColourId, Theme::amber);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0a120d));
    setColour (juce::PopupMenu::textColourId, Theme::legend);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::amber.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, Theme::amber);
    setColour (juce::PopupMenu::headerTextColourId, Theme::legendDim);
}

void PanelLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (3.0f);
    Theme::recess (g, bounds, 2.0f);

    juce::Path arrow;
    const float cx = bounds.getRight() - 13.0f, cy = bounds.getCentreY();
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour ((box.isMouseOver (true) ? Theme::amber : Theme::amberDim));
    g.fillPath (arrow);
    Theme::glassSheen (g, bounds);
}

void PanelLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (6, 2, box.getWidth() - 26, box.getHeight() - 4);
    label.setFont (getComboBoxFont (box));
}

juce::Font PanelLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return Theme::mono (box.getHeight() < 30 ? 12.0f : 15.0f, true);
}

juce::Font PanelLookAndFeel::getPopupMenuFont()
{
    return Theme::face (14.0f, false);
}

void PanelLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (juce::Colour (0xff0a120d));
    g.setColour (Theme::bevel);
    g.drawRect (0, 0, width, height, 1);
}
