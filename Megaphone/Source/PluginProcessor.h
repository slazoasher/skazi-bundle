#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DeviceDSP.h"

namespace ParamIDs
{
    inline constexpr auto power   = "POWER";
    inline constexpr auto device  = "DEVICE";
    inline constexpr auto loCut   = "LO_CUT";
    inline constexpr auto hiCut   = "HI_CUT";
    inline constexpr auto body    = "BODY";
    inline constexpr auto drive   = "DRIVE";
    inline constexpr auto damage  = "DAMAGE";
    inline constexpr auto squash  = "SQUASH";
    inline constexpr auto noise   = "NOISE";
    inline constexpr auto special = "SPECIAL";
    inline constexpr auto wobble  = "WOBBLE";
    inline constexpr auto breakup = "BREAKUP";
    inline constexpr auto space   = "SPACE";
    inline constexpr auto size    = "SIZE";
    inline constexpr auto mix     = "MIX";
    inline constexpr auto output  = "OUTPUT";
}

class MegaphoneAudioProcessor : public juce::AudioProcessor
{
public:
    MegaphoneAudioProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    // Rolls a device and every sound control; POWER, MIX and OUTPUT stay put.
    void randomise();
    std::atomic<bool> randomised { false };

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // What the device on screen shows.
    std::atomic<float> outLevel { 0.0f }, signal { 1.0f };
    std::array<std::atomic<float>, 128> scope {};

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void set (const char* id, float value);
    void updateFilters();
    float echoSamples (int forDevice) const;
    float white() { return random.nextFloat() * 2.0f - 1.0f; }
    void startBeep (float hzA, float hzB, float seconds);

    double sampleRate = 44100.0;
    dev::Channel ch[2];
    dev::Biquad noiseHp, noiseLp;
    juce::Reverb reverb;
    juce::AudioBuffer<float> wetBuffer, revBuffer;

    int device = 0;         // the one sounding now; a change fades out, swaps, fades in
    float duck = 1.0f;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> loCut, hiCut;
    juce::SmoothedValue<float> bodyAmt, driveAmt, damageAmt, squashAmt, noiseAmt, specialAmt, wobbleAmt, spaceAmt, mixAmt, outGain, powerAmt, echoTime;

    int insidePos = 0, wowPos = 0, echoPos = 0, filterCount = 0, scopePos = 0, scopeCount = 0;
    float inPeak = 0.0f, limiter = 1.0f;
    float compEnv = 0.0f, voiceEnv = 0.0f, level = 0.0f, dryPow = 0.0f, wetPow = 0.0f, autoGain = 1.0f;
    bool phraseOpen = false;
    int quietCount = 0;
    float crowd = 0.0f;
    float noiseGate = 0.0f, crackle = 0.0f, flutter = 0.0f, chew = 0.0f, chewTarget = 0.0f;
    double time = 0.0;      // seconds, wraps; drives every slow LFO
    float holdCount = 0.0f;
    float tonePhase = 0.0f, buzzPhase = 0.0f, beepPhase = 0.0f, squeal = 0.0f, burst = 0.0f;
    float beepA = 0.0f, beepB = 0.0f;
    int beepLeft = 0, beepTotal = 1;
    int dropLeft = 0;
    float dropTarget = 1.0f, dropGain = 1.0f;
    float echoFade = 1.0f;

    int currentPreset = 0;
    juce::Random random { 1 };
    juce::Random dice;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MegaphoneAudioProcessor)
};
