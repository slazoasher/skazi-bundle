#pragma once

#include "PluginProcessor.h"
#include "../../Common/SkaziUI.h"

// The tube chamber: the four bands across the spectrum, each with a glass tube that glows with its drive and signal,
// arcs jumping between the tubes when they are pushed, and the post EQ curve on top.
// Drag a copper crossover line to move it; drag a band up or down to set its drive.
class BandView : public juce::Component
{
public:
    explicit BandView (QuaziProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent&) override { setHover (-1); }
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

private:
    juce::Rectangle<float> plotArea() const;
    float xFor (double freq) const;
    double freqAt (float x) const;
    int splitNear (float x) const;
    int bandAt (float x) const;
    void setHover (int h) { if (h != hover) { hover = h; repaint(); } }

    QuaziProcessor& proc;
    int hover = -1, dragging = -1;          // crossover under the mouse / being dragged
    int dragBand = -1;                      // band whose drive is being dragged
    float dragStartDrive = 0.0f, dragStartY = 0.0f;
    juce::Random spark;                     // new arcs every frame
};

class QuaziEditor : public skazi::EditorBase
{
public:
    explicit QuaziEditor (QuaziProcessor&);

protected:
    void layout() override;
    void tick() override;
    void paintExtras (juce::Graphics&) override;

private:
    QuaziProcessor& qp;
    BandView bandView;

    struct BandControls
    {
        skazi::ParamToggle* on = nullptr;
        skazi::ChoiceRow* mode = nullptr;
        skazi::Knob *drive = nullptr, *level = nullptr;
    };
    std::array<BandControls, quazi::NumBands> bands;
    skazi::Knob *xLo, *xMid, *xHi, *width, *lowDb, *lowF, *midDb, *midF, *midQ, *highDb, *highF, *inGain, *mix, *outGain;
    skazi::ParamToggle* monoBass;
    skazi::Meter *inMeter, *outMeter;
};
