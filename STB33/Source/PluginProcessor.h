#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class Stb33Processor : public juce::AudioProcessor
{
public:
    Stb33Processor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto out = l.getMainOutputChannelSet();
        return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
    }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "STB33"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return soundIndex; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    stb33::PatternBank bank;

    // UI actions (message thread)
    juce::String soundName() const;
    void randomSound();
    void setPattern (int slot, const juce::Array<juce::var>& steps, int length, const juce::String& name = {});
    juce::var patternsVar() const;
    void run (bool on) { engine.requestRun (on); }
    void panic() { panicRequest = true; }

    // audio -> UI
    std::atomic<int> step { -1 };
    std::atomic<bool> running { false }, hostTempo { false };
    std::atomic<double> bpmNow { 130 };
    std::atomic<float> peak { 0 };
    std::atomic<bool> patternsChanged { false }; // state load: the editor resends the bank

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void loadFactoryBank();

    std::array<std::atomic<float>*, stb33::NUM_PARAMS> raw {};
    std::array<float, stb33::NUM_PARAMS> vals {};
    stb33::Engine engine;
    std::atomic<bool> panicRequest { false };
    int soundIndex = 0; // -1 = RANDOM / edited
    std::array<juce::String, stb33::NumPatterns> patNames; // message thread; saved with the project
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Stb33Processor)
};
