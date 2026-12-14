#pragma once

#include "PluginProcessor.h"
#include "Displays.h"
#include "Widgets.h"

class LowpassAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LowpassAudioProcessorEditor (LowpassAudioProcessor&);
    ~LowpassAudioProcessorEditor() override;

    void resized() override;

private:
    // Everything is laid out once at this size; the canvas is scaled to fit the window.
    static constexpr int designWidth = 1240, designHeight = 942;

    struct Canvas : public juce::Component
    {
        juce::Image background;
        void paint (juce::Graphics& g) override { g.drawImage (background, getLocalBounds().toFloat()); }
    };

    void timerCallback() override;
    void attach (NeonKnob&, const char* paramID);
    void attach (NeonKnob&, const char* paramID, std::atomic<float>& liveValue);
    void layout();
    void renderBackground();
    juce::Image renderLattice() const;

    LowpassAudioProcessor& proc;
    NeonLookAndFeel lookAndFeel;
    Canvas canvas;
    float renderedScale = 0.0f;
    juce::Image lattice;   // drawn once per window, only scaled on resize

    HeaderView header;
    FilterDisplay display;
    ScopeView scope;
    MeterView meters;
    LfoPreview lfoPreview;
    EnvHistory envHistory;
    SequencerGrid sequencer;
    PresetBar presetBar;

    NeonKnob cutoff       { "Cutoff", Theme::blue };
    NeonKnob resonance    { "Resonance", Theme::blue };
    NeonKnob morph        { "Morph", Theme::blue };
    NeonKnob glide        { "Glide", Theme::blue };
    NeonKnob drive        { "Drive", Theme::red };
    NeonKnob lfoRate      { "Rate", Theme::pink };
    NeonKnob lfoDepth     { "Depth", Theme::pink, true };
    NeonKnob lfoStereo    { "Stereo", Theme::pink };
    NeonKnob envAmount    { "Amount", Theme::green, true };
    NeonKnob envAttack    { "Attack", Theme::green };
    NeonKnob envRelease   { "Release", Theme::green };
    NeonKnob seqSteps     { "Steps", Theme::amber };
    NeonKnob seqDepth     { "Depth", Theme::amber, true };
    NeonKnob seqGlide     { "Glide", Theme::amber };
    NeonKnob macro        { "Macro", Theme::pink };
    NeonKnob macroCutoff  { "Cut", Theme::pink, true };
    NeonKnob macroRes     { "Res", Theme::pink, true };
    NeonKnob macroDrive   { "Drv", Theme::pink, true };
    NeonKnob macroMix     { "Mix", Theme::pink, true };
    NeonKnob macroMorph   { "Mrf", Theme::pink, true };
    NeonKnob inGain       { "Input", Theme::blue, true };
    NeonKnob outGain      { "Output", Theme::blue, true };
    NeonKnob mix          { "Mix", Theme::blue };
    NeonKnob spread       { "Spread", Theme::blue };
    NeonKnob stereoOffset { "R/S Offs", Theme::blue, true };

    SegmentedSelector morphSelector, slopeSelector, oversamplingSelector, shapeSelector,
                      driveTypeSelector, drivePosSelector, stereoModeSelector;
    NeonToggle syncToggle { "SYNC", Theme::pink };
    NeonToggle seqToggle { "RUN", Theme::amber };
    juce::ComboBox divisionBox, seqRateBox;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttachment, seqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> divisionAttachment, seqRateAttachment;

    struct Panel
    {
        juce::Rectangle<int> bounds;
        juce::String index, title;
        juce::Colour accent;
    };
    std::vector<Panel> panels;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowpassAudioProcessorEditor)
};
