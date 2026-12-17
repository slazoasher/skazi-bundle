#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

// Hosts web/index.html (embedded as BinaryData) in a web view and bridges it to the processor:
//   UI -> host : ready, set {id: norm}, gesture {id, on}, sound {index}, random, pattern {slot, steps[], len}, run {on}, panic
//   host -> UI : init {params, patterns, sounds, sound, soundName}, params {id: norm}, sound {index, name},
//                patterns {list}, telemetry {step, running, bpm, hostTempo, peak}
class Stb33Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Stb33Editor (Stb33Processor&);
    ~Stb33Editor() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1a0303)); }
    // The web view is a native window: it gives up a strip at the bottom when the bundle's update banner shows.
    void resized() override { web.setBounds (getLocalBounds().withTrimmedBottom (bannerUp ? 40 : 0)); }

private:
    void timerCallback() override;
    void sendInit();
    void sendSound();
    void onEvent (const juce::String& type, const juce::var& v);
    std::optional<juce::WebBrowserComponent::Resource> resource (const juce::String& url);

    Stb33Processor& proc;
    juce::WebBrowserComponent web;
    bool ready = false, bannerUp = false;
    juce::StringArray gestures;
    float lastSent[stb33::NUM_PARAMS] {};
    juce::String lastName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Stb33Editor)
};
