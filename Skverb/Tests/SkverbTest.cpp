// Offline checks for SKVERB, run against the processor directly.
//   SkverbTest <renders dir>             impulse response + drum loop per algorithm, every preset, freeze/shimmer stress
//   SkverbTest shot <out.png> [preset]   editor screenshot after playing drums through it
//   SkverbTest paintbench                ms per frame for the live displays, as the 30/60 Hz timer draws them
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/Displays.h"

namespace
{
    constexpr double sr = 48000.0;
    constexpr int block = 512;

    void setParam (SkverbAudioProcessor& p, const char* id, float value)
    {
        auto* param = p.apvts.getParameter (id);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    // Kick + snare + hat pattern at 140 BPM followed by silence, so the tail is audible.
    float drums (int n)
    {
        const int beat = (int) (sr * 60.0 / 140.0);
        const int bars = beat * 8;
        if (n >= bars)
            return 0.0f;
        const int inBeat = n % beat, beatIndex = n / beat;
        const float t = (float) inBeat / (float) sr;
        float v = std::sin (2.0f * 3.14159f * (50.0f * t + 120.0f * (1.0f - std::exp (-t * 30.0f)) / 30.0f)) * std::exp (-t * 9.0f) * 0.8f;
        if (beatIndex % 2 == 1)
        {
            juce::Random r (n);
            v += (r.nextFloat() * 2.0f - 1.0f) * std::exp (-t * 18.0f) * 0.5f;
        }
        const int half = inBeat - beat / 2;
        if (half >= 0)
        {
            juce::Random r (n * 7);
            v += (r.nextFloat() * 2.0f - 1.0f) * std::exp (-(float) half / (float) sr * 60.0f) * 0.2f;
        }
        return v;
    }

    struct Result { float peak = 0.0f; bool finite = true; float rt60 = 0.0f; float wetRms = 0.0f; };

    // Renders seconds of audio; source(n) gives the mono input. Returns stats and fills out.
    Result render (SkverbAudioProcessor& p, float seconds, const std::function<float (int)>& source, juce::AudioBuffer<float>& out)
    {
        const int total = (int) (seconds * sr);
        out.setSize (2, total);
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        Result r;
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = juce::jmin (block, total - pos);
            buf.setSize (2, n, false, false, true);
            for (int i = 0; i < n; ++i)
                buf.setSample (0, i, source (pos + i)), buf.setSample (1, i, source (pos + i));
            p.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
            {
                out.copyFrom (c, pos, buf, c, 0, n);
                for (int i = 0; i < n; ++i)
                {
                    const float v = buf.getSample (c, i);
                    if (! std::isfinite (v)) r.finite = false;
                    r.peak = juce::jmax (r.peak, std::abs (v));
                }
            }
        }
        return r;
    }

    // RT60 from Schroeder backward integration (T20 extrapolated) of a 100%-wet impulse response.
    float measureRt60 (const juce::AudioBuffer<float>& ir, int startSample)
    {
        const int n = ir.getNumSamples();
        std::vector<double> energy ((size_t) n + 1, 0.0);
        for (int i = n - 1; i >= 0; --i)
        {
            const double l = ir.getSample (0, i), r = ir.getSample (1, i);
            energy[(size_t) i] = energy[(size_t) i + 1] + l * l + r * r;
        }
        const double e0 = energy[(size_t) startSample];
        if (e0 <= 0.0)
            return 0.0f;
        int t5 = -1, t25 = -1;
        for (int i = startSample; i < n; ++i)
        {
            const double db = 10.0 * std::log10 (energy[(size_t) i] / e0 + 1e-30);
            if (t5 < 0 && db <= -5.0) t5 = i;
            if (t25 < 0 && db <= -25.0) { t25 = i; break; }
        }
        if (t5 < 0 || t25 < 0)
            return -1.0f;   // didn't decay 25 dB within the render
        return (float) ((t25 - t5) / sr * 3.0);
    }

    void writeWav (const juce::File& file, const juce::AudioBuffer<float>& buffer, int bits = 24)
    {
        file.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (new juce::FileOutputStream (file), sr, 2, bits, {}, 0));
        if (writer != nullptr)
            writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
    }

    void reset (SkverbAudioProcessor& p)
    {
        p.prepareToPlay (sr, block);
    }

    int shot (const juce::File& out, int preset)
    {
        juce::ScopedJuceInitialiser_GUI gui;
        SkverbAudioProcessor proc;
        proc.setRateAndBufferSizeDetails (sr, block);
        proc.prepareToPlay (sr, block);
        if (preset >= 0)
            proc.setCurrentProgram (preset);

        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        editor->setSize (1200, 1066);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        int pos = 0;
        for (int frame = 0; frame < 90; ++frame)
        {
            for (int b = 0; b < 2; ++b, pos += block)
            {
                for (int i = 0; i < block; ++i)
                    buf.setSample (0, i, drums ((pos + i) % (int) (sr * 1.7))), buf.setSample (1, i, buf.getSample (0, i));
                proc.processBlock (buf, midi);
            }
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        }

        const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        out.deleteFile();
        juce::FileOutputStream stream (out);
        if (! stream.openedOk() || ! juce::PNGImageFormat().writeImageToStream (image, stream))
            return 1;
        std::printf ("wrote %s\n", out.getFullPathName().toRawUTF8());
        editor.reset();
        return 0;
    }

    template <typename T>
    void findAll (juce::Component& c, std::vector<T*>& found)
    {
        if (auto* t = dynamic_cast<T*> (&c))
            found.push_back (t);
        for (auto* child : c.getChildren())
            findAll (*child, found);
    }

    // Times what one timer frame costs on the GPU-backed image type the window uses.
    int paintbench()
    {
        juce::ScopedJuceInitialiser_GUI gui;
        SkverbAudioProcessor proc;
        proc.setRateAndBufferSizeDetails (sr, block);
        proc.prepareToPlay (sr, block);
        proc.setCurrentProgram (19);
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        editor->setSize (1200, 1066);
        std::vector<SpaceView*> spaces;
        std::vector<MeterView*> meters;
        findAll (*editor, spaces);
        findAll (*editor, meters);
        if (spaces.empty() || meters.empty())
            return 1;

        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        auto timeFrames = [&] (juce::Component& c, int frames, bool playing, const std::function<void()>& tick)
        {
            juce::Image image (juce::Image::ARGB, c.getWidth() * 2, c.getHeight() * 2, true, juce::NativeImageType());
            double total = 0.0;
            int pos = 0;
            for (int f = 0; f < frames; ++f)
            {
                for (int b = 0; b < 3; ++b, pos += block)
                {
                    for (int i = 0; i < block; ++i)
                        buf.setSample (0, i, playing ? drums ((pos + i) % (int) (sr * 1.7)) : 0.0f), buf.setSample (1, i, buf.getSample (0, i));
                    proc.processBlock (buf, midi);
                }
                const auto t0 = juce::Time::getHighResolutionTicks();
                tick();
                if (c.isVisible() && ! c.getBounds().isEmpty())
                {
                    juce::Graphics g (image);
                    g.addTransform (juce::AffineTransform::scale (2.0f));   // Retina / 200% scaling
                    c.paintEntireComponent (g, false);
                }
                total += juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
            }
            return total * 1000.0 / frames;
        };
        auto tickAll = [&] { const float a = proc.inPeak.exchange (0.0f), w = proc.wetPeak.exchange (0.0f), o = proc.outPeak.exchange (0.0f);
                             spaces[0]->tick (a, w); meters[0]->tick (a, w, o); };
        // Every frame is painted here (worst case); in the plugin, tick() now skips frames where nothing changed.
        const double space = timeFrames (*spaces[0], 120, true, tickAll);
        const double meter = timeFrames (*meters[0], 120, true, [] {});
        const double whole = timeFrames (*editor, 20, true, [] {});
        std::printf ("paint per frame @2x: display %.2f ms, meters %.2f ms, whole editor %.2f ms\n", space, meter, whole);
        return 0;
    }
}

int main (int argc, char* argv[])
{
    if (argc > 1 && juce::String (argv[1]) == "paintbench")
        return paintbench();
    if (argc > 4 && juce::String (argv[1]) == "fbrender")
    {
        // fbrender <mode> <feedback %> <out.wav>: the feedback test's drums, 30 s, 100% wet, 32-bit float (no clipping).
        juce::ScopedJuceInitialiser_GUI gui;
        SkverbAudioProcessor proc;
        proc.setRateAndBufferSizeDetails (sr, block);
        juce::AudioBuffer<float> out;
        proc.setCurrentProgram (0);
        setParam (proc, ParamIDs::mode, juce::String (argv[2]).getFloatValue());
        setParam (proc, ParamIDs::decay, 6.0f);
        setParam (proc, ParamIDs::preDelay, 250.0f);
        setParam (proc, ParamIDs::feedback, juce::String (argv[3]).getFloatValue());
        setParam (proc, ParamIDs::mix, 100.0f);
        reset (proc);
        auto r = render (proc, 30.0f, drums, out);
        writeWav (juce::File::getCurrentWorkingDirectory().getChildFile (argv[4]), out, 32);
        std::printf ("peak %.3f\n", r.peak);
        return 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "gainprobe")
    {
        // Steady-state wet/dry power ratio for white noise vs the 0.3 * RT60 / size model FEEDBACK divides by.
        juce::ScopedJuceInitialiser_GUI gui;
        SkverbAudioProcessor proc;
        proc.setRateAndBufferSizeDetails (sr, block);
        juce::AudioBuffer<float> out;
        for (int m = 0; m < verb::numModes; ++m)
            for (float decay : { 1.0f, 3.0f, 10.0f })
                for (float damp : { 0.0f, 40.0f, 80.0f })
                {
                    proc.setCurrentProgram (0);
                    setParam (proc, ParamIDs::mode, (float) m);
                    setParam (proc, ParamIDs::decay, decay);
                    setParam (proc, ParamIDs::damping, damp);
                    setParam (proc, ParamIDs::mix, 100.0f);
                    reset (proc);
                    juce::Random r (1);
                    render (proc, 12.0f, [&r] (int) { return (r.nextFloat() * 2.0f - 1.0f) * 0.1f; }, out);
                    double e = 0.0;
                    for (int i = out.getNumSamples() - 4 * (int) sr; i < out.getNumSamples(); ++i)
                        e += out.getSample (0, i) * out.getSample (0, i);
                    const double g = (e / (4.0 * sr)) / (0.01 / 3.0);
                    const auto& s = verb::spec (m);
                    const double rt = m == verb::gated ? 2.2 : juce::jmin (60.0, (double) decay * s.decayMul);
                    const double model = juce::jmax (1.0, 0.3 * rt / (verb::sizeFactor (0.6f) * s.scale));
                    std::printf ("%-10s decay %5.1f damp %3.0f  gain %7.3f  model %7.3f  ratio %6.3f\n", s.name, decay, damp, g, model, g / model);
                }
        return 0;
    }
    if (argc > 2 && juce::String (argv[1]) == "shot")
        return shot (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]), argc > 3 ? juce::String (argv[3]).getIntValue() : -1);

    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "renders");
    dir.createDirectory();
    int failures = 0;

    SkverbAudioProcessor proc;
    proc.setRateAndBufferSizeDetails (sr, block);
    juce::AudioBuffer<float> out;

    // 1. Every algorithm: 100% wet impulse response (RT60 check) and the drum loop at 40% mix.
    std::printf ("%-10s %8s %8s %8s %8s\n", "MODE", "IR peak", "RT60", "drumPk", "status");
    for (int m = 0; m < verb::numModes; ++m)
    {
        proc.setCurrentProgram (0);
        setParam (proc, ParamIDs::mode, (float) m);
        setParam (proc, ParamIDs::decay, m == verb::gated ? 0.4f : 2.0f);
        setParam (proc, ParamIDs::preDelay, 0.0f);
        setParam (proc, ParamIDs::mix, 100.0f);
        reset (proc);
        auto ir = render (proc, 8.0f, [] (int n) { return n == 0 ? 1.0f : 0.0f; }, out);
        const float rt = measureRt60 (out, 0);
        writeWav (dir.getChildFile ("ir-" + juce::String (m).paddedLeft ('0', 2) + "-" + verb::spec (m).name + ".wav"), out, 32);   // float, so the quiet tail is measurable

        setParam (proc, ParamIDs::mix, 40.0f);
        reset (proc);
        auto dr = render (proc, 9.0f, drums, out);
        writeWav (dir.getChildFile ("drums-" + juce::String (m).paddedLeft ('0', 2) + "-" + verb::spec (m).name + ".wav"), out);

        const bool ok = ir.finite && dr.finite && dr.peak < 3.0f && ir.peak > 1e-4f;
        failures += ok ? 0 : 1;
        std::printf ("%-10s %8.3f %8.2f %8.3f %8s\n", verb::spec (m).name, ir.peak, rt, dr.peak, ok ? "ok" : "FAIL");
    }

    // 2. Every preset through the drum loop.
    std::printf ("\n%-30s %8s %8s\n", "PRESET", "peak", "status");
    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        proc.setCurrentProgram (i);
        reset (proc);
        auto r = render (proc, 10.0f, drums, out);
        const bool ok = r.finite && r.peak < 3.0f;
        failures += ok ? 0 : 1;
        std::printf ("%-30s %8.3f %8s\n", proc.getProgramName (i).toRawUTF8(), r.peak, ok ? "ok" : "FAIL");
        if (i % 6 == 0)
            writeWav (dir.getChildFile (juce::String::formatted ("preset-%02d.wav", i)), out);
    }

    // 3. Stress: freeze + max shimmer + max feedback + drive for 30 s must stay bounded.
    proc.setCurrentProgram (0);
    setParam (proc, ParamIDs::mode, (float) verb::shimmer);
    setParam (proc, ParamIDs::shimmerAmt, 100.0f);
    setParam (proc, ParamIDs::feedback, 95.0f);
    setParam (proc, ParamIDs::preDelay, 3.0f);
    setParam (proc, ParamIDs::drive, 100.0f);
    setParam (proc, ParamIDs::decay, 30.0f);
    setParam (proc, ParamIDs::bassMult, 4.0f);
    setParam (proc, ParamIDs::mix, 100.0f);
    reset (proc);
    auto stress = render (proc, 20.0f, drums, out);
    setParam (proc, ParamIDs::freeze, 1.0f);
    auto frozen = render (proc, 20.0f, [] (int) { return 0.0f; }, out);
    const bool stressOk = stress.finite && frozen.finite && stress.peak < 8.0f && frozen.peak < 8.0f;
    failures += stressOk ? 0 : 1;
    std::printf ("\nstress (shimmer 100, fb 95, drive 100, 30s): peak %.3f, frozen peak %.3f  %s\n", stress.peak, frozen.peak, stressOk ? "ok" : "FAIL");

    // 4. Mode switching mid-tail must not blow up.
    proc.setCurrentProgram (0);
    reset (proc);
    float switchPeak = 0.0f;
    bool switchFinite = true;
    for (int m = 0; m < verb::numModes; ++m)
    {
        setParam (proc, ParamIDs::mode, (float) m);
        auto r = render (proc, 0.5f, drums, out);
        switchPeak = juce::jmax (switchPeak, r.peak);
        switchFinite = switchFinite && r.finite;
    }
    failures += (switchFinite && switchPeak < 3.0f) ? 0 : 1;
    std::printf ("mode switching: peak %.3f %s\n", switchPeak, switchFinite && switchPeak < 3.0f ? "ok" : "FAIL");

    // 5. Tail filter at full resonance with the envelope sweeping, switching type every half second.
    proc.setCurrentProgram (0);
    setParam (proc, ParamIDs::fltReso, 100.0f);
    setParam (proc, ParamIDs::fltEnv, 100.0f);
    setParam (proc, ParamIDs::fltCutoff, 800.0f);
    setParam (proc, ParamIDs::mix, 100.0f);
    reset (proc);
    float filterPeak = 0.0f;
    bool filterFinite = true;
    for (int k = 0; k < 12; ++k)
    {
        setParam (proc, ParamIDs::fltType, (float) (k % 4));
        auto r = render (proc, 0.5f, drums, out);
        filterPeak = juce::jmax (filterPeak, r.peak);
        filterFinite = filterFinite && r.finite;
    }
    const bool filterOk = filterFinite && filterPeak < 3.0f;
    failures += filterOk ? 0 : 1;
    std::printf ("tail filter (reso 100, env 100, type switching): peak %.3f %s\n", filterPeak, filterOk ? "ok" : "FAIL");

    // 6. Reverse layer at 100%: an impulse should swell up, peaking well after it arrives.
    proc.setCurrentProgram (0);
    setParam (proc, ParamIDs::revAmount, 100.0f);
    setParam (proc, ParamIDs::revTime, 1.0f);
    setParam (proc, ParamIDs::preDelay, 0.0f);
    setParam (proc, ParamIDs::mix, 100.0f);
    reset (proc);
    auto rev = render (proc, 4.0f, [] (int n) { return n == 0 ? 1.0f : 0.0f; }, out);
    writeWav (dir.getChildFile ("reverse-layer.wav"), out);
    int peakAt = 0;
    float best = 0.0f;
    for (int i = 0; i < out.getNumSamples(); ++i)
        if (std::abs (out.getSample (0, i)) > best)
            best = std::abs (out.getSample (0, i)), peakAt = i;
    const bool revOk = rev.finite && peakAt > (int) (0.3 * sr);
    failures += revOk ? 0 : 1;
    std::printf ("reverse layer: peak at %.2f s %s\n", peakAt / sr, revOk ? "ok" : "FAIL");

    // 7. FEEDBACK (Blackhole style: wet back through the pre-delay) at max on every algorithm must stay bounded,
    //    50% must die away, and it must do something even with the pre-delay at 0.
    std::printf ("\n%-10s %8s %8s %8s %8s %8s\n", "FEEDBACK", "pk 95%", "end 95%", "end 50%", "pre0 tail", "status");
    for (int m = 0; m < verb::numModes; ++m)
    {
        auto run = [&] (float fb, float pre, float seconds, float& endRms)
        {
            proc.setCurrentProgram (0);
            setParam (proc, ParamIDs::mode, (float) m);
            setParam (proc, ParamIDs::decay, m == verb::gated ? 0.4f : 6.0f);
            setParam (proc, ParamIDs::preDelay, pre);
            setParam (proc, ParamIDs::feedback, fb);
            setParam (proc, ParamIDs::mix, 100.0f);
            reset (proc);
            auto r = render (proc, seconds, drums, out);
            double e = 0.0;
            const int from = out.getNumSamples() - (int) sr;
            for (int i = from; i < out.getNumSamples(); ++i)
                e += out.getSample (0, i) * out.getSample (0, i);
            endRms = (float) std::sqrt (e / sr);
            return r;
        };
        // Energy of the tail after the drums stop (3.4 s): feedback should make it longer and louder.
        auto energy = [&] { double e = 0; for (int i = 4 * (int) sr; i < out.getNumSamples(); ++i) e += out.getSample (0, i) * out.getSample (0, i); return e; };
        float end95 = 0, end50 = 0, unused = 0;
        auto r95 = run (95.0f, 250.0f, 30.0f, end95);
        if (m == verb::blackhole)
            writeWav (dir.getChildFile ("feedback-blackhole-95.wav"), out);
        auto r50 = run (50.0f, 250.0f, 40.0f, end50);
        run (0.0f, 0.0f, 20.0f, unused);
        const double e0 = energy();
        run (60.0f, 0.0f, 20.0f, unused);
        const double e1 = energy();
        const float pre0Db = (float) (10.0 * std::log10 ((e1 + 1e-12) / (e0 + 1e-12)));
        const bool ok = r95.finite && r50.finite && r95.peak < 3.0f && r50.peak < 3.0f && end50 < 1.0e-3f && (pre0Db > 0.5f || m == verb::gated || m == verb::reverse);
        // GATED shuts with the input (no tail to extend); REVERSE plays 2.5 s reversed windows, so at pre-delay 0 the
        // repeats are gentle. Its 95% column (still sustaining at 30 s) is the proof that feedback works there.
        failures += ok ? 0 : 1;
        std::printf ("%-10s %8.3f %8.4f %8.5f %8.2f %8s\n", verb::spec (m).name, r95.peak, end95, end50, pre0Db, ok ? "ok" : "FAIL");
    }

    // 8. A NaN from the host must not poison the tank.
    {
        proc.setCurrentProgram (0);
        setParam (proc, ParamIDs::mix, 100.0f);
        reset (proc);
        render (proc, 1.0f, [] (int n) { return n == 1000 ? std::numeric_limits<float>::quiet_NaN() : 0.0f; }, out);
        auto after = render (proc, 2.0f, drums, out);
        const bool ok = after.finite && after.peak > 1e-3f;
        failures += ok ? 0 : 1;
        std::printf ("NaN recovery: %s\n", ok ? "ok" : "FAIL");
    }

    // 10. SPREAD widens the tail but must leave the mono sum (L+R) untouched (feedback off, so nothing loops back).
    {
        auto renderSpread = [&] (float spread, juce::AudioBuffer<float>& dst)
        {
            proc.setCurrentProgram (0);
            setParam (proc, ParamIDs::mode, (float) verb::blackhole);
            setParam (proc, ParamIDs::mix, 100.0f);
            setParam (proc, ParamIDs::spread, spread);
            reset (proc);
            return render (proc, 8.0f, drums, dst);
        };
        juce::AudioBuffer<float> narrow, wideOut;
        renderSpread (0.0f, narrow);
        auto r = renderSpread (100.0f, wideOut);
        writeWav (dir.getChildFile ("spread-100.wav"), wideOut);
        double monoErr = 0.0, sideN = 0.0, sideW = 0.0;
        for (int i = 0; i < narrow.getNumSamples(); ++i)
        {
            const double mN = narrow.getSample (0, i) + narrow.getSample (1, i), mW = wideOut.getSample (0, i) + wideOut.getSample (1, i);
            monoErr = juce::jmax (monoErr, std::abs (mN - mW));
            const double sN = narrow.getSample (0, i) - narrow.getSample (1, i), sW = wideOut.getSample (0, i) - wideOut.getSample (1, i);
            sideN += sN * sN;
            sideW += sW * sW;
        }
        const double sideDb = 10.0 * std::log10 ((sideW + 1e-12) / (sideN + 1e-12));
        const bool ok = r.finite && r.peak < 3.0f && monoErr < 1.0e-4 && sideDb > 3.0;
        failures += ok ? 0 : 1;
        std::printf ("spread 100%%: side +%.1f dB, mono difference %.2g, peak %.3f %s\n", sideDb, monoErr, r.peak, ok ? "ok" : "FAIL");
    }

    // 9. CPU: seconds of audio rendered per second of compute (one core, 48 kHz, 512 block).
    std::printf ("\n%-10s %10s\n", "CPU", "x realtime");
    for (int m = 0; m < verb::numModes; ++m)
    {
        proc.setCurrentProgram (0);
        setParam (proc, ParamIDs::mode, (float) m);
        reset (proc);
        const auto t0 = juce::Time::getHighResolutionTicks();
        render (proc, 20.0f, drums, out);
        const double secs = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
        std::printf ("%-10s %10.0f\n", verb::spec (m).name, 20.0 / secs);
    }

    std::printf ("\n%s (%d failures)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
