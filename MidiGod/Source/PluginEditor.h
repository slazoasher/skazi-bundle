#pragma once

#include "PluginProcessor.h"
#include "../../Common/SkaziUI.h"

// The loop as a piano roll, with the play position. Click a note to pick it, drag it or use the arrows to move it
// (left/right one grid step, up/down a semitone, shift = octave), DELETE removes it.
class PianoRoll : public juce::Component
{
public:
    explicit PianoRoll (MidiGodProcessor& p) : proc (p) { setWantsKeyboardFocus (true); }
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
    void mouseMove (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
private:
    const midigod::Note* noteAt (juce::Point<float>) const;
    double beatAt (float x) const { return (x - area.getX()) / juce::jmax (1.0f, area.getWidth()) * length; }
    bool moveSelected (double newStart, int newPitch);
    int pitchStep (int pitch, int rowsDown) const;

    MidiGodProcessor& proc;
    // geometry of the last paint, used to find notes under the mouse
    std::shared_ptr<const midigod::Pattern> shown;
    std::vector<int> rows;
    juce::Rectangle<float> area;
    float rowH = 1.0f;
    double length = 16.0;
    // the picked note, by its pitch and start in beats
    bool hasSel = false, dragging = false;
    int selPitch = 0, downPitch = 0;
    double selStart = 0.0, downStart = 0.0;
    juce::Point<float> downPos;
};

// GOD MODE: a new variation
class GodButton : public juce::Button
{
public:
    GodButton() : juce::Button ("GOD MODE") {}
    void paintButton (juce::Graphics& g, bool over, bool down) override;
    float flash = 0.0f;
};

// Grab it and drop it on a DAW track: the loop arrives as a MIDI clip
class DragTile : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit DragTile (MidiGodProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override;
private:
    MidiGodProcessor& proc;
    bool dragging = false;
};

// Where audio files are dropped (or clicked to browse for one)
class DropZone : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit DropZone (MidiGodProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent& e) override { if (onClick && getLocalBounds().contains (e.getPosition())) onClick(); }
    std::function<void()> onClick;
    bool hover = false;
    float phase = 0.0f;
private:
    MidiGodProcessor& proc;
};

class MidiGodEditor : public skazi::EditorBase, public juce::FileDragAndDropTarget, public juce::TextDragAndDropTarget
{
public:
    explicit MidiGodEditor (MidiGodProcessor&);

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dropZone.hover = true; }
    void fileDragExit (const juce::StringArray&) override { dropZone.hover = false; }
    void filesDropped (const juce::StringArray& files, int, int) override;
    // some DAWs drag a clip as a path or file:// URL instead of a file
    bool isInterestedInTextDrag (const juce::String& text) override { return droppedFile (text).existsAsFile(); }
    void textDragEnter (const juce::String&, int, int) override { dropZone.hover = true; }
    void textDragExit (const juce::String&) override { dropZone.hover = false; }
    void textDropped (const juce::String& text, int, int) override;
    static juce::File droppedFile (const juce::String& text);

protected:
    void layout() override;
    void tick() override;

private:
    void browseAudio();
    void saveMidi();

    MidiGodProcessor& mp;
    PianoRoll roll;
    GodButton godBtn;
    DragTile dragTile;
    DropZone dropZone;
    juce::TextButton saveBtn { "SAVE .MID" }, genBtn { "GENERATOR" }, mutateBtn { "MUTATE" };
    std::unique_ptr<juce::FileChooser> chooser;

    skazi::ChoiceRow *genreRow, *roleRow, *keyRow, *barsRow, *gridRow, *modeRow, *quantRow, *swingRow, *styleRow;
    juce::ComboBox* scaleBox;
    skazi::Knob *density, *swing, *gate, *dyn, *move, *human, *octave, *seed, *sens, *vol;
    skazi::ParamToggle *snap, *midiOut, *freeRun;
    skazi::Knob *rbSync, *rbKick, *rbOct, *rbDip, *rbGlide, *rbGroove, *rbVar, *rbEvolve;
};

// The plugin window: MIDI GOD drawn at any size. It opens 20% over its 1200 x 858 design and resizes from the corner
class MidiGodWindow : public juce::AudioProcessorEditor
{
public:
    static constexpr int designW = 1200, designH = 858;

    explicit MidiGodWindow (MidiGodProcessor& p) : AudioProcessorEditor (p), editor (p)
    {
        addAndMakeVisible (editor);
        editor.setBounds (0, 0, designW, designH);
        setResizable (true, true);
        setResizeLimits (designW * 7 / 10, designH * 7 / 10, designW * 8 / 5, designH * 8 / 5);
        getConstrainer()->setFixedAspectRatio ((double) designW / (double) designH);
        setSize (designW * 6 / 5, designH * 6 / 5);
    }

    void resized() override { editor.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) designW)); }

private:
    MidiGodEditor editor;
};
