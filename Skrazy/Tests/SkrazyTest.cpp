// Loads the built SKRAZY.vst3, renders demo WAVs and checks levels/finite output.
//   SkrazyTest <path to SKRAZY.vst3> <render folder>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 3) return 2;
    constexpr double sr = 48000.0; constexpr int bs = 512;
    juce::AudioPluginFormatManager fm; fm.addFormat (new juce::VST3PluginFormat());
    juce::OwnedArray<juce::PluginDescription> descs;
    juce::VST3PluginFormat().findAllTypesForFile (descs, argv[1]);
    if (descs.isEmpty()) { std::cout << "no plugin found" << std::endl; return 1; }
    juce::String err;
    auto plugin = fm.createPluginInstance (*descs[0], sr, bs, err);
    if (! plugin) { std::cout << err << std::endl; return 1; }
    plugin->prepareToPlay (sr, bs);
    std::cout << "latency " << plugin->getLatencySamples() << std::endl;
    auto set = [&] (const juce::String& n, float v) { for (auto* p : plugin->getParameters()) if (p->getName (100) == n) p->setValue (v); };

    // source: 220 Hz saw-ish tone with a click every beat (drums stand-in)
    const int len = (int) (sr * 6);
    juce::AudioBuffer<float> in (2, len);
    for (int i = 0; i < len; ++i)
    {
        const double t = i / sr, ph = std::fmod (t * 220.0, 1.0);
        float v = (float) (0.3 * (std::sin (juce::MathConstants<double>::twoPi * ph) + 0.4 * std::sin (juce::MathConstants<double>::twoPi * 3 * ph)));
        const double bt = std::fmod (t, 0.5);
        if (bt < 0.03) v += (float) (0.6 * std::exp (-bt * 150.0)) * ((i % 7) / 3.5f - 1.0f);
        in.setSample (0, i, v); in.setSample (1, i, v);
    }
    juce::WavAudioFormat wav;
    int fails = 0;
    auto render = [&] (const juce::String& name, float crazy, float mixv, float mode)
    {
        plugin->releaseResources(); plugin->prepareToPlay (sr, bs);
        set ("Crazy", crazy); set ("Mix", mixv); set ("Mode", mode);
        juce::AudioBuffer<float> out (in); juce::MidiBuffer midi; float peak = 0; bool bad = false;
        for (int s = 0; s < len; s += bs)
        {
            const int n = juce::jmin (bs, len - s);
            juce::AudioBuffer<float> b (out.getArrayOfWritePointers(), 2, s, n);
            plugin->processBlock (b, midi);
        }
        for (int c = 0; c < 2; ++c) for (int i = 0; i < len; ++i) { const float v = out.getSample (c, i); if (! std::isfinite (v)) bad = true; peak = juce::jmax (peak, std::abs (v)); }
        std::cout << (bad || peak > 2.0f || peak < 0.01f ? "  FAIL  " : "  PASS  ") << name << " peak " << peak << std::endl;
        if (bad || peak > 2.0f || peak < 0.01f) ++fails;
        juce::File f (juce::String (argv[2]) + "/" + name + ".wav"); f.deleteFile();
        if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (new juce::FileOutputStream (f), sr, 2, 16, {}, 0))) w->writeFromAudioSampleBuffer (out, 0, len);
        return out;
    };
    render ("dry_crazy0", 0.0f, 1.0f, 3);
    auto outA = render ("crazy_half_rise", 0.5f, 1.0f, 3);
    render ("crazy_full_rise", 1.0f, 1.0f, 3);
    render ("crazy_full_up", 1.0f, 1.0f, 0);
    render ("crazy_full_zigzag", 1.0f, 1.0f, 2.0f / 3.0f);
    render ("crazy_half_mix50", 0.5f, 0.5f, 0);
    set ("Stutter On", 0.0f); render ("pitch_only_up", 1.0f, 1.0f, 0); render ("pitch_only_up12", 0.5f, 1.0f, 0); set ("Stutter On", 1.0f);

    // GRAB at 2 s, then sweep CRAZY 0 -> 1 over 4 s (smooth, then quantised)
    for (int q = 0; q < 2; ++q)
    {
        plugin->releaseResources(); plugin->prepareToPlay (sr, bs);
        set ("Mix", 1.0f); set ("Crazy", 0.0f); set ("Grab", 0.0f); set ("Quantize", (float) q); set ("Range", 2.0f / 3.0f);
        juce::AudioBuffer<float> out (in); juce::MidiBuffer midi; bool bad = false;
        for (int s = 0; s < len; s += bs)
        {
            const double t = s / sr;
            if (t >= 2.0) { set ("Grab", 1.0f); set ("Crazy", (float) juce::jmin (1.0, (t - 2.0) / 4.0)); }
            const int n = juce::jmin (bs, len - s);
            juce::AudioBuffer<float> b (out.getArrayOfWritePointers(), 2, s, n);
            plugin->processBlock (b, midi);
        }
        float pk = 0; for (int i = 0; i < len; ++i) { const float v = out.getSample (0, i); if (! std::isfinite (v)) bad = true; pk = juce::jmax (pk, std::abs (v)); }
        std::cout << (bad || pk > 2.0f || pk < 0.01f ? "  FAIL  " : "  PASS  ") << "grab sweep q=" << q << " peak " << pk << std::endl;
        if (bad || pk > 2.0f || pk < 0.01f) ++fails;
        juce::File f (juce::String (argv[2]) + "/grab_sweep_q" + juce::String (q) + ".wav"); f.deleteFile();
        if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (new juce::FileOutputStream (f), sr, 2, 16, {}, 0))) w->writeFromAudioSampleBuffer (out, 0, len);
    }
    set ("Grab", 0.0f); set ("Quantize", 0.0f);
    for (auto n : { "Reverse", "Crush", "Filter", "Chaos" }) set (n, 1.0f);
    { auto o = render ("fx_all_crazy1", 1.0f, 1.0f, 0); set ("Grab", 1.0f); auto o2 = render ("fx_all_grab", 0.8f, 1.0f, 0); }
    for (auto n : { "Reverse", "Crush", "Filter", "Chaos", "Grab" }) set (n, 0.0f);

    // idle (crazy 0) must equal the input delayed by the reported latency
    auto idle = render ("idle_check", 0.0f, 1.0f, 0);
    const int lat = plugin->getLatencySamples(); double err2 = 0;
    for (int i = lat; i < len; ++i) err2 = juce::jmax (err2, (double) std::abs (idle.getSample (0, i) - in.getSample (0, i - lat)));
    std::cout << (err2 < 1e-5 ? "  PASS  " : "  FAIL  ") << "idle = delayed input, max err " << err2 << std::endl;
    if (err2 >= 1e-5) ++fails;
    return fails;
}
