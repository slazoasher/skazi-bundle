#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    const juce::Colour graphite { 0xff141416 }, ink { 0xffece8e0 }, dim { 0xff8d8a84 };

    juce::Font font (float size, bool bold = true) { return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain)); }
    juce::Colour accent (int device) { return juce::Colour (art::look (device).accent); }

    // Drawn in software, then uploaded once: redrawing it live would stall some hosts.
    juce::Image render (int w, int h, float scale, bool alpha, const std::function<void (juce::Graphics&)>& draw)
    {
        juce::Image img (alpha ? juce::Image::ARGB : juce::Image::RGB, juce::roundToInt (w * scale), juce::roundToInt (h * scale), true, juce::SoftwareImageType());
        {
            juce::Graphics g (img);
            g.addTransform (juce::AffineTransform::scale (scale));
            draw (g);
        }
        return juce::NativeImageType().convert (img);
    }
}

//==============================================================================
void DeviceLookAndFeel::setDevice (int d)
{
    device = d;
    const auto a = accent (d);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1c1c1f));
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, a);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    setColour (juce::Slider::textBoxTextColourId, ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::highlightColourId, a.withAlpha (0.5f));
    setColour (juce::CaretComponent::caretColourId, a);
}

void DeviceLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto& lk = art::look (device);
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto m = area.getCentre();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.0f;
    const float angle = start + pos * (end - start);
    const auto a = accent (device).withMultipliedBrightness (s.isMouseOverOrDragging() ? 1.15f : 1.0f);

    juce::Path track, value;
    track.addCentredArc (m.x, m.y, r, r, 0, start, end, true);
    value.addCentredArc (m.x, m.y, r, r, 0, start, angle, true);
    const juce::PathStrokeType stroke (3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.strokePath (track, stroke);
    g.setColour (a);
    if (pos > 0.001f) g.strokePath (value, stroke);

    const float k = r - 7.0f;
    const juce::Colour base (lk.knob);
    const auto cap = juce::Rectangle<float> (k * 2, k * 2).withCentre (m);
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.6f), m.translated (0, 5), juce::Colours::transparentBlack, m.translated (k * 1.25f, 5), true));
    g.fillEllipse (cap.expanded (k * 0.25f).translated (0, 5));
    g.setGradientFill (juce::ColourGradient (base.brighter (0.35f), m.x, cap.getY(), base.darker (1.1f), m.x, cap.getBottom(), false));
    g.fillEllipse (cap);
    juce::Path ridges;
    for (int i = 0; i < 24; ++i)
    {
        const float t = angle + i * juce::MathConstants<float>::twoPi / 24.0f;
        ridges.startNewSubPath (m.getPointOnCircumference (k * 0.84f, t));
        ridges.lineTo (m.getPointOnCircumference (k * 0.98f, t));
    }
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.strokePath (ridges, juce::PathStrokeType (1.3f));
    g.setGradientFill (juce::ColourGradient (base.darker (0.12f), m.x, m.y - k * 0.78f, base.brighter (0.2f), m.x, m.y + k * 0.78f, false));
    g.fillEllipse (cap.reduced (k * 0.24f));
    g.setColour (juce::Colours::white.withAlpha (0.25f));
    g.drawEllipse (cap.reduced (0.7f), 1.0f);
    g.setColour (lk.darkPointer ? juce::Colour (0xff1d130c) : ink);
    g.drawLine ({ m.getPointOnCircumference (k * 0.25f, angle), m.getPointOnCircumference (k * 0.9f, angle) }, 3.0f);
}

void DeviceLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<int> (w, h).toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xff09090a));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (accent (device).withAlpha (box.isMouseOver (true) ? 0.9f : 0.45f));
    g.drawRoundedRectangle (r, 5.0f, 1.2f);
    juce::Path p;
    p.addTriangle (w - 22.0f, h * 0.42f, w - 12.0f, h * 0.42f, w - 17.0f, h * 0.62f);
    g.fillPath (p);
}
juce::Font DeviceLookAndFeel::getComboBoxFont (juce::ComboBox&) { return font (17.0f); }
juce::Font DeviceLookAndFeel::getPopupMenuFont() { return font (15.0f, false); }
juce::Font DeviceLookAndFeel::getTextButtonFont (juce::TextButton&, int) { return font (14.0f); }

juce::Label* DeviceLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (font (13.0f, false));
    return l;
}

void DeviceLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const auto a = accent (device);
    if (b.getToggleState())
        g.setColour (a);
    else
        g.setColour (juce::Colour (down ? 0xff0c0c0d : over ? 0xff36363a : 0xff26262a));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (a.withAlpha (over ? 0.9f : 0.4f));
    g.drawRoundedRectangle (r, 5.0f, 1.2f);
}

//==============================================================================
Knob::Knob (const juce::String& n) : name (n)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    slider.setTitle (n);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxTextColourId, ink);
    addAndMakeVisible (slider);
}
void Knob::paint (juce::Graphics& g)
{
    g.setFont (font (13.5f));
    g.setColour (ink);
    g.drawText (name, getLocalBounds().removeFromTop (18), juce::Justification::centred);
}
void Knob::resized() { slider.setBounds (getLocalBounds().withTrimmedTop (18)); }

//==============================================================================
DeviceStage::DeviceStage (MegaphoneAudioProcessor& p) : proc (p)
{
    setOpaque (true);
    setInterceptsMouseClicks (false, false);
    on = proc.apvts.getRawParameterValue (ParamIDs::power)->load();
}

// Rendered photo skins (off and lit). Machines without one keep the drawn art.
static juce::Image skin (int d, const char* state)
{
    int size = 0;
    if (auto* data = BinaryData::getNamedResource (("skin" + juce::String (d) + "_" + state + "_jpg").toRawUTF8(), size))
        return juce::ImageCache::getFromMemory (data, size);
    return {};
}

void DeviceStage::setDevice (int d)
{
    if (device == d)
        return;
    arrive = device < 0 ? 1.0f : 0.0f;
    device = d;
    if (arrive < 1.0f) on *= 0.15f; // the new machine warms up
    photo = skin (d, "off");
    lit = skin (d, "on");
}

void DeviceStage::tick()
{
    auto value = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    const float dt = 1.0f / 30.0f;
    time = std::fmod (time + dt, 3600.0f);
    on += ((value (ParamIDs::power) > 0.5f ? 1.0f : 0.0f) - on) * 0.12f;
    const float loud = std::sqrt (juce::jmin (1.0f, proc.outLevel.load() * 1.2f));
    level = juce::jmax (loud, level * 0.8f);
    signal += (proc.signal.load() - signal) * 0.6f;
    noise = value (ParamIDs::noise) * 0.01f;
    space += (value (ParamIDs::space) * 0.01f - space) * 0.15f;
    arrive = juce::jmin (1.0f, arrive + dt * 3.5f);
    repaint();
}

void DeviceStage::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    const float ease = 1.0f - (1.0f - arrive) * (1.0f - arrive);
    const float shake = on * (1.0f - signal) * 5.0f * std::sin (time * 90.0f);
    {
        // the whole picture shakes on BREAKUP; its lamps follow the voice
        juce::Graphics::ScopedSaveState s (g);
        g.addTransform (juce::AffineTransform::scale (1.015f, 1.015f, 560.0f, 210.0f).translated (shake, 0.0f));
        const juce::Rectangle<float> full (0, 0, (float) art::stageW, (float) art::stageH);
        g.drawImage (photo, full);
        g.setOpacity (juce::jlimit (0.0f, 1.0f, on * signal * ease * (0.45f + 0.8f * level)));
        g.drawImage (lit, full);
    }
    if (space > 0.01f)
    {
        const juce::Colour haze = juce::Colour (art::look (device).wall).brighter (0.5f);
        g.setGradientFill (juce::ColourGradient (haze.withAlpha (0.42f * space), 560, 230, haze.withAlpha (0.0f), 1060, 230, true));
        g.fillAll();
        // the echo: rings spreading through the room
        for (int i = 0; i < 4; ++i)
        {
            const float t = std::fmod (time * 0.4f + i * 0.25f, 1.0f);
            g.setColour (accent (device).withAlpha (0.3f * space * on * level * (1.0f - t)));
            g.drawEllipse (juce::Rectangle<float> (300 + 900 * t, 150 + 420 * t).withCentre ({ 560.0f, 230.0f }), 2.0f);
        }
    }
    // static in the air
    const int specks = (int) (on * juce::jmin (1.0f, noise * (0.3f + level) + (1.0f - signal) * 0.6f) * 420.0f);
    for (int i = 0; i < specks; ++i)
    {
        g.setColour (juce::Colours::white.withAlpha (0.06f + 0.3f * random.nextFloat()));
        g.fillRect (random.nextFloat() * getWidth(), random.nextFloat() * getHeight(), 1.0f + random.nextFloat() * 2.0f, 1.2f);
    }

    const auto& lk = art::look (device);
    g.setFont (font (30.0f));
    g.setColour (accent (device).withAlpha (0.35f + 0.65f * on));
    g.drawText (lk.name, 26, 18, 300, 34, juce::Justification::centredLeft);
    g.setFont (font (14.0f, false));
    g.setColour (ink.withAlpha (0.6f));
    g.drawText (juce::String ("EST. ") + lk.year, 27, 52, 200, 18, juce::Justification::centredLeft);
}

//==============================================================================
void DeviceButton::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto r = getLocalBounds().toFloat().reduced (2.0f);
    const auto a = accent (device);
    g.setColour (juce::Colour (selected ? 0xff2b2b2f : over ? 0xff222225 : 0xff18181a));
    g.fillRoundedRectangle (r, 6.0f);
    g.setOpacity (selected || over ? 1.0f : 0.62f);
    if (thumb.isValid())
        g.drawImage (thumb, r.withTrimmedBottom (18).reduced (4, 2), juce::RectanglePlacement::centred);
    g.setOpacity (1.0f);
    g.setFont (font (10.5f));
    g.setColour (selected ? a : dim);
    g.drawText (getName(), r.withTop (r.getBottom() - 18), juce::Justification::centred);
    if (selected)
    {
        g.drawRoundedRectangle (r, 6.0f, 1.6f);
    }
}

//==============================================================================
void MegaphoneAudioProcessorEditor::Canvas::paint (juce::Graphics& g)
{
    g.fillAll (graphite);
    g.setColour (juce::Colours::black); // the logo sits on black
    g.fillRect (0, 0, getWidth(), 64);
    const auto& lk = art::look (device);

    g.setFont (font (31.0f));
    g.setColour (ink);
    g.drawText ("MEGAPHONE", 22, 8, 230, 34, juce::Justification::centredLeft);
    g.setFont (font (11.5f, false));
    g.setColour (accent (device));
    g.drawText ("10 VOICE MACHINES  by ASHER SWISSA", 23, 41, 260, 14, juce::Justification::centredLeft);
    if (logo.isValid())
    {
        const float h = 44.0f, w = h * (float) logo.getWidth() / (float) logo.getHeight();
        g.drawImage (logo, juce::Rectangle<float> (getWidth() - 18.0f - w, 10.0f, w, h), juce::RectanglePlacement::centred);
    }

    const juce::Rectangle<float> panel (0, 560, (float) getWidth(), (float) getHeight() - 560);
    g.setGradientFill (juce::ColourGradient (juce::Colour (lk.panelTop), 0, panel.getY(), juce::Colour (lk.panelBottom), 0, panel.getBottom(), false));
    g.fillRect (panel);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.fillRect (panel.withHeight (1.2f));
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (956.0f, 578.0f, 1.2f, 236.0f);
}

//==============================================================================
MegaphoneAudioProcessorEditor::MegaphoneAudioProcessorEditor (MegaphoneAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    lnf.setDevice (0);
    setLookAndFeel (&lnf);
    canvas.logo = juce::ImageFileFormat::loadFrom (BinaryData::skazi_logo_png, BinaryData::skazi_logo_pngSize);
    addAndMakeVisible (canvas);
    canvas.addAndMakeVisible (stage);
    stage.setBounds (0, 64, art::stageW, art::stageH);

    // Picking a machine loads its first preset; the arrows walk through all of them.
    for (int d = 0; d < dev::numDevices; ++d)
    {
        auto b = std::make_unique<DeviceButton> (d);
        b->thumb = render (90, 63, 2.0f, true, [d] (juce::Graphics& g)
        {
            g.drawImage (skin (d, "on"), { -39.0f, 0, 168.0f, 63.0f });
        });
        b->onClick = [this, d] { proc.setCurrentProgram (d); };
        canvas.addAndMakeVisible (*b);
        b->setBounds (d * 112, 484, 112, 76);
        deviceButtons.push_back (std::move (b));
    }

    struct Item { const char* id; const char* name; int col, row; };
    const Item items[] {
        { ParamIDs::loCut, "LO CUT", 0, 0 }, { ParamIDs::hiCut, "HI CUT", 1, 0 }, { ParamIDs::body, "BODY", 2, 0 },
        { ParamIDs::drive, "DRIVE", 3, 0 }, { ParamIDs::damage, "DAMAGE", 4, 0 }, { ParamIDs::squash, "SQUASH", 5, 0 },
        { ParamIDs::noise, "NOISE", 0, 1 }, { ParamIDs::special, "SPECIAL", 1, 1 }, { ParamIDs::wobble, "WOBBLE", 2, 1 },
        { ParamIDs::breakup, "BREAKUP", 3, 1 }, { ParamIDs::space, "SPACE", 4, 1 }, { ParamIDs::size, "SIZE", 5, 1 },
        { ParamIDs::mix, "MIX", 6, 0 }, { ParamIDs::output, "OUTPUT", 6, 1 } };
    for (auto& it : items)
    {
        auto k = std::make_unique<Knob> (it.name);
        canvas.addAndMakeVisible (*k);
        k->setBounds (it.col == 6 ? 968 : 14 + it.col * 156, 572 + it.row * 126, it.col == 6 ? 140 : 150, 120);
        attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, it.id, k->slider));
        if (auto* param = proc.apvts.getParameter (it.id))
            k->slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        if (it.id == ParamIDs::special) specialKnob = k.get();
        knobs.push_back (std::move (k));
    }

    for (int d = 0; d < dev::numDevices; ++d)
    {
        juce::PopupMenu sub;
        for (int i = d; i < proc.getNumPrograms(); i += dev::numDevices)
            sub.addItem (i + 1, proc.getProgramName (i));
        presetBox.getRootMenu()->addSubMenu (art::look (d).name, sub);
    }
    presetBox.setJustificationType (juce::Justification::centred);
    presetBox.setTitle ("Preset");
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedId() > 0)
            proc.setCurrentProgram (presetBox.getSelectedId() - 1);
    };
    auto step = [this] (int delta)
    {
        const int count = proc.getNumPrograms();
        proc.setCurrentProgram ((proc.getCurrentProgram() + delta + count) % count);
    };
    prevButton.onClick = [step] { step (-1); };
    nextButton.onClick = [step] { step (1); };
    prevButton.setTitle ("Previous preset");
    nextButton.setTitle ("Next preset");
    randomButton.onClick = [this] { proc.randomise(); };
    powerButton.setClickingTogglesState (true);
    powerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ParamIDs::power, powerButton);
    for (juce::Component* comp : { (juce::Component*) &presetBox, (juce::Component*) &prevButton, (juce::Component*) &nextButton, (juce::Component*) &randomButton, (juce::Component*) &powerButton })
        canvas.addAndMakeVisible (comp);
    powerButton.setBounds (300, 15, 84, 34);
    prevButton.setBounds (400, 15, 36, 34);
    presetBox.setBounds (442, 15, 280, 34);
    nextButton.setBounds (728, 15, 36, 34);
    randomButton.setBounds (780, 15, 92, 34);
    sync();

    setResizable (true, true);
    setResizeLimits (designWidth / 2, designHeight / 2, designWidth * 2, designHeight * 2);
    getConstrainer()->setFixedAspectRatio ((double) designWidth / designHeight);
    setSize (designWidth, designHeight);
    startTimerHz (30);
}

MegaphoneAudioProcessorEditor::~MegaphoneAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MegaphoneAudioProcessorEditor::resized()
{
    canvas.setBounds (0, 0, designWidth, designHeight);
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) designWidth));
}

void MegaphoneAudioProcessorEditor::sync()
{
    const int preset = proc.randomised ? -1 : proc.getCurrentProgram();
    if (preset != shownPreset)
    {
        shownPreset = preset;
        if (preset < 0) presetBox.setText ("~ RANDOM ~", juce::dontSendNotification);
        else            presetBox.setSelectedId (preset + 1, juce::dontSendNotification);
    }
    const int d = (int) proc.apvts.getRawParameterValue (ParamIDs::device)->load();
    if (d != shownDevice)
    {
        shownDevice = d;
        lnf.setDevice (d);
        stage.setDevice (d);
        canvas.device = d;
        specialKnob->name = art::look (d).special;
        for (auto& b : deviceButtons) b->selected = b->device == d;
        canvas.repaint();
    }
}

void MegaphoneAudioProcessorEditor::timerCallback()
{
    sync();
    stage.tick();
}
