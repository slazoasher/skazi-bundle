// STB33 offline test: drives the processor like a host and checks what comes out.
//   Stb33Test            run every check (exit code 1 on failure)
#include "../Source/PluginProcessor.h"
#include "../Source/Presets.h"
#include <cstdio>

using namespace stb33;

namespace
{
constexpr double SR = 48000;
constexpr int BLOCK = 480; // 10 ms

struct Head : juce::AudioPlayHead
{
    bool playing = false; double ppq = 0, bpm = 120;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setIsPlaying (playing);
        if (playing) p.setPpqPosition (ppq);
        return p;
    }
};

int failures = 0;
void check (bool ok, const char* what)
{
    std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (! ok) ++failures;
}

void set (Stb33Processor& p, const char* id, float real)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (real));
}

// Renders `seconds`, calling events(block) for MIDI; returns RMS per 100 ms window.
template <typename Ev>
std::vector<double> render (Stb33Processor& p, Head& h, double seconds, Ev events, bool* finite = nullptr, float* peakOut = nullptr)
{
    std::vector<double> rms;
    juce::AudioBuffer<float> buf (2, BLOCK);
    double acc = 0; float peak = 0;
    const int blocks = (int) (seconds * SR / BLOCK);
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        events (b, midi);
        p.processBlock (buf, midi);
        if (h.playing) h.ppq += BLOCK / SR * h.bpm / 60.0;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < BLOCK; ++i)
            {
                const float x = buf.getSample (c, i);
                if (finite && ! std::isfinite (x)) *finite = false;
                acc += (double) x * x; peak = std::max (peak, std::abs (x));
            }
        if (b % 10 == 9) { rms.push_back (std::sqrt (acc / (20.0 * BLOCK))); acc = 0; }
    }
    if (peakOut) *peakOut = peak;
    return rms;
}
auto none = [] (int, juce::MidiBuffer&) {};

std::unique_ptr<Stb33Processor> fresh (Head& h)
{
    auto p = std::make_unique<Stb33Processor>();
    p->setPlayHead (&h);
    p->setRateAndBufferSizeDetails (SR, BLOCK);
    p->prepareToPlay (SR, BLOCK);
    return p;
}
double maxOf (const std::vector<double>& v, size_t from = 0, size_t to = SIZE_MAX)
{
    double m = 0;
    for (size_t i = from; i < std::min (to, v.size()); ++i) m = std::max (m, v[i]);
    return m;
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;

    { // nothing pressed: silence, with the host stopped and with it playing (DAW START off)
        Head h; auto p = fresh (h);
        check (maxOf (render (*p, h, 1.0, none)) < 1e-5, "idle, host stopped: silent");
        set (*p, "dawstart", 0); h.playing = true;
        check (maxOf (render (*p, h, 1.0, none)) < 1e-5, "host playing, DAW START off: silent");
    }
    { // RUN plays the pattern, stopping it goes quiet
        Head h; auto p = fresh (h);
        p->run (true);
        auto a = render (*p, h, 2.0, none);
        check (maxOf (a) > 0.02, "RUN: pattern plays");
        check (p->step.load() >= 0, "RUN: playhead moves");
        p->run (false);
        auto b = render (*p, h, 2.0, none);
        check (maxOf (b, 10) < 1e-3, "RUN off: silent within 1 s");
    }
    { // DAW play starts the pattern (DAW START on), DAW stop stops it, MIDI still works after
        Head h; auto p = fresh (h);
        h.playing = true;
        check (maxOf (render (*p, h, 1.5, none)) > 0.02, "DAW play starts the pattern");
        h.playing = false;
        check (maxOf (render (*p, h, 2.0, none), 10) < 1e-3, "DAW stop stops it");
        auto m = render (*p, h, 1.5, [] (int b, juce::MidiBuffer& mb) {
            if (b == 10) mb.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), 0);
            if (b == 60) mb.addEvent (juce::MidiMessage::noteOff (1, 48), 0); });
        check (maxOf (m, 2, 5) > 0.02 && maxOf (m, 12) < 1e-3, "after stop: MIDI note plays and ends");
    }
    { // SYNTH mode: notes play, overlapping notes slide, nothing hangs
        Head h; auto p = fresh (h);
        set (*p, "mode", ModeSynth);
        auto m = render (*p, h, 3.0, [] (int b, juce::MidiBuffer& mb) {
            if (b == 10) mb.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), 0);
            if (b == 40) mb.addEvent (juce::MidiMessage::noteOn (1, 55, (juce::uint8) 120), 0);
            if (b == 60) mb.addEvent (juce::MidiMessage::noteOff (1, 48), 0);
            if (b == 80) mb.addEvent (juce::MidiMessage::noteOff (1, 55), 0); });
        check (maxOf (m, 2, 8) > 0.02, "SYNTH: notes play");
        check (maxOf (m, 10) < 1e-3, "SYNTH: silent after the last note off");
        p->run (true);
        check (maxOf (render (*p, h, 1.0, none)) < 1e-3, "SYNTH: RUN does not start the pattern");
    }
    { // KEY mode: a held key runs the pattern, releasing it stops
        Head h; auto p = fresh (h);
        set (*p, "mode", ModeKey);
        auto m = render (*p, h, 3.0, [] (int b, juce::MidiBuffer& mb) {
            if (b == 10) mb.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
            if (b == 150) mb.addEvent (juce::MidiMessage::noteOff (1, 60), 0); });
        check (maxOf (m, 2, 14) > 0.02, "KEY: held key plays the pattern");
        check (maxOf (m, 18) < 1e-3, "KEY: release stops it");
    }
    { // KEY from the piano roll: a note written mid-bar starts at step 1 and stays in time with the DAW
        Head h; auto p = fresh (h);
        set (*p, "mode", ModeKey); set (*p, "dawstart", 0);
        h.playing = true; h.ppq = 10.3; // 120 bpm: one step = 1/8 s, one 10 ms block = 0.08 steps
        render (*p, h, 0.01, [] (int b, juce::MidiBuffer& mb) { if (b == 0) mb.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0); });
        const int first = p->step.load();
        render (*p, h, 0.26, none); // 2.08 steps later
        const int later = p->step.load();
        std::printf ("      piano-roll note: first step %d, 0.26 s later step %d\n", first, later);
        check (first == 0 && later == 2, "KEY: a piano-roll note starts the pattern at step 1, in time");
    }
    { // PANIC stops everything at once, including the reverb tail
        Head h; auto p = fresh (h);
        set (*p, "reverb", 1); set (*p, "delay", 1);
        p->run (true);
        render (*p, h, 1.0, none);
        p->panic();
        auto a = render (*p, h, 0.5, none);
        check (maxOf (a) < 1e-4, "PANIC: instant silence");
    }
    { // every sound on every sequence: finite, audible, no overload; print the level table
        Head h;
        double lo = 1e9, hi = 0;
        bool allFinite = true;
        for (int s = 0; s < (int) std::size (soundPresets); ++s)
        {
            auto p = fresh (h);
            p->setCurrentProgram (s);
            set (*p, "pattern", (float) s);
            p->run (true);
            bool finite = true; float peak = 0;
            auto a = render (*p, h, 4.0, none, &finite, &peak);
            double sum = 0; for (size_t i = 5; i < a.size(); ++i) sum += a[i];
            const double level = sum / (double) (a.size() - 5);
            lo = std::min (lo, level); hi = std::max (hi, level);
            allFinite = allFinite && finite && peak < 2.0f;
            std::printf ("      %-18s on %-18s rms %.3f peak %.2f\n", soundPresets[s].name, seqPresets[s].name, level, peak);
        }
        check (allFinite, "presets: finite, peak < 2");
        check (lo > 0.01, "presets: none silent");
        std::printf ("      level spread %.1f dB\n", 20 * std::log10 (hi / lo));
    }
    { // RANDOM: 60 sounds, always audible and finite
        Head h; bool ok = true; double quiet = 1;
        for (int i = 0; i < 60; ++i)
        {
            auto p = fresh (h);
            p->randomSound(); p->run (true);
            bool finite = true; float peak = 0;
            auto a = render (*p, h, 2.0, none, &finite, &peak);
            ok = ok && finite && peak < 2.0f;
            quiet = std::min (quiet, maxOf (a));
        }
        check (ok, "RANDOM: finite, peak < 2");
        check (quiet > 0.01, "RANDOM: never silent");
    }
    { // scale lock: nearest scale note, ties go down, any root and octave
        bool ok = snapToScale (1, 0, 1) == 0      // C# in C minor -> C
               && snapToScale (4, 0, 1) == 3      // E -> D#
               && snapToScale (6, 0, 1) == 5      // F# (tie F/G) -> F
               && snapToScale (11, 0, 1) == 10    // B -> A#
               && snapToScale (-1, 0, 1) == -2    // B below -> A#
               && snapToScale (1, 9, 1) == 0      // C# in A minor -> C
               && snapToScale (4, 0, 6) == 3      // E in C penta -> D#
               && snapToScale (8, 0, 6) == 7;     // G# (tie G/A#) -> G
        for (int n = -12; n < 24; ++n) ok = ok && snapToScale (n, 5, 0) == n; // OFF changes nothing
        for (int r = 0; r < 12; ++r)
            for (int s = 1; s < NumScales; ++s)
                for (int n = -12; n < 24; ++n)
                {
                    const int q = snapToScale (n, r, s);
                    ok = ok && std::abs (q - n) <= 2 && (scaleMasks[s] >> (((q - r) % 12 + 12) % 12) & 1);
                }
        check (ok, "scale: notes snap into the key");
    }
    { // BURN: louder and thicker but no jump, finite; off = no change
        Head h; double lv[3] {}; bool finite = true; float peak = 0;
        for (int k = 0; k < 3; ++k)
        {
            auto p = fresh (h);
            if (k > 0) { set (*p, "burnon", 1); set (*p, "burn", k == 1 ? 0.6f : 1.0f); }
            p->run (true);
            auto a = render (*p, h, 3.0, none, &finite, &peak);
            double s = 0; for (size_t i = 5; i < a.size(); ++i) s += a[i];
            lv[k] = s / (double) (a.size() - 5);
        }
        std::printf ("      burn level: off %.3f, 60%% %.3f (%+.1f dB), 100%% %.3f (%+.1f dB), peak %.2f\n",
                     lv[0], lv[1], 20 * std::log10 (lv[1] / lv[0]), lv[2], 20 * std::log10 (lv[2] / lv[0]), peak);
        check (finite && peak < 1.5f, "BURN: finite, peak < 1.5");
        check (lv[1] > lv[0] * 1.12 && lv[2] > lv[0] * 1.12 && lv[2] < lv[0] * 2.0, "BURN: +1 to +6 dB louder");
    }
    { // stress: odd sample rates and buffer sizes, everything up full, mono and stereo
        bool ok = true; float worst = 0;
        for (double sr : { 44100.0, 96000.0, 192000.0 })
            for (int bs : { 1, 37, 2048 })
                for (int ch : { 1, 2 })
                {
                    Head h; h.playing = true;
                    Stb33Processor p; p.setPlayHead (&h);
                    p.setRateAndBufferSizeDetails (sr, bs); p.prepareToPlay (sr, bs);
                    for (auto* id : { "drive", "ott", "delay", "reverb", "width", "reso", "accent", "envmod", "burnon", "burn", "pglide", "swing" }) set (p, id, 1);
                    set (p, "scale", 3);
                    juce::AudioBuffer<float> buf (ch, bs);
                    const int blocks = (int) (1.5 * sr / bs);
                    for (int b = 0; b < blocks; ++b)
                    {
                        juce::MidiBuffer m;
                        p.processBlock (buf, m);
                        h.ppq += bs / sr * h.bpm / 60.0;
                        for (int c = 0; c < ch; ++c)
                            for (int i = 0; i < bs; ++i)
                            {
                                const float x = buf.getSample (c, i);
                                if (! std::isfinite (x)) ok = false;
                                worst = std::max (worst, std::abs (x));
                            }
                    }
                }
        std::printf ("      stress worst peak %.2f\n", worst);
        check (ok && worst < 2.0f, "stress: 44.1/96/192 kHz, blocks 1/37/2048, mono + stereo: finite, no overload");
    }
    { // mono with big blocks: the pattern keeps its timing (each 512-sample chunk has its own position)
        Head h; h.playing = true;
        Stb33Processor p; p.setPlayHead (&h);
        p.setRateAndBufferSizeDetails (48000, 2048); p.prepareToPlay (48000, 2048);
        juce::AudioBuffer<float> mono (1, 2048), stereo (2, 2048);
        Head h2; h2.playing = true;
        Stb33Processor q; q.setPlayHead (&h2);
        q.setRateAndBufferSizeDetails (48000, 2048); q.prepareToPlay (48000, 2048);
        double diff = 0, energy = 0;
        for (int b = 0; b < 47; ++b)
        {
            juce::MidiBuffer m1, m2;
            p.processBlock (mono, m1); q.processBlock (stereo, m2);
            h.ppq += 2048 / 48000.0 * 2; h2.ppq = h.ppq;
            for (int i = 0; i < 2048; ++i)
            {
                const double s = 0.5 * (stereo.getSample (0, i) + stereo.getSample (1, i));
                diff += std::abs (mono.getSample (0, i) - s); energy += std::abs (s);
            }
        }
        std::printf ("      mono vs stereo difference %.1f%%\n", 100 * diff / energy);
        check (diff < 0.05 * energy, "mono, 2048 blocks: same notes and timing as stereo");
    }
    { // leaving MIDI NOTE mode: RUN plays the pattern at its written pitch, not the last note's key
        auto crossings = [] (Stb33Processor& p, Head& h) {
            juce::AudioBuffer<float> buf (2, BLOCK); int z = 0; float prev = 0;
            for (int b = 0; b < 100; ++b)
            {
                juce::MidiBuffer m; p.processBlock (buf, m);
                for (int i = 0; i < BLOCK; ++i) { const float x = buf.getSample (0, i); if ((prev < 0) != (x < 0)) ++z; prev = x; }
            }
            (void) h; return z;
        };
        juce::Array<juce::var> held; // one long C, held with slides so the voice never stops
        for (int i = 0; i < NumSteps; ++i) held.add (Step { 0, 1, false, true, true }.pack());
        Head h1; auto a = fresh (h1);
        a->setPattern (0, held, 16); set (*a, "cutoff", 1); set (*a, "reso", 0);
        set (*a, "mode", ModeKey);
        render (*a, h1, 0.2, [] (int b, juce::MidiBuffer& mb) {
            if (b == 0) mb.addEvent (juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100), 0);
            if (b == 10) mb.addEvent (juce::MidiMessage::noteOff (1, 72), 0); });
        set (*a, "mode", ModePattern); a->run (true);
        Head h2; auto b = fresh (h2);
        b->setPattern (0, held, 16); set (*b, "cutoff", 1); set (*b, "reso", 0);
        b->run (true);
        const int za = crossings (*a, h1), zb = crossings (*b, h2);
        std::printf ("      after MIDI NOTE mode: %d crossings, fresh: %d\n", za, zb);
        check (std::abs (za - zb) < zb / 10, "leaving MIDI NOTE mode: pattern back at its written pitch");
    }
    { // CLASSIC ACID library: every line plays, and a loaded name survives a project save
        Head h; bool ok = true;
        for (auto& c : classicSeqs)
        {
            auto p = fresh (h);
            juce::Array<juce::var> st; int notes = 0;
            for (int x : c.steps) { st.add (x); ok = ok && x >= 0 && x <= 511; notes += Step::unpack (x).on; }
            p->setPattern (0, st, 16, c.name); p->run (true);
            const double lvl = maxOf (render (*p, h, 2.0, none));
            if (lvl < 0.02 || notes < 4) { ok = false; std::printf ("      quiet or empty: %s\n", c.name); }
        }
        check (ok, "classics: all 24 lines valid and audible");
        auto p = fresh (h);
        juce::Array<juce::var> st; for (int x : classicSeqs[3].steps) st.add (x);
        p->setPattern (7, st, 16, classicSeqs[3].name);
        juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = fresh (h); q->setStateInformation (mb.getData(), (int) mb.getSize());
        auto list = q->patternsVar();
        check (list[7]["name"].toString() == classicSeqs[3].name && list[0]["name"].toString() == seqPresets[0].name,
               "classics: slot name saved with the project");
    }
    { // state round trip keeps patterns, lengths and params
        Head h; auto p = fresh (h);
        juce::Array<juce::var> steps; for (int i = 0; i < NumSteps; ++i) steps.add (Step { i % 12, i % 3, i % 2 == 0, i % 5 == 0, i % 4 != 3 }.pack());
        p->setPattern (31, steps, 37);
        set (*p, "cutoff", 0.123f);
        juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = fresh (h); q->setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = q->bank.len (31) == 37;
        for (int i = 0; i < NumSteps; ++i) same = same && q->bank.get (31, i).pack() == (int) steps[i];
        check (same, "state: pattern + length restored");
        check (std::abs (q->apvts.getRawParameterValue ("cutoff")->load() - 0.123f) < 1e-4, "state: params restored");
    }

    std::printf ("\n%s (%d failures)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
