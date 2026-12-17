#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>

// SKRAZY: one CRAZY knob drives a smooth pitch shifter and a tempo-synced stutter together.
class SkrazyProcessor : public juce::AudioProcessor
{
public:
    SkrazyProcessor();

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SKRAZY"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // read by the editor
    std::atomic<float> shownSemis { 0.0f }, shownLoop { 0.0f }, shownBeat { 0.0f };
    std::atomic<int> shownDiv { 0 };     // 0 = no stutter, else 1/N note

private:
    enum class St { idle, capture, repeat };

    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();

    static float hermite (float y0, float y1, float y2, float y3, float t)
    {
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    }

    double sr = 44100.0;
    int W = 1024, N = 4096, latency = 514, sw = 0, stutMax = 0;
    std::vector<float> dl[2], dry[2], sb[2], rec[2];
    int rp = 0, sliceLenG = 1;
    bool grabbed = false, grabOn = false;
    int lastCell = -1;
    float gg = 0.0f;
    double gPhase = 0.0;
    float held[2] {}, lpS[2] {}, chaosSt = 0.0f;
    int holdCnt = 0;
    juce::Random rng;   // pitch delay line, dry delay, stutter slice
    int wp = 0;
    float d0 = 0.0f, ratio = 1.0f, stSm = 0.0f, act = 0.0f, pg = 0.0f;
    double pos = 0.0, ppqLast = -1.0;
    St st = St::idle;
    int capIdx = 0, loopPos = 0, sliceLen = 0, repeatNo = 0, divShown = 0;
};
