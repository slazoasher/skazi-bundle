#pragma once

#include "PluginProcessor.h"
#include "../../Common/SkaziUI.h"

// The heater: the drive curve drawn as a glowing coil behind a perforated grille. It runs hotter with the
// drive and the signal, and throws off embers.
class CurveView : public juce::Component
{
public:
    explicit CurveView (ZhugProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    ZhugProcessor& proc;
    juce::Image grille;
    float time = 0.0f;
};

// The three bands as glass rods filled with glowing liquid: the fill is how hard each band is driven,
// the bright core is how loud it is right now
class BandView : public juce::Component
{
public:
    explicit BandView (ZhugProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
private:
    ZhugProcessor& proc;
};

// Green phosphor vectorscope: a vertical line is mono, wider is wider
class StereoScope : public juce::Component
{
public:
    explicit StereoScope (ZhugProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
private:
    ZhugProcessor& proc;
};

// SKAZI WARMER: the tube heater window (warms up and cools down slowly) with the opto cell lit by gain reduction
class HeaterView : public juce::Component
{
public:
    explicit HeaterView (ZhugProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void advance (float dt);               // 30 times a second
private:
    ZhugProcessor& proc;
    float heat = 0.0f, time = 0.0f, cell = 0.0f;
};

// SKAZI WARMER: the VU meter, reading gain reduction or output (+10 / +4)
class VuMeter : public juce::Component
{
public:
    explicit VuMeter (ZhugProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void advance (float dt);
    float glow = 0.0f;                     // lamp warmth behind the face, set by the heater
private:
    ZhugProcessor& proc;
    float needle = 0.0f;                   // 0..1 along the scale
};

class ZhugEditor : public skazi::EditorBase
{
public:
    explicit ZhugEditor (ZhugProcessor&);

protected:
    void layout() override;
    void tick() override;
    void paintExtras (juce::Graphics&) override;

private:
    ZhugProcessor& zp;
    CurveView curve;
    BandView bands;
    StereoScope scope;
    HeaterView heater;
    VuMeter vu;
    skazi::ChoiceRow *modeRow, *wMode, *wMeter;
    skazi::ParamToggle *autoGain, *mb, *wOn;
    skazi::Knob *drive, *tone, *bias, *lowd, *midd, *highd, *xlow, *xhigh, *width, *bassmono, *haas, *mix, *gain;
    skazi::Knob *wGain, *warmth, *emph, *wMix, *peak;
    skazi::Meter *inMeter, *outMeter;
    bool pilotShown = false;
    juce::Image warmerPlate;
};
