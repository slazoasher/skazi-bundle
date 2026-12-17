#include "PluginEditor.h"

using namespace juce;
using namespace midigod;

namespace
{
    const Colour kGold (0xffe6b84a), kGoldLight (0xfff6dc8c), kGoldDark (0xff8a6a24), kPaper (0xffefe2c2), kInkHole (0xff2a1a04), kDim (0xffb9a77e);

    Font mono (float size, float kern = 0.0f) { return skin::monoFont (size).withExtraKerningFactor (kern); }

    // the walnut frame of the player piano roll
    Rectangle<float> screen (Graphics& g, Rectangle<float> b)
    {
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (b.translated (0, 4.0f), 8.0f);
        g.setColour (Colour (0xff1a1510));
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (kGoldDark);
        g.drawRoundedRectangle (b.reduced (1.0f), 8.0f, 2.0f);
        return b.reduced (7.0f);
    }

    void tag (Graphics& g, Rectangle<float> in, const String& text, Colour c = kGoldLight)
    {
        g.setFont (mono (10.5f, 0.1f));
        const float tw = jmin (in.getWidth() - 12.0f, GlyphArrangement::getStringWidth (g.getCurrentFont(), text) + 14.0f);
        g.setColour (Colour (26, 21, 16).withAlpha (0.85f));
        g.fillRoundedRectangle (in.getX() + 6, in.getY() + 4, tw, 17, 3);
        g.setColour (c);
        g.drawText (text, (int) in.getX() + 13, (int) in.getY() + 4, (int) tw - 10, 17, Justification::left, true);
    }

    void dashedBox (Graphics& g, Rectangle<float> r, Colour c, float width, float corner)
    {
        Path outline, dashed;
        outline.addRoundedRectangle (r, corner);
        const float dashes[] = { 7.0f, 5.0f };
        PathStrokeType (width).createDashedStroke (dashed, outline, dashes, 2);
        g.setColour (c);
        g.fillPath (dashed);
    }

    String noteName (int p) { return String (keyName (p)) + String (p / 12 - 2); } // C3 = 60

    String drumName (int p)
    {
        switch (p)
        {
            case KickNote: return "KICK";
            case RimNote: return "RIM";
            case SnareNote: return "SNARE";
            case ClapNote: return "CLAP";
            case HatNote: return "HAT";
            case OpenHatNote: return "OPEN";
            case RideNote: return "RIDE";
            case ShakerNote: return "SHAKE";
            default: return noteName (p);
        }
    }

    const String dot = String::fromUTF8 ("  \xc2\xb7  ");
}

//==============================================================================
void PianoRoll::paint (Graphics& g)
{
    auto in = screen (g, getLocalBounds().toFloat());
    const auto pat = proc.pattern();
    shown = pat;
    const double L = pat->lengthBeats;
    length = L;
    area = in.reduced (8.0f, 0.0f).withTrimmedTop (30.0f).withTrimmedBottom (8.0f);
    auto keys = area.removeFromLeft (40.0f);

    // rows: every pitch from lowest to highest, or one row per drum sound
    rows.clear();
    if (pat->drums)
    {
        for (auto& n : pat->notes) if (std::find (rows.begin(), rows.end(), n.pitch) == rows.end()) rows.push_back (n.pitch);
        std::sort (rows.rbegin(), rows.rend());
    }
    else if (! pat->notes.empty())
    {
        int lo = 127, hi = 0;
        for (auto& n : pat->notes) { lo = jmin (lo, n.pitch); hi = jmax (hi, n.pitch); }
        lo -= 2; hi += 2;
        while (hi - lo < 14) { --lo; ++hi; }
        for (int p = hi; p >= lo; --p) rows.push_back (p);
    }
    // the paper
    const auto paper = area.withTrimmedTop (-24.0f);
    g.setColour (kPaper);
    g.fillRoundedRectangle (paper, 3.0f);
    if (rows.empty())
    {
        tag (g, in, pat->title);
        g.setColour (kInkHole.withAlpha (0.5f));
        g.setFont (skin::titleFont (20.0f));
        g.drawText ("NO NOTES", area, Justification::centred);
        return;
    }

    const double beat = proc.uiBeat.load();
    auto playing = [&] (const Note& n) { return beat >= 0.0 && beat >= n.start && beat < n.start + n.length; };
    std::vector<int> sounding;
    for (auto& n : pat->notes) if (playing (n)) sounding.push_back (n.pitch);

    rowH = area.getHeight() / (float) rows.size();
    for (size_t r = 0; r < rows.size(); ++r)
    {
        const int p = rows[r];
        const auto row = Rectangle<float> (area.getX(), area.getY() + r * rowH, area.getWidth(), rowH);
        const int pc = p % 12;
        const bool isBlack = ! pat->drums && (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10);
        g.setColour (Colour (120, 90, 40).withAlpha (0.1f));
        g.drawHorizontalLine ((int) row.getBottom(), area.getX(), area.getRight());

        // the keyboard: a key goes down and lights up while its note plays
        const bool down = std::find (sounding.begin(), sounding.end(), p) != sounding.end();
        auto key = keys.withY (row.getY()).withHeight (rowH).reduced (0.0f, 0.5f);
        if (isBlack) key = key.withWidth (key.getWidth() * 0.62f);
        if (down)
            g.setGradientFill (ColourGradient (kGoldLight, key.getX(), 0, kGold, key.getRight(), 0, false));
        else if (isBlack)
            g.setGradientFill (ColourGradient (Colour (0xff2a2622), key.getX(), 0, Colour (0xff0b0a09), key.getRight(), 0, false));
        else
            g.setGradientFill (ColourGradient (Colour (0xffd9d2c0), key.getX(), 0, Colour (0xfffbf8f0), key.getRight(), 0, false));
        g.fillRoundedRectangle (key.withTrimmedLeft (-4.0f), 2.5f);
        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawHorizontalLine ((int) key.getBottom(), key.getX(), key.getRight());
        if (pat->drums || pc == 0 || rowH >= 11.0f)
        {
            g.setColour (isBlack && ! down ? kDim : kInkHole.withAlpha (0.7f));
            g.setFont (mono (jlimit (7.0f, 9.0f, rowH * 0.75f)));
            g.drawText (pat->drums ? drumName (p) : noteName (p), key.reduced (3.0f, 0.0f).toNearestInt(), Justification::centredRight);
        }
    }

    // beats and bars, printed on the paper
    const float w = area.getWidth();
    const bool manyBars = L > 64.0;
    for (int b = 0; b <= (int) L; ++b)
    {
        if (manyBars && b % 4 != 0) continue;
        const float x = area.getX() + (float) (b / L) * w;
        g.setColour (Colour (120, 90, 40).withAlpha (b % 16 == 0 ? 0.45f : b % 4 == 0 ? 0.3f : 0.12f));
        g.drawVerticalLine ((int) x, paper.getY(), area.getBottom());
    }

    auto rowY = [&] (int pitch)
    {
        const auto it = std::find (rows.begin(), rows.end(), pitch);
        return it == rows.end() ? -1.0f : area.getY() + (float) (it - rows.begin()) * rowH + rowH * 0.5f;
    };
    // slides: a line from the note into the one it glides to; dips: a tail falling off the note's end
    g.saveState();
    g.reduceClipRegion (area.toNearestInt());
    for (auto& n : pat->notes)
    {
        const float y0 = rowY (n.pitch);
        if (y0 < 0.0f) continue;
        const float x1 = area.getX() + (float) ((n.start + n.length) / L) * w;
        if (n.slide)
            for (auto& o : pat->notes)
                if (o.pitch != n.pitch && o.start > n.start && o.start < n.start + n.length)
                {
                    const float xs = area.getX() + (float) (o.start / L) * w, y1 = rowY (o.pitch);
                    g.setColour (Colour (0xffc8180a).withAlpha (0.7f));
                    g.drawLine (xs - 3.0f, y0, xs + 2.0f, y1, 1.6f);
                    break;
                }
        if (n.dip > 0.0f)
        {
            const float xa = area.getX() + (float) ((n.start + n.length * 0.4) / L) * w;
            const float drop = n.dip * kBendRangeSemis * rowH;
            Path tail;
            tail.startNewSubPath (xa, y0);
            tail.quadraticTo (x1 - 1.0f, y0, x1, y0 + drop);
            g.setColour (Colour (0xffc8180a).withAlpha (0.65f));
            g.strokePath (tail, PathStrokeType (1.5f));
        }
    }
    g.restoreState();

    for (auto& n : pat->notes)
    {
        const auto it = std::find (rows.begin(), rows.end(), n.pitch);
        if (it == rows.end()) continue;
        const float y = area.getY() + (float) (it - rows.begin()) * rowH;
        const float x = area.getX() + (float) (n.start / L) * w;
        const float nw = jmax (2.5f, (float) (n.length / L) * w - 1.0f);
        auto r = Rectangle<float> (x, y + 1.0f, nw, jmax (2.0f, rowH - 2.0f));
        // a punched slot in the paper (soft velocities punch a little lighter); lit while it plays
        const float hh = jlimit (2.0f, 7.0f, rowH - 2.0f);
        r = r.withSizeKeepingCentre (r.getWidth(), hh);
        const float a = 0.55f + 0.45f * n.velocity / 127.0f;
        if (playing (n))
        {
            g.setColour (kGoldLight.withAlpha (0.45f));
            g.fillRoundedRectangle (r.expanded (4.0f, 3.0f), hh);
            g.setColour (Colour (0xffffd36a));
        }
        else
            g.setColour (kInkHole.withAlpha (a));
        g.fillRoundedRectangle (r, hh * 0.5f);
        if (hasSel && n.pitch == selPitch && std::abs (n.start - selStart) < jmax (0.02, proc.editGrid() * 0.5))
        {
            g.setColour (Colour (0xffc8180a));
            g.drawRoundedRectangle (r.expanded (2.0f), hh * 0.5f + 1.0f, 1.6f);
        }
    }

    // edges of the roll curl into shadow
    g.setGradientFill (ColourGradient (Colour (60, 40, 10).withAlpha (0.35f), paper.getX(), 0, Colour (60, 40, 10).withAlpha (0.0f), paper.getX() + paper.getWidth() * 0.08f, 0, false));
    g.fillRect (paper);
    g.setGradientFill (ColourGradient (Colour (60, 40, 10).withAlpha (0.0f), paper.getRight() - paper.getWidth() * 0.08f, 0, Colour (60, 40, 10).withAlpha (0.35f), paper.getRight(), 0, false));
    g.fillRect (paper);

    // the brass read head
    if (beat >= 0.0)
    {
        const float x = area.getX() + (float) (beat / L) * w;
        g.setColour (kGoldLight.withAlpha (0.3f));
        g.fillRect (x - 8.0f, paper.getY(), 16.0f, paper.getHeight());
        ColourGradient head (kGoldDark, x - 3.0f, 0, kGoldDark, x + 3.0f, 0, false);
        head.addColour (0.5, kGoldLight);
        g.setGradientFill (head);
        g.fillRect (x - 3.0f, paper.getY(), 6.0f, paper.getHeight());
    }

    tag (g, in, pat->title);
    g.setFont (mono (9.5f));
    g.setColour (kInkHole.withAlpha (0.65f));
    const String hint = hasSel ? (pat->drums ? drumName (selPitch) : noteName (selPitch)) + " @ " + String (selStart + 1.0, 2) + dot + "ARROWS MOVE" + dot + "DEL REMOVES" + dot
                               : String ("CLICK A NOTE TO MOVE IT") + dot;
    g.drawText (hint + (pat->detail.isNotEmpty() ? pat->detail + dot : String()) + String ((int) pat->notes.size()) + " NOTES" + dot + String (roundToInt (proc.tempo())) + " BPM",
                in.withTrimmedRight (12.0f).withHeight (28.0f).toNearestInt(), Justification::centredRight);
}

const Note* PianoRoll::noteAt (Point<float> p) const
{
    if (shown == nullptr || rows.empty() || ! area.contains (p)) return nullptr;
    const int row = (int) ((p.y - area.getY()) / rowH);
    if (! isPositiveAndBelow (row, (int) rows.size())) return nullptr;
    const double beat = beatAt (p.x), slop = length * 3.0 / jmax (1.0f, area.getWidth()); // 3 px of grace for short notes
    for (auto& n : shown->notes)
        if (n.pitch == rows[(size_t) row] && beat >= n.start - slop && beat <= n.start + n.length + slop)
            return &n;
    return nullptr;
}

int PianoRoll::pitchStep (int pitch, int rowsDown) const
{
    // drum rows are separate sounds, so moving means the next sound; melodic rows are semitones
    if (shown != nullptr && shown->drums)
    {
        const auto it = std::find (rows.begin(), rows.end(), pitch);
        if (it == rows.end()) return pitch;
        return rows[(size_t) jlimit (0, (int) rows.size() - 1, (int) (it - rows.begin()) + rowsDown)];
    }
    return jlimit (0, 127, pitch - rowsDown);
}

bool PianoRoll::moveSelected (double newStart, int newPitch)
{
    if (! hasSel) return false;
    newStart = jlimit (0.0, length - proc.editGrid(), newStart);
    if (newPitch == selPitch && std::abs (newStart - selStart) < 1.0e-6) return true;
    if (! proc.moveNote (selPitch, selStart, newStart, newPitch))
    {
        hasSel = false; // it merged into another note
        return false;
    }
    selPitch = newPitch;
    selStart = newStart;
    repaint();
    return true;
}

void PianoRoll::mouseDown (const MouseEvent& e)
{
    grabKeyboardFocus();
    if (auto* n = noteAt (e.position))
    {
        hasSel = true;
        dragging = true;
        selPitch = downPitch = n->pitch;
        selStart = downStart = n->start;
        downPos = e.position;
    }
    else
        hasSel = false;
    repaint();
}

void PianoRoll::mouseDrag (const MouseEvent& e)
{
    if (! hasSel || ! dragging) return;
    const double grid = proc.editGrid();
    // ALT moves freely; otherwise the start snaps to the grid
    double start = downStart + (e.position.x - downPos.x) / jmax (1.0f, area.getWidth()) * length;
    if (! e.mods.isAltDown()) start = std::round (start / grid) * grid;
    const int rowsDown = roundToInt ((e.position.y - downPos.y) / rowH);
    moveSelected (start, pitchStep (downPitch, rowsDown));
}

void PianoRoll::mouseMove (const MouseEvent& e)
{
    setMouseCursor (noteAt (e.position) != nullptr ? MouseCursor::DraggingHandCursor : MouseCursor::NormalCursor);
}

bool PianoRoll::keyPressed (const KeyPress& key)
{
    if (! hasSel) return false;
    const double grid = proc.editGrid();
    const int code = key.getKeyCode();
    const bool drums = shown != nullptr && shown->drums;
    const int jump = key.getModifiers().isShiftDown() && ! drums ? 12 : 1;
    const double snapped = std::round (selStart / grid) * grid;
    if (code == KeyPress::leftKey)  { moveSelected (snapped - grid, selPitch); return true; }
    if (code == KeyPress::rightKey) { moveSelected (snapped + grid, selPitch); return true; }
    if (code == KeyPress::upKey)    { moveSelected (selStart, pitchStep (selPitch, -jump)); return true; }
    if (code == KeyPress::downKey)  { moveSelected (selStart, pitchStep (selPitch, jump)); return true; }
    if (code == KeyPress::deleteKey || code == KeyPress::backspaceKey)
    {
        proc.deleteNote (selPitch, selStart);
        hasSel = false;
        repaint();
        return true;
    }
    if (code == KeyPress::escapeKey) { hasSel = false; repaint(); return true; }
    return false;
}

//==============================================================================
void GodButton::paintButton (Graphics& g, bool over, bool down)
{
    // a gold sunburst with turning rays; it flares when pressed
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    if (flash > 0.0f || over)
    {
        const float glow = jmax (flash, 0.3f);
        for (int i = 3; i > 0; --i)
        {
            g.setColour (Colour (255, 214, 120).withAlpha (0.12f * glow));
            g.fillRoundedRectangle (r.expanded ((float) i * 2.0f), 12.0f + (float) i * 2.0f);
        }
    }
    if (down) r = r.reduced (1.5f);
    Path shape; shape.addRoundedRectangle (r, 10.0f);
    g.saveState();
    g.reduceClipRegion (shape);
    const auto c = Point<float> (r.getCentreX(), r.getY() + r.getHeight() * 0.6f);
    {
        ColourGradient sun (Colour (0xfffff4c8).brighter (0.2f * flash), c.x, c.y, Colour (0xff2a1c06), c.x + r.getWidth() * 0.62f, c.y, true);
        sun.addColour (0.35, kGold);
        sun.addColour (0.75, Colour (0xff7a5410));
        g.setGradientFill (sun);
        g.fillRect (r);
    }
    const float spin = (float) std::fmod (Time::getMillisecondCounterHiRes() * 0.001 * (0.15 + 1.5 * flash), MathConstants<double>::twoPi);
    const float rayR = r.getWidth() * 0.55f, step = degreesToRadians (18.0f), width = degreesToRadians (6.0f);
    for (float a = 0.0f; a < MathConstants<float>::twoPi; a += step)
    {
        Path ray;
        ray.addPieSegment (c.x - rayR, c.y - rayR, rayR * 2, rayR * 2, a + spin, a + spin + width, 0.0f);
        ColourGradient fade (Colours::white.withAlpha (0.35f), c.x, c.y, Colours::white.withAlpha (0.0f), c.x + rayR, c.y, true);
        g.setGradientFill (fade);
        g.fillPath (ray);
    }
    g.restoreState();
    g.setColour (kGoldLight);
    g.drawRoundedRectangle (r, 10.0f, 2.0f);
    g.setColour (Colours::white.withAlpha (0.7f));
    g.drawHorizontalLine ((int) r.getY() + 2, r.getX() + 10, r.getRight() - 10);

    const auto f = skin::titleFontForCap (27.0f).withExtraKerningFactor (0.08f);
    GlyphArrangement ga;
    ga.addLineOfText (f, "GOD MODE", 0.0f, 0.0f);
    const float tw = ga.getBoundingBox (0, -1, true).getWidth();
    skin::engraveAt (g, "GOD MODE", r.getCentreX() - tw * 0.5f, r.getY() + 62.0f, f, Colour (0xff2a1a04));
    g.setColour (Colour (0xff4a3208));
    g.setFont (skin::font (11.0f).withExtraKerningFactor (0.24f));
    g.drawText ("NEW VARIATION", r.withTop (r.getY() + 70.0f).withHeight (16.0f), Justification::centred);
}

//==============================================================================
void DragTile::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    const bool over = isMouseOver (true) || dragging;
    g.setGradientFill (ColourGradient (over ? Colour (0xff221c12) : Colour (0xff161412), 0, b.getY(), Colour (0xff0d0c0b), 0, b.getBottom(), false));
    g.fillRoundedRectangle (b, 8.0f);
    dashedBox (g, b, over ? kGoldLight : Colour (0xffd4af5a), 2.0f, 8.0f);

    // a little piece of piano roll
    auto in = b.reduced (16.0f, 0.0f);
    const auto icon = in.removeFromLeft (46.0f).withSizeKeepingCentre (46.0f, 46.0f);
    g.setColour (kPaper);
    g.fillRoundedRectangle (icon, 6.0f);
    g.setColour (kGoldDark);
    g.drawRoundedRectangle (icon.reduced (1.0f), 6.0f, 2.0f);
    g.setColour (kInkHole);
    g.fillRoundedRectangle (icon.getX() + 8.0f, icon.getY() + 12.0f, 16.0f, 5.0f, 2.0f);
    g.fillRoundedRectangle (icon.getX() + 20.0f, icon.getY() + 22.0f, 18.0f, 5.0f, 2.0f);
    g.fillRoundedRectangle (icon.getX() + 12.0f, icon.getY() + 32.0f, 12.0f, 5.0f, 2.0f);
    in.removeFromLeft (14.0f);

    skin::engraveAt (g, "DRAG MIDI", in.getX(), in.getCentreY() + 2.0f, skin::titleFontForCap (16.0f).withExtraKerningFactor (0.06f), kGoldLight);
    g.setColour (kDim);
    g.setFont (skin::font (10.0f).withExtraKerningFactor (0.12f));
    g.drawText ("ONTO A TRACK IN YOUR DAW", in.withTop (in.getCentreY() + 8.0f).withHeight (14.0f), Justification::centredLeft);
}

void DragTile::mouseDrag (const MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    const auto file = proc.writeMidiFile();
    if (! file.existsAsFile()) return;
    dragging = true;
    repaint();
    SafePointer<DragTile> safe (this);
    DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this, [safe]
    {
        if (safe != nullptr) { safe->dragging = false; safe->repaint(); }
    });
}

//==============================================================================
void DropZone::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.0f);
    const bool busy = proc.isAnalysing();
    {
        Graphics::ScopedSaveState ss (g);
        Path clip; clip.addRoundedRectangle (b, 8.0f);
        g.reduceClipRegion (clip);
        g.setColour (hover ? Colour (0xff1e180e) : Colour (0xff0d0c0b));
        g.fillRect (b);
        g.setColour (Colour (212, 175, 90).withAlpha (hover ? 0.09f : 0.05f));     // diagonal stripes
        for (float x = b.getX() - b.getHeight(); x < b.getRight(); x += 20.0f)
        {
            Path p;
            p.addQuadrilateral (x, b.getBottom(), x + 10.0f, b.getBottom(), x + 10.0f + b.getHeight(), b.getY(), x + b.getHeight(), b.getY());
            g.fillPath (p);
        }
    }
    dashedBox (g, b, hover || busy ? kGoldLight : proc.isFromAudio() ? Colour (0xff22e3a5) : kGoldDark, 2.0f, 8.0f);

    auto in = b.reduced (12.0f, 8.0f);
    const String head = busy ? "LISTENING..." : hover ? "LET GO TO CONVERT" : "DROP AUDIO HERE";
    const auto f = skin::titleFontForCap (16.0f).withExtraKerningFactor (0.1f);
    GlyphArrangement ga;
    ga.addLineOfText (f, head, 0.0f, 0.0f);
    const float tw = ga.getBoundingBox (0, -1, true).getWidth();
    auto top = in.removeFromTop (34.0f);
    skin::engraveAt (g, head, top.getCentreX() - tw * 0.5f, top.getBottom() - 6.0f, f, kGoldLight);

    g.setFont (skin::font (10.0f).withExtraKerningFactor (0.1f));
    g.setColour (proc.isFromAudio() && ! busy ? Colour (0xff22e3a5) : kDim);
    g.drawFittedText (proc.getAudioStatus().toUpperCase(), in.removeFromTop (30.0f).toNearestInt(), Justification::centred, 2);

    if (busy)
    {
        auto bar = in.removeFromTop (6.0f).reduced (40.0f, 0.0f);
        g.setColour (Colour (0xff1a1510));
        g.fillRoundedRectangle (bar, 3.0f);
        const float x = bar.getX() + (0.5f + 0.5f * std::sin (phase)) * bar.getWidth() * 0.7f;
        g.setColour (kGold);
        g.fillRoundedRectangle (x, bar.getY(), bar.getWidth() * 0.3f, bar.getHeight(), 3.0f);
    }
    else
    {
        g.setColour (Colour (0xff8a7a5a));
        g.setFont (skin::font (9.5f).withExtraKerningFactor (0.14f));
        g.drawText ("WAV  " + String::fromUTF8 ("\xc2\xb7") + "  MP3  " + String::fromUTF8 ("\xc2\xb7") + "  FLAC  " + String::fromUTF8 ("\xc2\xb7")
                        + "  AIFF  " + String::fromUTF8 ("\xc2\xb7") + "  OGG" + dot + "CLICK TO BROWSE",
                    in.removeFromTop (16.0f).toNearestInt(), Justification::centred);
    }
}

//==============================================================================
MidiGodEditor::MidiGodEditor (MidiGodProcessor& p)
    : EditorBase (p, "MIDI ", "GOD", String::fromUTF8 ("MIDI ARCHITECT + AUDIO TO MIDI  \xc2\xb7  BY ASHER SWISSA"),
                  String::fromUTF8 ("MIDI GOD v1.2  \xc2\xb7  QUANTIZE + NOTE EDIT \xc2\xb7  ROLL BASS \xc2\xb7 AUDIO TO MIDI  \xc2\xb7  VST3 / AU  \xc2\xb7  INSTRUMENT + MIDI OUT")),
      mp (p), roll (p), dragTile (p), dropZone (p)
{
    // PLAYER PIANO: black lacquer with gold pinstripes, gold-ringed knobs with cream caps, ivory keys
    auto& t = skin::theme();
    t.face = skin::Theme::Face::Enamel; t.hardware = true; t.hammertone = false;
    t.faceTop = Colour (0xff12100e); t.faceBottom = Colour (0xff090807); t.faceGrain = 0.02f; t.faceShade = 0.2f;
    t.trim = Colour (0xffd4af5a); t.trim2 = Colour (0xfff6dc8c); t.pinstripeY = 62; t.frame = Colour (0xffb8933f);
    t.knob = skin::Theme::KnobStyle::Gold; t.tick = Colour (0xffd4af5a);
    t.panelTop = Colour (0xff161412); t.panelBottom = Colour (0xff0d0c0b); t.panelEdge = Colour (0xff8a6a24); t.panelHairline = Colour (0x40d4af5a);
    t.panelTitle = Colour (0xffe6b84a); t.bigPanelTitles = true;
    t.title1 = Colour (0xfff6eedb); t.title2 = Colour (0xffe6b84a); t.subtitle = Colour (0xffc9b383); t.footerInk = Colour (0xffb9a77e);
    t.engraveLight = false; t.titleCap = 29.0f; t.titleBaseline = 38.0f;
    t.label = Colour (0xfff3e7c4); t.caption = Colour (0xffb9a77e); t.valueText = Colour (0xffe6b84a); t.monoReadouts = true;
    t.buttonTop = Colour (0xfffbf6ea); t.buttonBottom = Colour (0xffd9cfb8); t.buttonText = Colour (0xff1a1610); t.buttonEdge = Colour (0xff6a5a3a);
    t.accent = Colour (0xffe6b84a); t.accentText = Colour (0xff1a1206); t.lampOff = Colour (0xffb9a77e);
    t.lamps = true; t.filledChoices = true;
    t.meterBg = Colour (0xff14100a); t.meterLow = Colour (0xffe6b84a); t.meterMid = Colour (0xffffb000); t.meterHigh = Colour (0xffff3b2a);
    t.ledMeters = true;
    t.screwHi = Colour (0xfffff3c4); t.screwMid = Colour (0xffc9a14a); t.screwLo = Colour (0xff5a4314); t.screwSlot = Colour (0xff3a2a0a);
    t.screwLight = Colour (0xffc9a14a); t.screwDark = Colour (0xff3a2a0a);
    t.logoBezel = Colour (0xffd4af5a);
    t.comboBg = Colour (0xff14100a); t.comboText = Colour (0xfff6dc8c); t.comboEdge = Colour (0xff8a6a24);
    t.footerRight = String::fromUTF8 ("SKAZI  \xc2\xb7  PLAYER PIANO");
    applyTheme();

    setSubtitleSize (15.0f);

    addAndMakeVisible (roll);
    addAndMakeVisible (godBtn);
    godBtn.setTooltip ("A new variation of this genre and role");
    godBtn.onClick = [this] { mp.godMode(); godBtn.flash = 1.0f; };

    addAndMakeVisible (dragTile);
    dragTile.setTooltip ("Drag the loop onto a track in Ableton, FL Studio, Cubase, Logic, Bitwig or Reaper");

    addAndMakeVisible (saveBtn);
    saveBtn.setTooltip ("Save the loop as a .mid file");
    saveBtn.onClick = [this] { saveMidi(); };
    addAndMakeVisible (mutateBtn);
    mutateBtn.setTooltip ("Keeps the bass motif and changes a quarter of its steps. GOD MODE starts a new one");
    mutateBtn.onClick = [this] { mp.mutate(); };
    addAndMakeVisible (genBtn);
    genBtn.setTooltip ("Leave the converted audio and go back to the generator");
    genBtn.onClick = [this] { mp.backToGenerator(); };

    addAndMakeVisible (dropZone);
    dropZone.setTooltip ("Drag an audio clip straight from your DAW project, drop a WAV / MP3 / FLAC / AIFF / OGG file, or click to browse. Uses the project tempo");
    dropZone.onClick = [this] { browseAudio(); };

    const auto red = Colour (0xffff5a44), amber = Colour (0xffffb000), green = Colour (0xff22e3a5), blue = Colour (0xff7aa2ff);

    genreRow = &addChoiceRow ("genre", {}, Colour (0xffff5a44));
    roleRow = &addChoiceRow ("role", {}, amber);
    keyRow = &addChoiceRow ("key", {}, green);
    barsRow = &addChoiceRow ("bars");
    gridRow = &addChoiceRow ("grid");
    scaleBox = &addCombo ("scale");

    density = &addKnob ("density", "DENSITY", red, "%", 34);
    swing = &addKnob ("swing", "SWING", red, "%", 34);
    gate = &addKnob ("gate", "GATE", red, "%", 34);
    dyn = &addKnob ("dyn", "DYNAMICS", amber, "%", 34);
    move = &addKnob ("move", "MOVEMENT", amber, "%", 34);
    human = &addKnob ("human", "HUMANIZE", amber, "%", 34);
    octave = &addKnob ("octave", "OCTAVE", green, "oct", 34);
    seed = &addKnob ("seed", "VARIATION", green, "", 34);
    swing->setFormatter ([] (double v) { return v < 50.5 ? String ("STRAIGHT") : String (roundToInt (v)) + "%"; });
    seed->setFormatter ([] (double v) { return "#" + String (roundToInt (v)); });

    const auto pink = Colour (0xffff4fd8);
    styleRow = &addChoiceRow ("rbStyle", {}, pink);
    rbSync = &addKnob ("rbSync", "SYNCOPATION", pink, "%", 34);
    rbKick = &addKnob ("rbKick", "KICK AVOID", pink, "%", 34);
    rbOct = &addKnob ("rbOct", "OCTAVE JUMP", pink, "%", 34);
    rbDip = &addKnob ("rbDip", "PITCH DIP", blue, "%", 34);
    rbGlide = &addKnob ("rbGlide", "GLIDE", blue, "%", 34);
    rbGroove = &addKnob ("rbGroove", "GROOVE", blue, "%", 34);
    rbVar = &addKnob ("rbVar", "VARIATION", amber, "%", 34);
    rbEvolve = &addKnob ("rbEvolve", "EVOLVE", pink, "%", 56);

    modeRow = &addChoiceRow ("a2mMode", {}, green);
    // QUANTIZE works on whatever is in the piano roll (generated, converted or edited). AUTO leaves the generator's
    // own grid and gives converted audio the old audio quantize (1/16 unless a saved project says otherwise).
    quantRow = &addChoiceRow ("quant", {}, blue);
    swingRow = &addChoiceRow ("qSwing", {}, blue);
    snap = &addToggle ("a2mSnap", "SNAP TO KEY");
    snap->setTooltip ("Moves converted notes onto the key and scale picked above");
    sens = &addKnob ("a2mSens", "SENSITIVITY", green, "%", 34);

    midiOut = &addToggle ("midiOut", "MIDI OUT");
    midiOut->setColour (TextButton::buttonOnColourId, Colour (0xffff5a44));
    midiOut->setTooltip ("Sends the loop out as MIDI, so another instrument can play it (route this track's MIDI to it)");
    freeRun = &addToggle ("freeRun", "FREE RUN");
    freeRun->setTooltip ("Keeps playing with the DAW stopped, to audition patterns");
    vol = &addKnob ("vol", "PREVIEW", blue, "dB", 40);
    vol->setFormatter ([] (double v) { return v <= -59.9 ? String ("OFF") : skazi::formatValue (v, "dB"); });

    setSize (1200, 858);
}

void MidiGodEditor::layout()
{
    roll.setBounds (20, 68, 870, 222);
    label ({ 24, 297, 70, 20 }, "QUANTIZE");
    quantRow->setBounds (92, 296, 520, 22);
    label ({ 624, 297, 50, 20 }, "SWING");
    swingRow->setBounds (670, 296, 220, 22);
    godBtn.setBounds (898, 68, 282, 110);
    dragTile.setBounds (898, 186, 282, 84);
    saveBtn.setBounds (898, 278, 137, 40);
    genBtn.setBounds (1043, 278, 137, 40);

    int y = 326;
    panel ({ 20, y, 1160, 178 }, "GENERATOR");
    genreRow->setBounds (110, y + 6, 1060, 22);
    label ({ 30, y + 35, 40, 20 }, "ROLE");
    roleRow->setBounds (70, y + 34, 600, 22);
    label ({ 684, y + 35, 40, 20 }, "BARS");
    barsRow->setBounds (718, y + 34, 250, 22);
    label ({ 980, y + 35, 40, 20 }, "GRID");
    gridRow->setBounds (1012, y + 34, 158, 22);
    label ({ 30, y + 63, 40, 20 }, "KEY");
    keyRow->setBounds (70, y + 62, 600, 22);
    label ({ 684, y + 63, 50, 20 }, "SCALE");
    scaleBox->setBounds (728, y + 61, 170, 24);
    int kx = 38;
    for (auto* k : { density, swing, gate, dyn, move, human, octave, seed }) { put (*k, kx, y + 100, 34, 78); kx += 142; }

    y = 512;
    panel ({ 20, y, 1160, 150 }, "ROLL BASS");
    styleRow->setBounds (120, y + 6, 560, 22);
    label ({ 700, y + 8, 300, 16 }, "PICK THE BASS ROLE - DRAG MIDI KEEPS GLIDE + DIPS");
    int rx = 38;
    for (auto* k : { rbSync, rbKick, rbOct, rbDip, rbGlide, rbGroove, rbVar }) { put (*k, rx, y + 44, 34, 84); rx += 112; }
    put (*rbEvolve, 838, y + 34, 56, 92);
    mutateBtn.setBounds (980, y + 44, 186, 44);
    label ({ 980, y + 98, 190, 14 }, "YOUR SYNTH: MONO + LEGATO GLIDE");
    label ({ 980, y + 112, 190, 14 }, "PITCH BEND RANGE 12");

    y = 670;
    panel ({ 20, y, 860, 144 }, "AUDIO TO MIDI");
    dropZone.setBounds (30, y + 30, 420, 106);
    label ({ 466, y + 32, 50, 20 }, "MODE");
    modeRow->setBounds (530, y + 30, 340, 24);
    label ({ 466, y + 66, 400, 16 }, "QUANTIZE + SWING: UNDER THE PIANO ROLL");
    snap->setBounds (466, y + 102, 110, 24);
    put (*sens, 640, y + 88, 30, 90);
    label ({ 742, y + 98, 140, 14 }, "USES THE PROJECT TEMPO");
    label ({ 742, y + 112, 140, 14 }, "CHANGE MODE TO RE-SCAN");

    panel ({ 888, y, 292, 144 }, "PLAYBACK");
    midiOut->setBounds (900, y + 34, 128, 26);
    freeRun->setBounds (900, y + 68, 128, 26);
    label ({ 900, y + 104, 160, 14 }, "PREVIEW = BUILT-IN SOUND");
    label ({ 900, y + 118, 160, 14 }, "MIDI OUT = YOUR SYNTH");
    put (*vol, 1074, y + 34, 40, 90);
}

void MidiGodEditor::tick()
{
    roll.repaint();
    dropZone.phase += 0.15f;
    dropZone.repaint();
    godBtn.flash = jmax (0.0f, godBtn.flash - 0.03f);   // the rays keep turning; a press makes them spin
    godBtn.repaint();

    // generator controls step back while the loop comes from audio
    const bool audio = mp.isFromAudio();
    const float a = audio ? 0.45f : 1.0f;
    for (Component* c : std::initializer_list<Component*> { barsRow, gridRow, density, swing, gate, dyn, move, human })
        c->setAlpha (a);
    // ROLL BASS works on the BASS role; AUTO in the house genres keeps the house grooves, where only PITCH DIP applies
    const bool bassRole = (int) mp.v ("role") == Bass && ! audio;
    const int genre = (int) mp.v ("genre");
    const bool houseGroove = (genre == TechHouse || genre == DeepHouse || genre == BassHouse) && (int) mp.v ("rbStyle") == RollAuto && (int) mp.v ("grid") == 0;
    styleRow->setAlpha (bassRole ? 1.0f : 0.45f);
    rbDip->setAlpha (bassRole ? 1.0f : 0.45f);
    for (Component* c : std::initializer_list<Component*> { rbSync, rbKick, rbOct, rbGlide, rbGroove, rbVar, rbEvolve })
        c->setAlpha (bassRole && ! houseGroove ? 1.0f : 0.45f);
    mutateBtn.setEnabled (bassRole && ! houseGroove);
    genBtn.setEnabled (audio);
    genBtn.setAlpha (audio ? 1.0f : 0.45f);
    const bool drums = (int) mp.v ("role") == Drums && ! audio;
    keyRow->setAlpha (drums ? 0.45f : 1.0f);
    scaleBox->setAlpha (drums ? 0.45f : 1.0f);
}

//==============================================================================
bool MidiGodEditor::isInterestedInFileDrag (const StringArray& files)
{
    // DAW clips arrive as files too (Cubase, Ableton, FL, Studio One, Reaper drag the clip's audio file)
    for (auto& f : files) if (isAudioFile (f) || File (f).existsAsFile()) return true;
    return false;
}

File MidiGodEditor::droppedFile (const String& text)
{
    auto t = text.trim().unquoted();
    if (t.containsChar ('\n')) t = t.upToFirstOccurrenceOf ("\n", false, false).trim();
    if (t.startsWithIgnoreCase ("file:")) t = URL (t).getLocalFile().getFullPathName();
    if (! File::isAbsolutePath (t)) return {};
    return File (t);
}

void MidiGodEditor::textDropped (const String& text, int, int)
{
    dropZone.hover = false;
    const auto f = droppedFile (text);
    if (f.existsAsFile()) mp.convertAudio (f);
}

void MidiGodEditor::filesDropped (const StringArray& files, int, int)
{
    dropZone.hover = false;
    for (auto& f : files)
        if (isAudioFile (f)) { mp.convertAudio (File (f)); return; }
    for (auto& f : files) // no known extension: let the reader decide (it says so if it can't read it)
        if (File (f).existsAsFile()) { mp.convertAudio (File (f)); return; }
}

void MidiGodEditor::browseAudio()
{
    chooser = std::make_unique<FileChooser> ("Audio to convert to MIDI", File::getSpecialLocation (File::userMusicDirectory),
                                             "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.m4a");
    SafePointer<MidiGodEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe] (const FileChooser& fc)
    {
        if (safe != nullptr && fc.getResult().existsAsFile()) safe->mp.convertAudio (fc.getResult());
    });
}

void MidiGodEditor::saveMidi()
{
    const auto name = File::createLegalFileName (mp.pattern()->fileStem) + ".mid";
    chooser = std::make_unique<FileChooser> ("Save MIDI", File::getSpecialLocation (File::userMusicDirectory).getChildFile (name), "*.mid");
    SafePointer<MidiGodEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const FileChooser& fc)
    {
        auto f = fc.getResult();
        if (safe == nullptr || f == File()) return;
        if (! f.hasFileExtension ("mid")) f = f.withFileExtension ("mid");
        safe->mp.saveMidiFile (f);
    });
}
