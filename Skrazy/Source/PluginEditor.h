#pragma once
#include "PluginProcessor.h"

class SkrazyEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SkrazyEditor (SkrazyProcessor&);
    ~SkrazyEditor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }

    struct LnF : juce::LookAndFeel_V4 { LnF(); void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override; };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    SkrazyProcessor& proc;
    LnF lnf;
    juce::Slider hero, mix;
    juce::ComboBox range, mode, div;
    juce::ToggleButton pitchOn { "PITCH" }, stutOn { "STUTTER" }, grabB { "GRAB" }, quantB { "QUANT" }, smoothB { "SMOOTH" }, revB { "REVERSE" }, crushB { "CRUSH" }, filtB { "FILTER" }, chaosB { "CHAOS" };
    std::unique_ptr<SA> heroA, mixA;
    std::unique_ptr<CA> rangeA, modeA, divA;
    std::unique_ptr<BA> pitchA, stutA, grabA, quantA, smoothA, revA, crushA, filtA, chaosA;
    juce::Image logo;
    juce::Rectangle<float> heroArea;
};
