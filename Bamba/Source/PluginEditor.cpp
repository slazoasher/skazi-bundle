#include "PluginEditor.h"

using namespace juce;
using namespace bamba;

namespace
{
    Font mono (float size, float kern = 0.0f) { return skin::monoFont (size).withExtraKerningFactor (kern); }
    const Colour kGold (0xffffd94a), kFilt (0xff7affc0), kPitch (0xff7ad7ff), kSample (0xff6fc8ff), kTag (0xffffcc00);
}

void BambaDisplay::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    Path clip; clip.addRoundedRectangle (b, 8.0f);
    g.saveState();
    g.reduceClipRegion (clip);
    {
        ColourGradient bg (Colour (0xff0f2410), b.getCentreX(), b.getHeight() * 1.2f, Colour (0xff040904), b.getCentreX() + b.getWidth() * 0.7f, b.getHeight() * 1.2f, true);
        g.setGradientFill (bg);
        g.fillRect (b);
    }
    const auto in = b.reduced (40.0f, 0.0f).withTrimmedTop (30.0f).withTrimmedBottom (26.0f);

    const auto s = proc.settings();
    const int bars = s.bars;
    const double bpm = 120.0; // the drawing only needs the shape, not the real tempo
    const float lenSec = (float) (bars * 4 * 60.0 / bpm);
    const int shownType = s.type == RandomFx ? proc.engine.uiType.load() : s.type;

    // bar grid with labels
    const int beats = bars * 4;
    for (int i = 0; i <= beats; ++i)
    {
        const float x = in.getX() + in.getWidth() * i / beats;
        const bool bar = i % 4 == 0;
        if (beats > 32 && ! bar) continue;
        g.setColour (Colour (150, 255, 120).withAlpha (bar ? 0.12f : 0.05f));
        g.drawVerticalLine ((int) x, 6.0f, b.getBottom() - 18.0f);
        if (bar && i < beats && (bars <= 8 || (i / 4) % 2 == 0))
        {
            g.setColour (Colour (160, 255, 130).withAlpha (0.55f));
            g.setFont (mono (10.0f));
            g.drawText ("BAR " + String (i / 4 + 1), (int) x + 8, (int) b.getBottom() - 18, 60, 13, Justification::left);
        }
    }

    // the Splice sample, drawn where it plays inside the effect
    const auto smp = proc.getSample();
    if (smp != nullptr && s.sampleLevel > 0.0f && ! smp->overview.empty())
    {
        const double secs = s.sampleFit == FitOriginal ? smp->seconds() / std::exp2 (s.sampleTune / 12.0) : smp->seconds();
        const auto place = placeSample (s, secs, lenSec);
        const float x0 = in.getX() + (float) (place.start / lenSec) * in.getWidth();
        const float pw = (float) (place.length / lenSec) * in.getWidth();
        const float mid = in.getCentreY() + 4.0f, half = in.getHeight() * 0.36f;
        const int n = (int) smp->overview.size();
        Path wave;
        for (int i = 0; i < n; ++i)
        {
            const float x = x0 + pw * i / (n - 1);
            const float pk = smp->overview[(size_t) (s.sampleReverse ? n - 1 - i : i)] * half;
            if (x < in.getX() || x > in.getRight()) continue;
            wave.addRectangle (x, mid - pk, juce::jmax (1.0f, pw / n), pk * 2.0f);
        }
        g.setColour (kSample.withAlpha (0.10f + 0.22f * s.sampleLevel));
        g.fillPath (wave);
    }

    // curves
    const int w = (int) in.getWidth();
    const float top = in.getY() + 4, bot = in.getBottom() - 6, h = bot - top;
    const float prog = proc.engine.uiProgress.load();
    const int headX = prog >= 0.0f ? jlimit (0, w, roundToInt (prog * (float) w)) : -1;
    Path amp, trail, filt, pitch;
    Point<float> head;
    float headPitch = 0.0f;
    double rollPh = 0;
    const float rollAmt = shownType == SnareRoll ? 1.0f : (s.type == RandomFx ? 0.0f : s.roll);
    for (int x = 0; x <= w; ++x)
    {
        const float p = (float) x / w;
        auto sh = shapeAt (shownType, p, s.curve, lenSec);
        sh.pitch = bendPitch (sh.pitch, s.pitchCurve);
        float a = sh.amp;
        if (rollAmt > 0.0f)
        {
            double phase;
            if (s.rollRate == RollFree)
            {
                const float rise = std::pow (p, std::pow (2.0f, (s.curve - 0.5f) * 4.0f));
                rollPh += juce::jmin (64.0, 2.0 * std::pow (4.0, (double) rise) * std::exp2 ((double) s.rollShift)) * beats / (double) w;
                phase = rollPh - std::floor (rollPh);
            }
            else
            {
                const double hits = p * beats * rollHitsPerBeat (s.rollRate, p, s.rollShift);
                phase = hits - std::floor (hits);
            }
            const double k = 6.0 * std::pow (5.0, (s.rollDecay - 0.5) * 2.0);
            a *= 1.0f - rollAmt * (1.0f - (float) std::exp (-phase * k));
        }
        const float ya = bot - a * h, yf = bot - (sh.filter * s.sweep + (1.0f - s.sweep)) * h, yp = bot - sh.pitch * h;
        const float px = in.getX() + x;
        if (x == 0) { amp.startNewSubPath (px, ya); filt.startNewSubPath (px, yf); pitch.startNewSubPath (px, yp); }
        else        { amp.lineTo (px, ya); filt.lineTo (px, yf); pitch.lineTo (px, yp); }
        if (x <= headX) { if (x == 0) trail.startNewSubPath (px, ya); else trail.lineTo (px, ya); }
        if (x == headX) { head = { px, ya }; headPitch = sh.pitch; }
    }

    Path dashed, dotted;
    const float dashes[] = { 6.0f, 4.0f }, dots[] = { 2.0f, 4.0f };
    PathStrokeType (1.5f).createDashedStroke (dashed, filt, dashes, 2);
    PathStrokeType (1.5f).createDashedStroke (dotted, pitch, dots, 2);
    g.setColour (kFilt.withAlpha (0.8f));  g.fillPath (dashed);
    g.setColour (kPitch.withAlpha (0.8f)); g.fillPath (dotted);

    g.setColour (kTag.withAlpha (0.12f)); g.strokePath (amp, PathStrokeType (9.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (Colour (0xffffb400).withAlpha (0.3f)); g.strokePath (amp, PathStrokeType (4.5f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (kGold); g.strokePath (amp, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));

    // while it plays: the burnt trail, the head and the sparks it throws off
    if (headX >= 0)
    {
        g.setColour (Colour (0xfffff3c0)); g.strokePath (trail, PathStrokeType (2.5f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colour (255, 240, 180).withAlpha (0.35f));
        g.drawVerticalLine ((int) head.x, 6.0f, b.getBottom() - 18.0f);
        Random r ((int64) (Time::getMillisecondCounter() / 40));
        for (int i = 0; i < 16; ++i)
        {
            const float age = r.nextFloat();
            const auto sp = head.translated (-age * 60.0f - r.nextFloat() * 10.0f, (r.nextFloat() - 0.3f) * 30.0f * age + age * age * 40.0f);
            const auto c = i % 3 == 0 ? Colour (0xffff7a20) : Colour (0xffffd060);
            g.setColour (c.withAlpha (0.3f * (1.0f - age)));
            g.fillEllipse (sp.x - 4.0f, sp.y - 4.0f, 8.0f, 8.0f);
            g.setColour (c.withAlpha (1.0f - age));
            g.fillEllipse (sp.x - 1.5f, sp.y - 1.5f, 3.0f, 3.0f);
        }
        ColourGradient glow (Colours::white, head.x, head.y, Colour (255, 180, 0).withAlpha (0.0f), head.x + 26.0f, head.y, true);
        glow.addColour (0.25, Colour (0xffffe07a));
        glow.addColour (0.5, Colour (255, 200, 40).withAlpha (0.45f));
        g.setGradientFill (glow);
        g.fillEllipse (head.x - 26.0f, head.y - 26.0f, 52.0f, 52.0f);
    }

    // scan lines
    for (float y = 1.0f; y < b.getHeight(); y += 3.0f)
    {
        g.setColour (Colours::black.withAlpha (0.2f));
        g.fillRect (0.0f, y, b.getWidth(), 1.0f);
    }

    // info, legend and the launch readout
    static const char* names[] = { "UPLIFTER", "DOWNLIFTER", "NOISE SWEEP", "IMPACT", "SNARE ROLL", "REVERSE CRASH", "LASER", "SIREN", "SUB DROP", "RANDOM FX" };
    const String dot = String::fromUTF8 (" \xc2\xb7 ");
    String info = String (names[s.type]);
    if (s.type == RandomFx) info << " (" << names[shownType] << ")";
    info << dot << bars << (bars == 1 ? " BAR" : " BARS") << dot << (s.trigger == Sync ? "EACH NOTE PLAYS THE FULL LENGTH" : "PLAYS WHILE THE NOTE IS HELD");
    g.setFont (mono (11.0f, 0.14f));
    g.setColour (kTag);
    g.drawText (info, 12, 7, (int) b.getWidth() - 300, 15, Justification::left);

    int lx = (int) b.getRight() - 12;
    std::vector<std::pair<String, Colour>> legend { { "PITCH", kPitch }, { "FILTER", kFilt }, { "LEVEL", kGold } };
    if (smp != nullptr) legend.push_back ({ "SAMPLE", kSample });
    for (auto& [txt, c] : legend)
    {
        const int tw = (int) GlyphArrangement::getStringWidth (g.getCurrentFont(), txt) + 2;
        lx -= tw;
        g.setColour (c);
        g.drawText (txt, lx, 7, tw, 15, Justification::left);
        lx -= 14;
    }

    const String readout = headX >= 0
        ? "ALT " + skazi::formatValue (s.pitchFrom + (s.pitchTo - s.pitchFrom) * headPitch, "st") + dot
              + "T-" + String (jmax (0, (int) std::ceil ((1.0f - prog) * (float) bars - 0.001f))) + " BARS"
        : "ARMED" + dot + "T-" + String (bars) + (bars == 1 ? " BAR" : " BARS");
    g.setFont (mono (12.0f, 0.05f));
    const float rw = GlyphArrangement::getStringWidth (g.getCurrentFont(), readout) + 18.0f;
    const Rectangle<float> box (b.getRight() - 12.0f - rw, 27.0f, rw, 21.0f);
    g.setColour (Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (box, 3.0f);
    g.setColour (kTag.withAlpha (0.5f));
    g.drawRoundedRectangle (box, 3.0f, 1.0f);
    g.setColour (kTag);
    g.drawText (readout, box, Justification::centred);
    g.restoreState();
}

//==============================================================================
void Chips::paint (Graphics& g)
{
    const int n = labels.size();
    const float gap = 3.0f, w = (getWidth() - gap * (n - 1)) / n;
    for (int i = 0; i < n; ++i)
    {
        auto r = Rectangle<float> (i * (w + gap), 0, w, (float) getHeight()).reduced (0.5f);
        const bool on = i == selected;
        const bool lamp = r.getWidth() >= labels[i].length() * 6.4f + 22.0f;
        const auto text = skin::drawKeycap (g, r, on, false, skin::theme().accent, lamp);
        g.setColour (on ? skin::MetalLookAndFeel::inkOn (skin::theme().accent) : skin::theme().buttonText);
        g.setFont (skin::font (jmin (10.5f, r.getHeight() * 0.48f)));
        g.drawFittedText (labels[i], text.toNearestInt().reduced (2, 0), Justification::centred, 1);
    }
}

void Chips::mouseUp (const MouseEvent& e)
{
    if (labels.isEmpty() || ! getLocalBounds().contains (e.getPosition())) return;
    const int i = jlimit (0, labels.size() - 1, e.x * labels.size() / jmax (1, getWidth()));
    setSelected (i);
    if (onPick) onPick (i);
}

//==============================================================================
void SampleBrowser::refresh (bool isScanning)
{
    list = proc.browseList();
    scanning = isScanning;
    repaint();
}

void SampleBrowser::paint (Graphics& g)
{
    // a green LCD strip
    const Colour lcd (0xff9dff7a);
    auto b = getLocalBounds().toFloat();
    g.setColour (Colour (0xff081008));
    g.fillRoundedRectangle (b, 4.0f);
    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.7f), 0, 0, Colours::transparentBlack, 0, 4.0f, false));
    g.fillRoundedRectangle (b.withHeight (5.0f), 4.0f);
    g.setColour (Colour (0xff4a5038));
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);
    g.setColour (lcd);
    g.setFont (mono (13.0f));
    g.drawText ("<", 0, 0, 26, getHeight(), Justification::centred);
    g.drawText (">", getWidth() - 26, 0, 26, getHeight(), Justification::centred);

    auto text = getLocalBounds().reduced (32, 0);
    const String count = scanning ? String ("SCANNING...") : String ((int) list.size()) + " FOUND";
    g.setFont (mono (11.0f));
    g.setColour (lcd.withAlpha (0.8f));
    g.drawText (count, text, Justification::centredRight);

    const auto file = proc.getSampleFile();
    String name = String::fromUTF8 ("SYNTH ONLY \xc2\xb7 PICK A RISER WITH < >"), info;
    if (proc.getSample() != nullptr && file != File())
    {
        name = file.getFileNameWithoutExtension();
        for (auto& e : proc.library->getEntries())
            if (e.file == file)
                info = String (RiserLibrary::kindName (e.kind)) + String::fromUTF8 (" \xc2\xb7 ") + String (e.seconds, 1) + " s";
        if (info.isEmpty())
            info = String (proc.getSample()->seconds(), 1) + " s";
    }
    text = text.withTrimmedRight (86);
    if (info.isNotEmpty())
    {
        g.setColour (kSample);
        g.drawText (info, text, Justification::centredRight);
        text = text.withTrimmedRight ((int) GlyphArrangement::getStringWidth (g.getCurrentFont(), info) + 10);
    }
    g.setColour (proc.getSample() != nullptr ? lcd : lcd.withAlpha (0.85f));
    g.drawFittedText (name.toUpperCase(), text, Justification::centredLeft, 1);
}

void SampleBrowser::mouseDown (const MouseEvent& e)
{
    if (e.x < 24)                    proc.stepSample (-1);
    else if (e.x >= getWidth() - 24) proc.stepSample (1);
    else                             showMenu();
    repaint();
}

void SampleBrowser::showMenu()
{
    const auto current = proc.getSampleFile();

    // One submenu per pack, shortest sample first inside each
    PopupMenu menu, packs;
    StringArray packNames;
    for (auto& e : list) packNames.addIfNotAlreadyThere (e.pack);
    packNames.sortNatural();
    for (auto& pack : packNames)
    {
        PopupMenu sub;
        bool here = false;
        for (auto& e : list)
            if (e.pack == pack)
            {
                here = here || e.file == current;
                sub.addItem (e.file.getFileNameWithoutExtension() + "   " + String (e.seconds, 1) + " s", true, e.file == current,
                             [this, f = e.file] { if (proc.loadSample (f)) proc.audition(); repaint(); });
            }
        packs.addSubMenu (pack, sub, true, nullptr, here);
    }

    const auto folder = proc.library->getFolder();
    if (list.empty())
        menu.addItem (scanning ? "Scanning for risers..." : "Nothing here: try ALL / ANY, or another folder", false, false, nullptr);
    else
    {
        menu.addSubMenu ("Splice risers (" + String ((int) list.size()) + ")", packs);
        menu.addItem ("Random one", [this]
        {
            if (! list.empty() && proc.loadSample (list[(size_t) Random::getSystemRandom().nextInt ((int) list.size())].file))
                proc.audition();
            repaint();
        });
    }
    menu.addSeparator();
    menu.addItem ("Load file...", [this]
    {
        chooser = std::make_unique<FileChooser> ("Load a riser, sweep or impact", proc.library->getFolder(), "*.wav;*.aif;*.aiff;*.flac");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& fc)
        {
            if (fc.getResult().existsAsFile() && proc.loadSample (fc.getResult()))
                proc.audition();
            repaint();
        });
    });
    menu.addItem ("Synth only (remove sample)", proc.getSample() != nullptr, false, [this] { proc.clearSample(); repaint(); });
    menu.addSeparator();
    menu.addItem ("Folder: " + folder.getFullPathName(), false, false, nullptr);
    menu.addItem ("Change folder...", [this]
    {
        chooser = std::make_unique<FileChooser> ("Folder with your Splice samples", proc.library->getFolder());
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories, [this] (const FileChooser& fc)
        {
            if (fc.getResult().isDirectory())
                proc.library->setFolder (fc.getResult());
        });
    });
    menu.addItem ("Rescan", [this] { proc.library->rescan(); });
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (this));
}

//==============================================================================
BambaEditor::BambaEditor (BambaProcessor& p)
    : EditorBase (p, "BAM", "BA", String::fromUTF8 ("RISER & FX MAKER  \xc2\xb7  BY ASHER SWISSA"),
                  String::fromUTF8 ("BAMBA v1.1  \xc2\xb7  VST3 / AU  \xc2\xb7  INSTRUMENT")),
      bp (p), display (p), browser (p)
{
    // LAUNCH CONTROL: olive drab enamel with hazard stripes, black military knobs, gold keys, green CRT
    auto& t = skin::theme();
    t.face = skin::Theme::Face::Enamel; t.hardware = true; t.hammertone = false; t.panelInset = true;
    t.faceTop = Colour (0xff383d2e); t.faceBottom = Colour (0xff2c3024); t.faceGrain = 0.06f;
    t.stripeA = Colour (0xffffcc00); t.stripeB = Colour (0xff151510);
    t.knob = skin::Theme::KnobStyle::Military; t.tick = Colour (0xffe9e2c4); t.knobRing = Colour (0xff5a6048);
    t.panelTop = Colour (0xff1c1f16); t.panelBottom = Colour (0xff1a1d14); t.panelEdge = Colour (0xff4a5038);
    t.panelTitle = Colour (0xffffcc00); t.monoPanelTitles = true;
    t.title1 = Colour (0xfff2e9c9); t.title2 = Colour (0xffffcc00); t.subtitle = Colour (0xffc9c09c); t.footerInk = Colour (0xffb5ad8a);
    t.engraveLight = false; t.titleCap = 29.0f; t.titleBaseline = 38.0f;
    t.label = Colour (0xffe9e2c4); t.caption = Colour (0xffb5ad8a); t.valueText = Colour (0xffffcc00); t.monoReadouts = true;
    t.buttonTop = Colour (0xff3a3f2c); t.buttonBottom = Colour (0xff1f2218); t.buttonText = Colour (0xffe9e2c4); t.buttonEdge = Colour (0xff0a0b07);
    t.accent = Colour (0xffffcc00); t.accentText = Colour (0xff1a1400);
    t.lamps = true; t.filledChoices = true;
    t.meterBg = Colour (0xff081008); t.meterLow = Colour (0xff9dff7a); t.meterMid = Colour (0xffffcc00); t.meterHigh = Colour (0xffff4a2a);
    t.ledMeters = true;
    t.screwHi = Colour (0xffe9e6dc); t.screwMid = Colour (0xff8a8a7e); t.screwLo = Colour (0xff33332c);
    t.screwLight = Colour (0xff8a8a7e); t.screwDark = Colour (0xff33332c); t.screwSlot = Colour (0xff22221c);
    t.logoBezel = Colour (0xffffcc00);
    t.comboBg = Colour (0xff081008); t.comboText = Colour (0xff9dff7a); t.comboEdge = Colour (0xff4a5038);
    t.footerRight = String::fromUTF8 ("SKAZI  \xc2\xb7  LAUNCH CONTROL");
    applyTheme();

    addAndMakeVisible (display);
    typeRow = &addChoiceRow ("type");
    triggerRow = &addChoiceRow ("trigger");
    barsBox = &addCombo ("bars");

    const auto red = Colour (0xffff5a2a), green = Colour (0xff7affc0);
    curve = &addKnob ("curve", "CURVE", skin::white, "%", 38);
    offset = &addKnob ("offset", "OFFSET", skin::white, "", 38);
    offset->setFormatter ([] (double v) { const int b = roundToInt (v); return String (b) + (b == 1 ? " bar" : " bars"); });
    noise = &addKnob ("noise", "NOISE", red, "%", 34);
    color = &addKnob ("color", "COLOR", red, "%", 34);
    color->setFormatter ([] (double v) { return v < 25 ? String ("WHITE") : v < 70 ? String ("PINK") : String ("BROWN"); });
    tone = &addKnob ("tone", "TONE", red, "%", 34);
    pfrom = &addKnob ("pfrom", "PITCH FROM", red, "st", 34);
    pto = &addKnob ("pto", "PITCH TO", red, "st", 34);
    pcurve = &addKnob ("pcurve", "PITCH CURVE", skin::white, "%", 38);
    pcurve->slider.setTooltip ("Shapes the pitch climb on its own: low = climbs early then glides, 50 = follows CURVE, high = saves the climb for the drop");
    sweep = &addKnob ("sweep", "FILTER SWEEP", red, "%", 66);
    reso = &addKnob ("reso", "RESO", red, "%", 34);
    roll = &addKnob ("roll", "ROLL", red, "%", 34);
    width = &addKnob ("width", "WIDTH", red, "%", 34);
    phaser = &addKnob ("phaser", "PHASER", red, "%", 34);
    reverb = &addKnob ("reverb", "REVERB", green, "%", 34);
    delay = &addKnob ("delay", "DELAY", green, "%", 34);
    gain = &addKnob ("gain", "GAIN", skin::white, "dB", 34);
    outMeter = &addMeter (p.engine.uiOut);
    rateRow = &addChoiceRow ("rrate");
    rdecay = &addKnob ("rdecay", "DECAY", red, "%", 34);
    rshift = &addKnob ("rshift", "RATE", red, "", 34);
    rshift->slider.setTooltip ("Moves the roll speed - automate it: in FREE it speeds up or slows down smoothly, "
                               "in BUILD and 1/2 .. 1/128 it steps along the grid (centre = the button you picked)");
    roll->slider.setTooltip ("Roll gate amount (SNARE ROLL always rolls fully)");
    rdecay->slider.setTooltip ("How short each roll hit is: low = smooth pulses, high = tight snare hits");

    // Splice layer
    const auto blue = Colour (0xff7ad7ff);
    smix = &addKnob ("smix", "SAMPLE", blue, "%", 34);
    synth = &addKnob ("synth", "SYNTH", red, "%", 34);
    synfx = &addKnob ("synfx", "SYNTH FX", green, "%", 34);
    smpfx = &addKnob ("smpfx", "SAMPLE FX", green, "%", 34);
    synfx->slider.setTooltip ("How much of the synth goes into the delay and reverb");
    smpfx->slider.setTooltip ("How much of the Splice sample goes into the delay and reverb");
    stune = &addKnob ("stune", "TUNE", blue, "st", 30);
    sshape = &addKnob ("sshape", "FOLLOW", blue, "%", 30);
    fitBox = &addCombo ("sfit");
    alignBox = &addCombo ("salign");
    revBtn = &addToggle ("srev", "REVERSE");
    addAndMakeVisible (browser);
    addAndMakeVisible (kindChips);
    addAndMakeVisible (lengthChips);
    addAndMakeVisible (playBtn);
    kindChips.onPick = [this] (int i) { bp.setBrowseFilter (i - 1, bp.getBrowseLength()); };
    lengthChips.onPick = [this] (int i) { bp.setBrowseFilter (bp.getBrowseKind(), i); };
    playBtn.onClick = [this] { bp.audition(); };
    playBtn.setTooltip ("Play the whole effect once (C3)");
    sshape->slider.setTooltip ("How much the sample follows BAMBA's own level and filter sweep");
    fitBox->setTooltip ("ORIGINAL keeps the sample's speed, STRETCH fits it to the bars at the same pitch, VARISPEED fits it like tape");
    alignBox->setTooltip ("ORIGINAL only: start with the note, or time it to end exactly on the drop");
    stune->slider.setTooltip ("Sample pitch in semitones (not in VARISPEED)");

    curve->slider.setTooltip ("How the effect builds: low = fast start, high = holds back then explodes");
    offset->slider.setTooltip ("SYNC mode: which bar the effect starts on");
    roll->slider.setTooltip ("Stutter gate that speeds up from 1/8 to 1/32 as it builds");

    setSize (1000, 744);
}

void BambaEditor::layout()
{
    display.setBounds (20, 68, 960, 204);
    typeRow->setBounds (20, 280, 960, 38);

    // Splice layer strip
    {
        const int sy = 326;
        panel ({ 20, sy, 960, 88 }, "SPLICE LAYER");
        playBtn.setBounds (32, sy + 34, 96, 22);
        label ({ 32, sy + 62, 100, 12 }, "YOUR RISERS");
        browser.setBounds (140, sy + 8, 500, 28);
        kindChips.setBounds (140, sy + 44, 330, 22);
        lengthChips.setBounds (478, sy + 44, 162, 22);
        put (*stune, 680, sy + 8, 30, 52);
        put (*sshape, 760, sy + 8, 30, 52);
        fitBox->setBounds (858, sy + 8, 112, 22);
        alignBox->setBounds (858, sy + 34, 112, 22);
        revBtn->setBounds (858, sy + 60, 112, 20);
    }

    // Roll with beat quantize, and the mixer between the sources and the FX
    {
        const int ry = 422;
        panel ({ 20, ry, 560, 96 }, "ROLL + QUANTIZE");
        label ({ 32, ry + 30, 300, 12 }, "FREE = SMOOTH SPEED-UP   BUILD = 1/4 > 1/8 > 1/16 > 1/32");
        rateRow->setBounds (32, ry + 48, 360, 34);
        put (*rshift, 398, ry + 26, 34, 52);
        put (*roll, 456, ry + 26, 34, 52);
        put (*rdecay, 514, ry + 26, 34, 52);

        panel ({ 588, ry, 392, 96 }, "MIXER");
        put (*synth, 600, ry + 26, 34, 80);
        put (*smix, 690, ry + 26, 34, 80);
        put (*synfx, 790, ry + 26, 34, 80);
        put (*smpfx, 880, ry + 26, 34, 80);
    }

    const int y = 526, h = 176;
    panel ({ 20, y, 220, h }, "LENGTH");
    triggerRow->setBounds (100, y + 6, 132, 20);
    label ({ 32, y + 38, 80, 12 }, "BARS");
    barsBox->setBounds (32, y + 52, 86, 24);
    put (*curve, 128, y + 32, 38, 56);
    put (*offset, 128, y + 100, 38, 56);
    put (*pcurve, 116, y + 100, 38, 62);

    panel ({ 248, y, 270, h }, "SOURCE");
    put (*noise, 258, y + 32, 34, 78);
    put (*color, 338, y + 32, 34, 78);
    put (*tone, 418, y + 32, 34, 78);
    put (*pfrom, 298, y + 104, 34, 78);
    put (*pto, 378, y + 104, 34, 78);

    panel ({ 526, y, 250, h }, "MOVEMENT");
    put (*sweep, 534, y + 40, 66, 90);
    put (*reso, 626, y + 32, 34, 70);
    put (*phaser, 696, y + 32, 34, 70);
    put (*width, 660, y + 104, 34, 70);

    panel ({ 784, y, 196, h }, "SPACE + OUT");
    put (*reverb, 790, y + 32, 34, 70);
    put (*delay, 862, y + 32, 34, 70);
    put (*gain, 826, y + 104, 34, 70);
    outMeter->setBounds (950, y + 34, 12, 128);
}

void BambaEditor::tick()
{
    display.repaint();

    // Pick up a finished scan, a new filter or a new sample.
    const bool scanning = bp.library->isScanning();
    const int ver = bp.library->getVersion(), kind = bp.getBrowseKind(), len = bp.getBrowseLength();
    if (ver != shownVersion || scanning != shownScanning || kind != shownKind || len != shownLength)
    {
        shownVersion = ver; shownScanning = scanning; shownKind = kind; shownLength = len;
        kindChips.setSelected (kind + 1);
        lengthChips.setSelected (len);
        browser.refresh (scanning);
    }
    alignBox->setEnabled (bp.settings().sampleFit == FitOriginal); // STRETCH and VARISPEED always fill the bars
    if (const int rr = (int) bp.v ("rrate"); rr != shownRollRate)
    {
        shownRollRate = rr; // RATE shows the speed it gives with the chosen mode
        rshift->setFormatter ([this] (double v) { return rollRateText ((int) bp.v ("rrate"), (float) v); });
    }
    if (bp.getSampleFile() != shownFile)
    {
        shownFile = bp.getSampleFile();
        browser.repaint();
    }
    offset->setVisible (false); // BAMBA now starts on notes only
}

void BambaEditor::paintExtras (Graphics& g)
{
    // the CRT sits in an olive bezel
    const auto r = display.getBounds().toFloat();
    g.setColour (Colour (0xff151510));
    g.fillRoundedRectangle (r.expanded (5.0f), 12.0f);
    g.setColour (Colour (0xff4a5038));
    g.fillRoundedRectangle (r.expanded (4.0f), 11.0f);
}
