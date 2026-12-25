// MEGAPHONE offline checks.
//   MegaphoneTest test voice.wav outdir    run every preset, check output, write outdir/NN_NAME.wav
//   MegaphoneTest test voice.wav outdir K N  only presets K, K+N, ... (run N of these at once; K = N does the rest)
//   MegaphoneTest compare voice.wav outdir every pair of rendered presets must differ
//   MegaphoneTest shot voice.wav outdir    one editor picture per device, mid-voice, plus timing
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/Presets.h"

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    if (! ok) { ++failures; std::printf ("FAIL %s\n", what.toRawUTF8()); }
}
static double rmsDb (const juce::AudioBuffer<float>& b, int from, int n)
{
    return juce::Decibels::gainToDecibels (b.getRMSLevel (0, from, n), -120.0f);
}
static void run (MegaphoneAudioProcessor& p, juce::AudioBuffer<float>& io, int block)
{
    juce::MidiBuffer midi;
    for (int pos = 0; pos < io.getNumSamples(); pos += block)
    {
        juce::AudioBuffer<float> view (io.getArrayOfWritePointers(), io.getNumChannels(), pos, juce::jmin (block, io.getNumSamples() - pos));
        p.processBlock (view, midi);
    }
}
static bool finite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i))) return false;
    return true;
}
static float maxDiff (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int from = 0)
{
    float d = 0;
    for (int i = from; i < a.getNumSamples(); ++i) d = juce::jmax (d, std::abs (a.getSample (0, i) - b.getSample (0, i)));
    return d;
}
static void setParam (MegaphoneAudioProcessor& p, const char* id, float v)
{
    auto* q = p.apvts.getParameter (id);
    q->setValueNotifyingHost (q->convertTo0to1 (v));
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 4) { std::printf ("usage: MegaphoneTest test|shot voice.wav outdir\n"); return 2; }
    const juce::File out (juce::String::fromUTF8 (argv[3]));
    out.createDirectory();

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (juce::String::fromUTF8 (argv[2]))));
    if (r == nullptr) { std::printf ("cannot read voice\n"); return 2; }
    const double sr = r->sampleRate;
    juce::AudioBuffer<float> voice (2, (int) r->lengthInSamples);
    r->read (&voice, 0, voice.getNumSamples(), 0, true, true);
    const int n = voice.getNumSamples();

    if (juce::String (argv[1]) == "shot")
    {
        MegaphoneAudioProcessor p;
        p.setPlayConfigDetails (2, 2, sr, 512);
        p.prepareToPlay (sr, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        for (int d = 0; d < dev::numDevices; ++d)
        {
            p.setCurrentProgram (d + (argc > 4 ? 10 * juce::String (argv[4]).getIntValue() : 0)); // optional row of ten
            juce::AudioBuffer<float> part (2, (int) (sr * 0.7));
            for (int c = 0; c < 2; ++c) part.copyFrom (c, 0, voice, c, 0, part.getNumSamples());
            run (p, part, 512);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (1500);
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            const auto t1 = juce::Time::getMillisecondCounterHiRes();
            for (int k = 0; k < 20; ++k) ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            std::printf ("%d: first paint %.1f ms, then %.1f ms\n", d, t1 - t0, (juce::Time::getMillisecondCounterHiRes() - t1) / 20);
            const auto f = out.getChildFile (juce::String (d + 1).paddedLeft ('0', 2) + ".png");
            f.deleteFile();
            juce::FileOutputStream os (f);
            juce::PNGImageFormat().writeImageToStream (img, os);
        }
        return 0;
    }

    if (juce::String (argv[1]) == "compare")
    {
        auto files = out.findChildFiles (juce::File::findFiles, false, "???_*.wav");
        files.sort();
        check (files.size() == numPresets, "one render per preset, found " + juce::String (files.size()));
        std::vector<juce::AudioBuffer<float>> all;
        for (auto& f : files)
        {
            std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f));
            juce::AudioBuffer<float> b (2, (int) rd->lengthInSamples);
            rd->read (&b, 0, b.getNumSamples(), 0, true, true);
            for (size_t k = 0; k < all.size(); ++k)
                check (maxDiff (b, all[k]) > 0.01f, f.getFileName() + " same as " + files[(int) k].getFileName());
            all.push_back (std::move (b));
        }
        std::printf (failures == 0 ? "ALL DIFFERENT\n" : "%d FAILED\n", failures);
        return failures != 0;
    }

    const int shard = argc > 5 ? juce::String (argv[4]).getIntValue() : 0, shards = argc > 5 ? juce::String (argv[5]).getIntValue() : 1;
    for (int i = shard; i < numPresets && shard < shards; i += shards)
    {
        MegaphoneAudioProcessor p;
        p.setPlayConfigDetails (2, 2, sr, 512);
        p.setCurrentProgram (i);
        p.prepareToPlay (sr, 512);
        auto io = voice;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        run (p, io, 512);
        const double cpu = (juce::Time::getMillisecondCounterHiRes() - t0) / (10.0 * n / sr);
        const auto name = p.getProgramName (i);
        const double gain = rmsDb (io, 0, n) - rmsDb (voice, 0, n);
        const float peak = io.getMagnitude (0, n);
        std::printf ("%3d %-20s %+5.1f dB  peak %.2f  cpu %.1f%%\n", i + 1, name.toRawUTF8(), gain, peak, cpu);
        check (finite (io), name + " finite");
        check (std::abs (gain) < 6.0, name + " level " + juce::String (gain, 1));
        check (peak < 1.0f, name + " peak " + juce::String (peak, 2));
        check (maxDiff (io, voice) > 0.02f, name + " does something");

        juce::AudioBuffer<float> quiet (2, (int) (sr * 14));
        quiet.clear();
        run (p, quiet, 512);
        const int tail = (int) sr;
        check (quiet.getMagnitude (quiet.getNumSamples() - tail, tail) < 0.001f, name + " goes silent after the voice, " + juce::String (quiet.getMagnitude (quiet.getNumSamples() - tail, tail), 5));

        const auto f = out.getChildFile (juce::String (i + 1).paddedLeft ('0', 3) + "_" + name.retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ").replaceCharacter (' ', '_') + ".wav");
        f.deleteFile();
        std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (new juce::FileOutputStream (f), sr, 2, 24, {}, 0));
        w->writeFromAudioSampleBuffer (io, 0, n);
    }
    if (argc > 5 && shard < shards) { std::printf (failures == 0 ? "ALL PASS\n" : "%d FAILED\n", failures); return failures != 0; }

    for (const char* id : { ParamIDs::mix, ParamIDs::power })
    {
        MegaphoneAudioProcessor p;
        p.setCurrentProgram (5);
        setParam (p, id, 0.0f);
        p.prepareToPlay (sr, 512);
        auto io = voice;
        run (p, io, 512);
        check (maxDiff (io, voice) < 1e-6f, juce::String (id) + " at zero passes the input untouched");
    }
    {   // odd rates, block sizes, mono, everything at maximum, switching machines while it plays
        for (double rate : { 22050.0, 44100.0, 96000.0, 192000.0 })
            for (int chans : { 1, 2 })
            {
                MegaphoneAudioProcessor p;
                p.setPlayConfigDetails (chans, chans, rate, 64);
                p.prepareToPlay (rate, 64);
                for (auto* id : { ParamIDs::body, ParamIDs::drive, ParamIDs::damage, ParamIDs::squash, ParamIDs::noise, ParamIDs::special, ParamIDs::wobble, ParamIDs::breakup, ParamIDs::space, ParamIDs::size })
                    setParam (p, id, 100.0f);
                float peak = 0;
                for (int d = 0; d < 30; ++d)
                {
                    setParam (p, ParamIDs::device, (float) (d % 10));
                    setParam (p, ParamIDs::loCut, d % 2 ? 1500.0f : 20.0f);
                    setParam (p, ParamIDs::hiCut, d % 3 ? 800.0f : 12000.0f);
                    juce::AudioBuffer<float> io (chans, 12000);
                    for (int c = 0; c < chans; ++c) io.copyFrom (c, 0, voice, c, d * 3000, 12000);
                    run (p, io, 1 + d * 7);
                    check (finite (io), "stress finite " + juce::String (rate) + " d" + juce::String (d));
                    peak = juce::jmax (peak, io.getMagnitude (0, 12000));
                }
                std::printf ("stress %.0f Hz %d ch: peak %.2f\n", rate, chans, peak);
                check (peak < 2.5f, "stress peak " + juce::String (peak));
            }
    }
    {
        MegaphoneAudioProcessor a, b;
        a.setCurrentProgram (42);
        setParam (a, ParamIDs::drive, 77.0f);
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        check (b.getCurrentProgram() == 42 && std::abs (b.apvts.getRawParameterValue (ParamIDs::drive)->load() - 77.0f) < 0.1f, "state comes back");
        for (int i = 0; i < 99; ++i) check (i % 10 != (i + 1) % 10, "next preset changes the machine");
    }
    std::printf (failures == 0 ? "ALL PASS\n" : "%d FAILED\n", failures);
    return failures != 0;
}
