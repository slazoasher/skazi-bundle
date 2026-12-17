// Renders every BULLY preset and a pile of FULL RANDOM sounds and checks they behave.
#include "../Source/Engine.h"
#include "../Source/Presets.h"
#include "../Source/Arp.h"
#include <array>
#include <juce_dsp/juce_dsp.h>
#include <chrono>
#include <cstdio>
#include <set>

using namespace bully;

namespace
{
    int failures = 0;
    void expect (bool ok, const juce::String& what, const juce::String& detail = {})
    {
        if (! ok) ++failures;
        std::printf ("%-50s %s  %s\n", what.toRawUTF8(), ok ? "OK  " : "FAIL", detail.toRawUTF8());
    }

    std::vector<float> valuesOf (const std::map<juce::String, float>& m)
    {
        std::vector<float> v;
        for (auto& d : paramDefs()) v.push_back (m.at (d.id));
        return v;
    }

    struct Result { float peak = 0; double rms = 0; bool finite = true; double seconds = 0; std::vector<float> left; };

    // plays notes (chord or one note) for `holdSec`, then lets go
    Result render (const std::vector<float>& v, std::vector<int> notes, double holdSec, double totalSec, bool keep = false)
    {
        const double sr = 48000.0;
        const int block = 256;
        auto engine = std::make_unique<Engine>(); // far too big for the stack
        auto& e = *engine;
        e.prepare (sr, block);
        juce::AudioBuffer<float> buf (2, block);
        Result r;
        const int total = (int) (sr * totalSec), off = (int) (sr * holdSec);
        double sum = 0;
        skazi::HostTime ht;
        const auto t0 = std::chrono::high_resolution_clock::now();
        for (int pos = 0; pos < total; pos += block)
        {
            juce::MidiBuffer midi;
            if (pos == 0) for (int n : notes) midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0);
            if (off >= pos && off < pos + block) for (int n : notes) midi.addEvent (juce::MidiMessage::noteOff (1, n), off - pos);
            e.render (buf, midi, v.data(), ht);
            for (int i = 0; i < block; ++i)
            {
                const float l = buf.getSample (0, i), rr = buf.getSample (1, i);
                if (! std::isfinite (l) || ! std::isfinite (rr)) r.finite = false;
                r.peak = std::max ({ r.peak, std::abs (l), std::abs (rr) });
                sum += 0.5 * ((double) l * l + (double) rr * rr);
                if (keep) r.left.push_back (l);
            }
        }
        r.seconds = std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
        r.rms = std::sqrt (sum / total);
        return r;
    }

    // strongest frequency between lo and hi over x[from, to): the power at each frequency is
    // averaged over 8 slices (Welch), so a noise-driven measurement doesn't jump around
    double peakHz (const std::vector<float>& x, int from, int to, double lo, double hi, double sr)
    {
        const int slices = 8, len = (to - from) / slices;
        double best = 0, bestHz = lo;
        for (double f = lo; f <= hi; f *= 1.005)
        {
            double power = 0;
            for (int s = 0; s < slices; ++s)
            {
                double re = 0, im = 0;
                for (int i = from + s * len; i < from + (s + 1) * len; ++i)
                {
                    const double ph = juce::MathConstants<double>::twoPi * f * i / sr;
                    re += x[(size_t) i] * std::cos (ph); im += x[(size_t) i] * std::sin (ph);
                }
                power += re * re + im * im;
            }
            if (power > best) { best = power; bestHz = f; }
        }
        return bestHz;
    }

    // rough pitch by counting upward zero crossings
    double pitchOf (const std::vector<float>& x, int from, int to, double sr)
    {
        int c = 0;
        for (int i = from + 1; i < to; ++i) if (x[(size_t) i - 1] < 0 && x[(size_t) i] >= 0) ++c;
        return c * sr / (to - from);
    }
}

int main (int argc, char** argv)
{
    WaveBank::get();
    if (argc > 1 && juce::String (argv[1]) == "--levels") // measure every preset and write Source/PresetLevels.h
    {
        juce::String out ("#pragma once\n// Written by BullyTest --levels: each preset's VOLUME so it peaks near -6 dB\n#define BULLY_HAS_PRESET_LEVELS 1\nstatic const float kPresetVolume[] = {\n");
        int i = 0;
        for (auto& p : presets())
        {
            const bool bassish = p.category.contains ("BASS") || p.category == "REESE" || p.category == "GROWL";
            const bool slow = p.category == "PAD" || p.category == "FX RISER" || p.category == "CHAOS";
            const double hold = slow ? 3.0 : 0.8;
            const auto r = render (valuesOf (p.values), bassish ? std::vector<int> { 36 } : std::vector<int> { 60, 64, 67 }, hold, hold + 0.8);
            float vol = p.values.at ("vol") + juce::Decibels::gainToDecibels (0.45f / juce::jmax (0.01f, r.peak));
            vol = juce::jlimit (-30.0f, 12.0f, std::round (vol * 10.0f) / 10.0f);
            out << "    " << juce::String (vol, 1) << "f," << ((++i % 12) == 0 ? "\n" : "");
        }
        out << "\n};\n";
        juce::File (argv[2]).replaceWithText (out);
        std::printf ("wrote %d levels\n", i);
        return 0;
    }
    const auto defaults = valuesOf (skazi::defaultValues (paramDefs()));

    // init sound plays at the right pitch
    {
        auto v = defaults;
        v[(size_t) pid ("oatab")] = 0; v[(size_t) pid ("oapos")] = 0; // pure sine
        v[(size_t) pid ("f1on")] = 0;
        const auto r = render (v, { 69 }, 1.0, 1.0, true);
        const double hz = pitchOf (r.left, 12000, 36000, 48000.0);
        expect (std::abs (hz - 440.0) < 3.0, "A4 sine plays at 440 Hz", juce::String (hz, 1) + " Hz");
    }

    // every table, every warp: finite and not silent at a high note (aliasing guard keeps it clean)
    {
        int bad = 0;
        for (int t = 0; t < kTables; ++t)
            for (int w = 0; w < NumWarps; ++w)
            {
                auto v = defaults;
                v[(size_t) pid ("oatab")] = (float) t; v[(size_t) pid ("oapos")] = 60;
                v[(size_t) pid ("oaw1t")] = (float) w; v[(size_t) pid ("oaw1")] = 70;
                v[(size_t) pid ("obon")] = 1;
                const auto r = render (v, { 96 }, 0.3, 0.4);
                if (! r.finite || r.peak > 1.0f || r.rms < 0.003) if (++bad <= 4) std::printf ("  table %d warp %d rms %.4f peak %.2f\n", t, w, r.rms, r.peak);
            }
        expect (bad == 0, "12 tables x 10 warps sound", juce::String (bad) + " bad");
    }

    // every filter type
    {
        int bad = 0;
        for (int f = 0; f < NumFilterTypes; ++f)
        {
            auto v = defaults;
            v[(size_t) pid ("f1type")] = (float) f; v[(size_t) pid ("f1res")] = 80; v[(size_t) pid ("f1cut")] = 800; v[(size_t) pid ("f1drv")] = 50;
            const auto r = render (v, { 48, 55, 60 }, 0.5, 0.7);
            if (! r.finite || r.peak > 1.0f || r.rms < 0.002) if (++bad <= 4) std::printf ("  filter %d rms %.4f peak %.2f\n", f, r.rms, r.peak);
        }
        expect (bad == 0, juce::String (NumFilterTypes) + " filter types sound at high resonance", juce::String (bad) + " bad");
    }

    // SHARP 24: white noise in, high resonance; the ringing peak must sit on the CUTOFF knob
    {
        juce::String detail;
        bool ok = true;
        for (float cut : { 300.0f, 1500.0f, 6000.0f })
        {
            auto v = defaults;
            for (auto id : { "oaon", "obon", "ocon" }) v[(size_t) pid (id)] = 0;
            v[(size_t) pid ("non")] = 1; v[(size_t) pid ("nlvl")] = 60; v[(size_t) pid ("nf1")] = 1;
            v[(size_t) pid ("ntype")] = 0; v[(size_t) pid ("ntone")] = 100; // flat white noise, so the spectrum does not tilt the peak
            v[(size_t) pid ("f1type")] = (float) FSharp24; v[(size_t) pid ("f1cut")] = cut; v[(size_t) pid ("f1res")] = 85;
            v[(size_t) pid ("f1key")] = 0; v[(size_t) pid ("f1drv")] = 0;
            const auto r = render (v, { 60 }, 3.0, 3.0, true);
            const double hz = peakHz (r.left, 24000, 144000, cut * 0.6, cut * 1.6, 48000.0);
            ok = ok && r.finite && r.peak <= 1.0f && std::abs (hz / cut - 1.0) < 0.06;
            detail << juce::String (juce::roundToInt (cut)) << "->" << juce::String (juce::roundToInt (hz)) << " Hz  ";
        }
        expect (ok, "SHARP 24 resonance peak on the cutoff", detail);
    }

    // the psy recipe: ENV 2 on pitch gives a click that settles back to the note
    {
        const auto& list = presets();
        const auto it = std::find_if (list.begin(), list.end(), [] (const skazi::Preset& p) { return p.name == "Bully Roller"; });
        expect (it != list.end(), "Bully Roller preset exists");
        if (it != list.end())
        {
            auto v = valuesOf (it->values);
            const auto r = render (v, { 45 }, 0.12, 0.2, true);
            expect (r.finite && r.peak <= 1.0f && r.rms > 0.01, "Bully Roller plays", "rms " + juce::String (r.rms, 3));
            const auto r2 = render (v, { 45 }, 0.12, 0.2, true);
            bool same = r.left.size() == r2.left.size();
            for (size_t i = 0; same && i < r.left.size(); ++i) same = std::abs (r.left[i] - r2.left[i]) < 1.0e-6f;
            expect (same, "phase-locked: every hit identical");
        }
    }

    // ---- 2.0 SUPER SYNTH ----
    {
        std::map<juce::String, float> defs;
        for (auto& d : paramDefs()) defs[d.id] = d.def;
        auto with = [&] (std::initializer_list<std::pair<const char*, float>> changes)
        {
            auto m = defs;
            for (auto& [k, x] : changes) m[k] = x;
            return valuesOf (m);
        };
        const double sr = 48000.0;

        // SUB alone: its pitch sits an octave under the note
        {
            const auto r = render (with ({ { "oaon", 0 }, { "subon", 1 }, { "suboct", -1 }, { "f1on", 0 } }), { 57 }, 1.0, 1.0, true);
            const double hz = peakHz (r.left, 4800, 48000, 80, 400, sr);
            expect (r.finite && std::abs (hz - 110.0) < 4.0, "SUB osc plays an octave under the note", juce::String (hz, 1) + " Hz");
        }
        // FILTER 3 as a high-pass takes the low end away
        {
            const auto dry = render (with ({}), { 36 }, 1.0, 1.0);
            const auto hp = render (with ({ { "f3on", 1 }, { "f3type", FHp24 }, { "f3cut", 3000 } }), { 36 }, 1.0, 1.0);
            expect (hp.finite && hp.rms < dry.rms * 0.5, "FILTER 3 high-pass cuts the lows", juce::String (dry.rms, 3) + " -> " + juce::String (hp.rms, 3));
        }
        // STEP SEQ in NOTE mode: step 2 is an octave up
        {
            auto v = with ({ { "seqon", 1 }, { "seqmode", 1 }, { "seqrate", 2 }, { "seqlen", 2 }, { "sq2", 100 }, { "f1on", 0 }, { "oatab", 3 }, { "oauni", 1 } });
            const auto r = render (v, { 57 }, 1.0, 1.0, true);
            const double a = pitchOf (r.left, 2400, 22000, sr), b = pitchOf (r.left, 26400, 46000, sr);
            expect (std::abs (a - 220.0) < 8.0 && std::abs (b - 440.0) < 15.0, "STEP SEQ (NOTE) steps an octave up", juce::String (a, 1) + " Hz then " + juce::String (b, 1) + " Hz");
        }
        // USER wavetable: any audio becomes a playable table
        {
            std::vector<float> audio (48000 * 2);
            for (size_t i = 0; i < audio.size(); ++i)
            {
                const double t = (double) i / 48000.0, f = 110.0 * (1.0 + t);
                audio[i] = (float) (std::sin (juce::MathConstants<double>::twoPi * f * t) + 0.5 * std::sin (juce::MathConstants<double>::twoPi * 3.1 * f * t));
            }
            auto table = WaveBank::fromFrames (WaveBank::framesFromAudio (audio.data(), (int) audio.size()));
            auto serum = WaveBank::fromFrames (WaveBank::framesFromAudio (audio.data(), WaveBank::kSource * 8));
            auto engine = std::make_unique<Engine>();
            engine->prepare (sr, 256);
            engine->userBank[0].store (table.get());
            const auto v = with ({ { "oatab", (float) kUserTable }, { "oapos", 50 } });
            juce::AudioBuffer<float> buf (2, 256);
            skazi::HostTime ht;
            float peak = 0; bool finite = true;
            for (int b = 0; b < 200; ++b)
            {
                juce::MidiBuffer midi;
                if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
                engine->render (buf, midi, v.data(), ht);
                for (int i = 0; i < 256; ++i) { finite = finite && std::isfinite (buf.getSample (0, i)); peak = std::max (peak, std::abs (buf.getSample (0, i))); }
            }
            float basic = 0;
            {
                auto e2 = std::make_unique<Engine>(); e2->prepare (sr, 256);
                const auto v0 = with ({ { "oatab", 0 }, { "oapos", 50 } });
                for (int b = 0; b < 200; ++b) { juce::MidiBuffer midi; if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0); e2->render (buf, midi, v0.data(), ht); basic = std::max (basic, buf.getMagnitude (0, 0, 256)); }
            }
            std::printf ("  user table peak %.3f, basic table peak %.3f\n", peak, basic);
            expect (table != nullptr && serum != nullptr && finite && peak > 0.05f && peak <= 1.0f, "USER wavetable from audio plays", "peak " + juce::String (peak, 2));
            engine->userBank[0].store (nullptr);
            expect (WaveBank::fromFrames ({ 1.0f, 2.0f }) == nullptr, "a broken user table is refused");
        }
        // ARP modes: CONVERGE / DIVERGE / THUMB / PINKY over 4 held notes
        {
            auto steps = [&] (int mode)
            {
                Arp arp; arp.prepare (sr);
                Arp::Settings s; s.on = true; s.mode = mode; s.rate = 4;
                skazi::HostTime ht;
                std::vector<int> got;
                for (int b = 0; b < 400 && got.size() < 6; ++b)
                {
                    juce::MidiBuffer midi;
                    if (b == 0) for (int n : { 60, 64, 67, 72 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0);
                    arp.process (midi, 256, s, ht);
                    for (const auto m : midi) if (m.getMessage().isNoteOn()) got.push_back (m.getMessage().getNoteNumber());
                }
                juce::String str;
                for (int n : got) str << n << " ";
                return str.trim();
            };
            const auto c = steps (AConverge), d = steps (ADiverge), t = steps (AThumb), p = steps (APinky);
            expect (c == "60 72 64 67 60 72" && t == "60 64 60 67 60 72" && p == "72 60 72 64 72 67" && d.length() > 0,
                    "ARP CONVERGE / DIVERGE / THUMB / PINKY", c + " | " + d + " | " + t + " | " + p);
        }
        // SHIMMER + WIDENER + COMP all the way up on every preset stays clean
        {
            int bad = 0;
            const auto& all = presets();
            for (size_t i = 0; i < all.size(); i += 23)
            {
                auto m = all[i].values;
                m["rvon"] = 1; m["rvshim"] = 100; m["rvdec"] = 100; m["wdon"] = 1; m["wdwid"] = 200; m["cpon"] = 1; m["cpthr"] = -40; m["cprat"] = 20;
                m["subon"] = 1; m["f3on"] = 1; m["f3type"] = (float) (i % NumFilterTypes); m["f3res"] = 100;
                const auto r = render (valuesOf (m), { 48, 55, 60 }, 1.5, 4.0);
                if (! (r.finite && r.peak <= 1.0f && r.rms > 0.001)) ++bad;
            }
            expect (bad == 0, "SHIMMER + WIDENER + COMP + SUB + F3 maxed stay clean", juce::String (bad) + " bad");
        }
    }

    // presets
    const auto& list = presets();
    std::set<juce::String> names;
    std::set<std::map<juce::String, float>> distinct;
    int bad = 0;
    double cpu = 0, audio = 0;
    std::map<juce::String, float> catPeak;
    std::map<juce::String, int> catCount;
    int plain = 0; // presets without a warp or with fewer than 3 FX
    for (auto& p : list)
    {
        names.insert (p.category + "/" + p.name);
        distinct.insert (p.values);
        const auto v = valuesOf (p.values);
        const bool bassish = p.category.contains ("BASS") || p.category == "REESE" || p.category == "GROWL";
        const bool slow = p.category == "PAD" || p.category == "FX RISER" || p.category == "CHAOS";
        const double hold = slow ? 3.0 : 0.8, total = hold + 0.8;
        const auto r = render (v, bassish ? std::vector<int> { 36 } : std::vector<int> { 60, 64, 67 }, hold, total);
        cpu += r.seconds; audio += total;
        catPeak[p.category] += r.peak; catCount[p.category]++;
        // the 2.0 BASS LIBRARY skips the shared warp + FX chain on purpose: each bass keeps its own character
        static const std::set<juce::String> bassLibrary { "SINE & SUB BASS", "SQUARE BASS", "SAW BASS", "PSY ROLL BASS", "ACID BASS", "REESE BASS",
                                                          "FM GROWL BASS", "METAL RING BASS", "PLUCK DONK BASS", "LONG TAIL BASS", "FOLD DIRT BASS", "WEIRD BASS" };
        if (p.category != "FACTORY" && bassLibrary.count (p.category) == 0)
        {
            int fx = 0;
            for (const char* id : { "hyon", "dson", "moon", "fson", "oton", "eqon", "dlon", "rvon" }) fx += p.values.at (id) > 0.5f ? 1 : 0;
            if (fx < 3 || (int) p.values.at ("oaw1t") == WNone) ++plain;
        }
        if (! (r.finite && r.peak < 0.99f && r.peak > 0.15f))
            if (++bad <= 8) std::printf ("  bad preset %s / %s rms %.4f peak %.2f\n", p.category.toRawUTF8(), p.name.toRawUTF8(), r.rms, r.peak);
    }
    for (auto& [cat, sum] : catPeak) std::printf ("  %-14s average peak %.2f\n", cat.toRawUTF8(), sum / catCount[cat]);
    std::printf ("\n%d presets, %.1f%% of real time per preset (one core)\n", (int) list.size(), 100.0 * cpu / audio);
    expect (names.size() == list.size(), "every preset name unique in its folder");
    expect (distinct.size() == list.size(), "every preset's settings different");
    expect (bad == 0, "every preset sounds, no overs", juce::String (bad) + " bad");
    expect (plain == 0, "every style preset: warp + 3 or more FX", juce::String (plain) + " plain");

    // FULL RANDOM
    {
        juce::Random rng (42);
        int rbad = 0, quiet = 0;
        std::set<std::map<juce::String, float>> seen;
        for (int i = 0; i < 150; ++i)
        {
            const auto p = randomPreset (rng);
            seen.insert (p.values);
            const auto r = render (valuesOf (p.values), { 48, 60, 67 }, 0.6, 1.0);
            if (! r.finite || r.peak > 1.0f) if (++rbad <= 4) std::printf ("  random %d peak %.2f finite %d\n", i, r.peak, (int) r.finite);
            if (r.rms < 0.002) ++quiet;
        }
        expect (rbad == 0, "150 FULL RANDOM sounds finite, no overs", juce::String (rbad) + " bad");
        expect (quiet <= 6, "FULL RANDOM almost never silent", juce::String (quiet) + " quiet of 150");
        expect (seen.size() == 150, "FULL RANDOM never repeats");
    }

    // 16 voices of a heavy patch stay real-time
    {
        auto v = defaults;
        for (const char* o : { "a", "b", "c" })
        {
            v[(size_t) pid (std::string ("o") + o + "on")] = 1; v[(size_t) pid (std::string ("o") + o + "uni")] = 8;
            v[(size_t) pid (std::string ("o") + o + "w1t")] = WSync; v[(size_t) pid (std::string ("o") + o + "w1")] = 50;
        }
        v[(size_t) pid ("poly")] = 16; v[(size_t) pid ("f2on")] = 1;
        for (const char* fx : { "hyon", "dson", "moon", "oton", "dlon", "rvon" }) v[(size_t) pid (fx)] = 1;
        std::vector<int> chord; for (int i = 0; i < 16; ++i) chord.push_back (40 + i * 3);
        const auto r = render (v, chord, 2.0, 2.0);
        expect (r.seconds < 2.0 * 0.5, "16 voices x 3 osc x 8 unison + FX under 50% CPU", juce::String (100.0 * r.seconds / 2.0, 1) + "%");
    }

    // ---- VARIETY: how different the presets sound from each other ----
    // Six features per preset from one held bass note (C2, 1 s, then 0.5 s of tail):
    // brightness, sustain, tail, sub weight, movement, stereo width. BULLY: the bass block right after FACTORY. Each is scaled by its spread over
    // all presets; a preset's distance to its closest neighbour says how much it stands apart.
    {
        const auto& all = presets();
        const double sr = 48000.0;
        std::vector<std::array<double, 8>> feats;
        for (size_t pi = 2; pi < all.size() && pi < 2 + 120; ++pi)
        {
            const auto vals = valuesOf (all[pi].values);
            auto engine = std::make_unique<Engine>();
            auto& e = *engine;
            e.prepare (sr, 256);
            skazi::HostTime ht;
            const int total = (int) (sr * 1.5), off = (int) sr;
            juce::AudioBuffer<float> buf (2, 256);
            std::vector<float> L, R;
            for (int pos = 0; pos < total; pos += 256)
            {
                juce::MidiBuffer midi;
                if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 36, 0.9f), 0);
                if (off >= pos && off < pos + 256) midi.addEvent (juce::MidiMessage::noteOff (1, 36), off - pos);
                e.render (buf, midi, vals.data(), ht);
                for (int i = 0; i < 256; ++i) { L.push_back (buf.getSample (0, i)); R.push_back (buf.getSample (1, i)); }
            }
            auto rms = [&] (double t0, double t1)
            {
                double s = 0; int n = 0;
                for (int i = (int) (t0 * sr); i < (int) (t1 * sr) && i < (int) L.size(); ++i, ++n) s += 0.5 * (L[(size_t) i] * L[(size_t) i] + R[(size_t) i] * R[(size_t) i]);
                return std::sqrt (s / std::max (1, n)) + 1e-9;
            };
            double d = 0, a = 0, lp = 0, lps = 0, side = 0, mid = 0;
            const double k = 1.0 - std::exp (-juce::MathConstants<double>::twoPi * 90.0 / sr);
            for (int i = (int) (0.05 * sr); i < (int) (0.9 * sr); ++i)
            {
                const double m = 0.5 * (L[(size_t) i] + R[(size_t) i]), sd = 0.5 * (L[(size_t) i] - R[(size_t) i]);
                const double pm = 0.5 * (L[(size_t) i - 1] + R[(size_t) i - 1]);
                d += (m - pm) * (m - pm); a += m * m;
                lp += (m - lp) * k; lps += lp * lp;
                side += sd * sd; mid += m * m;
            }
            std::vector<double> blocks;
            for (double t = 0.1; t < 0.9; t += 0.02) blocks.push_back (rms (t, t + 0.02));
            double bm = 0, bv = 0;
            for (auto x : blocks) bm += x;
            bm /= (double) blocks.size();
            for (auto x : blocks) bv += (x - bm) * (x - bm);
            const double start = rms (0.03, 0.2);
            // tone colour: spectral centre (log Hz) and flatness (pure sine = 0 .. noise = 1), 30 Hz - 8 kHz
            juce::dsp::FFT fft (14);
            std::vector<float> spec (2 * 16384, 0.0f);
            for (int i = 0; i < 16384 && (int) (0.08 * sr) + i < (int) L.size(); ++i)
            {
                const size_t k = (size_t) ((int) (0.08 * sr) + i);
                spec[(size_t) i] = 0.5f * (L[k] + R[k]) * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / 16384.0f));
            }
            fft.performFrequencyOnlyForwardTransform (spec.data());
            double cw = 0, cs = 0, cp = 0, lg = 0; int nb = 0; // centre weighted by magnitude: hears the harmonics, not just the fundamental
            for (int b = (int) (30.0 * 16384 / sr); b < (int) (8000.0 * 16384 / sr); ++b)
            {
                const double m = (double) spec[(size_t) b] + 1e-9, hz = b * sr / 16384.0;
                cw += m * std::log (hz); cs += m; lg += std::log (m * m); ++nb; cp += m * m;
            }
            const double centre = cw / (cs + 1e-18), flat = std::exp (lg / nb) / (cp / nb + 1e-18);
            feats.push_back ({ centre, std::pow (flat, 0.25), std::log (std::sqrt (d / (a + 1e-12)) + 1e-4), std::log (rms (0.6, 0.95) / start + 1e-3),
                               std::log (rms (1.05, 1.45) / start + 1e-3), std::sqrt (lps / (a + 1e-12)),
                               std::sqrt (bv / (double) blocks.size()) / (bm + 1e-9), std::sqrt (side / (mid + 1e-12)) });
        }
        std::array<double, 8> mean {}, sd {};
        for (auto& f : feats) for (int j = 0; j < 8; ++j) mean[(size_t) j] += f[(size_t) j] / (double) feats.size();
        for (auto& f : feats) for (int j = 0; j < 8; ++j) sd[(size_t) j] += std::pow (f[(size_t) j] - mean[(size_t) j], 2) / (double) feats.size();
        for (auto& x : sd) x = std::sqrt (x) + 1e-9;
        double nnSum = 0; int twins = 0;
        for (size_t i = 0; i < feats.size(); ++i)
        {
            double best = 1e9;
            for (size_t j = 0; j < feats.size(); ++j)
            {
                if (i == j) continue;
                double s = 0;
                static const double w[8] = { 1, 3, 1, 1, 1, 3, 3, 3 }; // fixed scale, so old and new preset sets compare
                for (int q = 0; q < 8; ++q) s += std::pow ((feats[i][(size_t) q] - feats[j][(size_t) q]) * w[q], 2);
                best = std::min (best, std::sqrt (s));
            }
            nnSum += best;
            if (best < 0.03) ++twins;
        }
        // spread: how much of the sound space the presets cover (product of the raw feature spreads)
        double spread = 1;
        for (auto x : sd) spread *= x;
        std::printf ("\nVARIETY  nearest-neighbour %.3f   spread %.3g   sound-alike twins %d\n", nnSum / (double) feats.size(), spread, twins);
        std::printf ("         spread per feature: centre %.2f  flat %.2f  bright %.2f  sustain %.2f  tail %.2f  sub %.2f  move %.2f  width %.2f\n", sd[0], sd[1], sd[2], sd[3], sd[4], sd[5], sd[6], sd[7]);
        // the 1.x bass block measured 0.467 nearest-neighbour and 0.0033 spread
        expect (nnSum / (double) feats.size() > 0.55 && spread > 0.005 && twins == 0, "bass presets sound different from each other",
                "nearest " + juce::String (nnSum / (double) feats.size(), 3) + "  spread " + juce::String (spread, 4) + "  twins " + juce::String (twins));
    }

    std::printf ("\n%s (%d failures)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
