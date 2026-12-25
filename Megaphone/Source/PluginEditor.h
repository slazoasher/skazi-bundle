#pragma once

#include "PluginProcessor.h"
#include "DeviceArt.h"

class DeviceLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void setDevice (int device);
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;

    int device = 0;
};

struct Knob : public juce::Component
{
    explicit Knob (const juce::String& n);
    void paint (juce::Graphics&) override;
    void resized() override;

    juce::Slider slider;
    juce::String name;
};

// The machine itself. It shows what you hear: SPACE moves it away, WOBBLE sways it, BREAKUP flickers it, NOISE dusts the air.
class DeviceStage : public juce::Component
{
public:
    explicit DeviceStage (MegaphoneAudioProcessor& p);
    void paint (juce::Graphics&) override;
    void tick();
    void setDevice (int device);

private:
    MegaphoneAudioProcessor& proc;
    juce::Image photo, lit;         // the machine switched off and lit up
    int device = -1;
    float on = 1.0f, level = 0.0f, signal = 1.0f, noise = 0.0f, time = 0.0f;
    float space = 0.0f, arrive = 1.0f;
    juce::Random random;
};

struct DeviceButton : public juce::Button
{
    DeviceButton (int d) : juce::Button (art::look (d).name), device (d) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    int device;
    juce::Image thumb;
    bool selected = false;
};

class MegaphoneAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MegaphoneAudioProcessorEditor (MegaphoneAudioProcessor&);
    ~MegaphoneAudioProcessorEditor() override;
    void resized() override;

    static constexpr int designWidth = 1120, designHeight = 830;

private:
    struct Canvas : public juce::Component
    {
        juce::Image logo;
        int device = 0;
        void paint (juce::Graphics&) override;
    };

    void timerCallback() override;
    void sync();

    MegaphoneAudioProcessor& proc;
    DeviceLookAndFeel lnf;
    Canvas canvas;
    DeviceStage stage { proc };
    std::vector<std::unique_ptr<DeviceButton>> deviceButtons;
    std::vector<std::unique_ptr<Knob>> knobs;
    Knob* specialKnob = nullptr;
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, randomButton { "RANDOM" }, powerButton { "POWER" };

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttachment;
    int shownPreset = -2, shownDevice = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MegaphoneAudioProcessorEditor)
};
