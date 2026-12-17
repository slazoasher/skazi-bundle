#pragma once

#include "PluginProcessor.h"
#include "../../Common/SkaziUI.h"

// TAHINI's own colours: stone-ground sesame on espresso, with paprika and za'atar
namespace tahini::ui
{
const juce::Colour glass { 0xff100c09 }, grid { 0xfff0dfb6 }, cream { 0xfff0dfb6 }, sesame { 0xffe2b35a },
                   paprika { 0xffe0462a }, zaatar { 0xff9fbf5f }, rose { 0xffe8738a }, dim { 0xff9c8766 };
}

// Echo taps (L up, R down), the reverb tail, and a scrolling trace of the wet signal.
// With TAIL DRAW on, the repeats are handles: drag over them to draw the tail, right-click for shapes.
class TahiniDisplay : public juce::Component
{
public:
    explicit TahiniDisplay (TahiniProcessor& p) : proc (p) { history.assign (240, 0.0f); }
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override { lastTap = -1; }
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent&) override { hoverTap = -1; repaint(); }
    void push (float v) { history.erase (history.begin()); history.push_back (v); }
    void showShapes();

private:
    struct Geometry { juce::Rectangle<float> in; double echoSec = 0.5, span = 4.0; float mid = 0, full = 0; };
    Geometry geometry() const;
    int tapAt (float x) const;
    void setTap (int k, float level);
    void drawAt (juce::Point<float> p);
    void applyShape (int shape);

    TahiniProcessor& proc;
    std::vector<float> history;
    int lastTap = -1, hoverTap = -1;
    float lastLevel = 0.0f;
};

// Echo filter response: the first repeat bright, later repeats fainter as the filters pile up
class FilterCurve : public juce::Component
{
public:
    explicit FilterCurve (TahiniProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
private:
    TahiniProcessor& proc;
};

// THROW: on while you hold the mouse down (a dub throw), with a host gesture so it records as automation
class ThrowButton : public juce::TextButton
{
public:
    explicit ThrowButton (juce::RangedAudioParameter& p) : juce::TextButton ("THROW"), param (p) {}
    void mouseDown (const juce::MouseEvent& e) override { param.beginChangeGesture(); param.setValueNotifyingHost (1.0f); juce::TextButton::mouseDown (e); }
    void mouseUp (const juce::MouseEvent& e) override { param.setValueNotifyingHost (0.0f); param.endChangeGesture(); juce::TextButton::mouseUp (e); }
private:
    juce::RangedAudioParameter& param;
};

class TahiniEditor : public skazi::EditorBase
{
public:
    explicit TahiniEditor (TahiniProcessor&);

protected:
    void layout() override;
    void tick() override;

private:
    TahiniProcessor& tp;
    TahiniDisplay display;
    FilterCurve curve;
    skazi::ChoiceRow *modeRow, *distRow;
    juce::ComboBox* timeBox;
    skazi::ParamToggle *freeze, *dry, *snap, *sync, *drawBtn;
    juce::TextButton shapesBtn { juce::String::fromUTF8 ("SHAPES \xe2\x96\xbe") };
    skazi::Knob *fb, *locut, *hicut, *wow, *drive, *size, *decay, *predelay, *damp, *width, *duck, *duckrel, *dmix, *rmix, *gain;
    skazi::Knob *pitch, *reverse, *tstop, *age, *hpres, *lpres, *pmix, *msTime;
    skazi::Knob *swing, *feel, *diffusion, *swell;            // 1.3: GROOVE + DUB
    skazi::ParamToggle *hold, *throwOnly;
    std::unique_ptr<ThrowButton> throwBtn;
    skazi::Meter *outMeter, *duckMeter;
    bool shownSync = true, shownDraw = false;
};
