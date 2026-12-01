// Plays a bassline through the SUBICH engine: voice modes, glide, filters, and every preset.
#include "../Source/SynthEngine.h"
#include "../Source/Presets.h"
#include <array>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <cstdio>
#include <set>

using namespace subich;

namespace
{
    int failures = 0;
    void expect (bool ok, const juce::String& what, const juce::String& detail = {})
    {
        if (! ok) ++failures;
        std::printf ("%-48s %s  %s\n", what.toRawUTF8(), ok ? "OK  " : "FAIL", detail.toRawUTF8());
    }

    struct Result { float peak = 0; double rms = 0; bool finite = true; double dc = 0; };

    // notes: (startSample, lengthSamples, note)
    struct Note { int start, len, note; };

    Result play (const Settings& s, const std::vector<Note>& notes, int totalSamples, double sr = 48000.0, Engine* keep = nullptr)
    {
        Engine local;
        Engine& e = keep != nullptr ? *keep : local;
        e.prepare (sr);
        juce::AudioBuffer<float> buf (2, 256);
        Result r;
        double sum = 0, dcSum = 0;
        for (int pos = 0; pos < totalSamples; pos += 256)
        {
            juce::MidiBuffer midi;
            for (auto& n : notes)
            {
                if (n.start >= pos && n.start < pos + 256) midi.addEvent (juce::MidiMessage::noteOn (1, n.note, 0.9f), n.start - pos);
                const int off = n.start + n.len;
                if (off >= pos && off < pos + 256) midi.addEvent (juce::MidiMessage::noteOff (1, n.note), off - pos);
            }
            e.render (buf, midi, s, nullptr);
            for (int i = 0; i < 256; ++i)
            {
                const float v = buf.getSample (0, i);
                if (! std::isfinite (v)) r.finite = false;
                r.peak = std::max (r.peak, std::abs (v));
                sum += (double) v * v; dcSum += v;
            }
        }
        r.rms = std::sqrt (sum / totalSamples);
        r.dc = dcSum / totalSamples;
        return r;
    }

    // rolling 1/16 psy line at 145 bpm: off-beat bass notes
    std::vector<Note> bassline (double sr = 48000.0)
    {
        std::vector<Note> n;
        const int step = (int) (sr * 60.0 / 145.0 / 4.0);
        const int line[] = { 30, 30, 30, 42, 30, 30, 33, 30 };
        for (int i = 0; i < 32; ++i)
            if (i % 4 != 0) n.push_back ({ i * step, step * 3 / 4, line[i % 8] });
        return n;
    }
}

int main()
{
    const double sr = 48000.0;
    Settings s = Settings::fromValues ([] (const char* id) { return defaultValues().at (id); });

    auto r = play (s, bassline(), (int) (sr * 3.5));
    expect (r.finite && r.peak <= 1.0f && r.rms > 0.02, "default sound plays a bassline", "peak " + juce::String (r.peak, 2) + "  rms " + juce::String (r.rms, 3));
    expect (std::abs (r.dc) < 0.02, "no DC offset", juce::String (r.dc, 4));

    r = play (s, {}, (int) sr);
    expect (r.peak == 0.0f, "silent with no notes");

    // a held note is released: tail decays to silence
    {
        Engine e;
        r = play (s, { { 0, 4800, 33 } }, (int) (sr * 1.0), sr, &e);
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer none;
        e.render (buf, none, s, nullptr);
        expect (buf.getMagnitude (0, 0, 256) < 1.0e-3f, "note off releases to silence");
    }

    // every wave on both oscillators, every filter type
    for (int w = 0; w < NumWaves; ++w)
    {
        auto t = s; t.o1wave = w; t.o2wave = w; t.o2level = 0.5f; t.o1shape = 0.6f;
        r = play (t, bassline(), (int) sr * 2);
        expect (r.finite && r.peak <= 1.0f && r.rms > 0.01, juce::String ("osc wave ") + juce::String (w), "rms " + juce::String (r.rms, 3));
    }
    for (int f = 0; f <= Acid; ++f)
    {
        auto t = s; t.f1type = f; t.f1res = 0.95f; t.f1env = 1.0f; t.f2type = f; t.parallel = f % 2 == 1;
        r = play (t, bassline(), (int) sr * 2);
        expect (r.finite && r.peak <= 1.0f, juce::String ("filter type ") + juce::String (f) + " at max reso", "peak " + juce::String (r.peak, 2));
    }

    // sync, FM, sub, noise, LFOs to every target
    {
        auto t = s; t.o2sync = true; t.o2fm = true; t.o2level = 1.0f; t.noise = 1.0f; t.sublevel = 1.0f;
        t.l1depth = 1.0f; t.l2depth = 1.0f; t.l1shape = LSH; t.l2sync = false; t.l2hz = 20.0f;
        bool ok = true;
        for (int d1 = 0; d1 <= DReso1; ++d1)
        {
            t.l1dest = d1; t.l2dest = (d1 + 3) % 7;
            r = play (t, bassline(), (int) sr);
            ok = ok && r.finite && r.peak <= 1.0f && r.rms > 0.005;
        }
        expect (ok, "sync + FM + LFOs on every target");
    }

    // poly plays a chord louder than one note; mono plays one voice
    {
        auto t = s; t.mode = Poly; t.as = 1.0f; t.f1env = 0;
        const auto one = play (t, { { 0, 48000, 36 } }, 48000).rms;
        const auto three = play (t, { { 0, 48000, 36 }, { 0, 48000, 40 }, { 0, 48000, 43 } }, 48000).rms;
        t.mode = Mono;
        const auto mono3 = play (t, { { 0, 48000, 36 }, { 0, 48000, 40 }, { 0, 48000, 43 } }, 48000).rms;
        expect (three > one * 1.3 && mono3 < one * 1.3, "POLY stacks notes, MONO plays one",
                "one " + juce::String (one, 3) + "  poly3 " + juce::String (three, 3) + "  mono3 " + juce::String (mono3, 3));
    }

    // glide: pitch moves gradually between overlapping notes
    {
        auto t = s; t.mode = Legato; t.glideMs = 200.0f;
        Engine e;
        play (t, { { 0, 30000, 33 }, { 12000, 30000, 45 } }, 12000 + 2400, sr, &e);
        const float mid = e.uiFreq.load();
        const float a = (float) juce::MidiMessage::getMidiNoteInHertz (33), b = (float) juce::MidiMessage::getMidiNoteInHertz (45);
        expect (mid > a * 1.05f && mid < b * 0.95f, "LEGATO glide slides between notes", juce::String (mid, 1) + " Hz between " + juce::String (a, 1) + " and " + juce::String (b, 1));
    }

    // pitch wheel: full up bends by the BEND range (2 semitones)
    {
        Engine e; e.prepare (sr);
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 45, 0.9f), 0);
        midi.addEvent (juce::MidiMessage::pitchWheel (1, 16383), 0);
        e.render (buf, midi, s, nullptr);
        juce::MidiBuffer none;
        e.render (buf, none, s, nullptr);
        const float expected = (float) juce::MidiMessage::getMidiNoteInHertz (47);
        expect (std::abs (e.uiFreq.load() - expected) < expected * 0.01f && e.uiBend.load() > 0.99f, "PITCH wheel bends 2 semitones up",
                juce::String (e.uiFreq.load(), 1) + " Hz vs " + juce::String (expected, 1));
    }
    // mod wheel: brings LFO 1 in even with its DEPTH knob at 0
    {
        auto t = s; t.l1depth = 0.0f; t.l1dest = DVolume; t.l1shape = LSquare; t.l1sync = false; t.l1hz = 8.0f; t.as = 1.0f; t.f1env = 0;
        auto wobble = [&] (int cc)
        {
            Engine e; e.prepare (sr);
            juce::AudioBuffer<float> buf (2, 256);
            // peak level over 1/32-second windows (longer than one bass cycle), so only the LFO moves it
            float lo = 1e9f, hi = 0, win = 0;
            for (int b = 0; b < 600; ++b)
            {
                juce::MidiBuffer midi;
                if (b == 0) { midi.addEvent (juce::MidiMessage::noteOn (1, 40, 0.9f), 0); midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, cc), 0); }
                e.render (buf, midi, t, nullptr);
                win = std::max (win, buf.getMagnitude (0, 0, 256));
                if (b % 6 == 5) { if (b > 60) { lo = std::min (lo, win); hi = std::max (hi, win); } win = 0; }
            }
            return lo / hi;
        };
        const float still = wobble (0), moving = wobble (127);
        expect (still > 0.8f && moving < 0.3f, "MOD wheel fades LFO 1 in", "level dips to " + juce::String (moving, 2) + " (wheel down: " + juce::String (still, 2) + ")");
    }
    // panic: a held note goes silent at once
    {
        Engine e; e.prepare (sr);
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 40, 0.9f), 0);
        e.render (buf, midi, s, nullptr);
        e.panic();
        juce::MidiBuffer none;
        e.render (buf, none, s, nullptr);
        expect (buf.getMagnitude (0, 0, 256) == 0.0f, "PANIC silences held notes");
    }

    // ---- SUPER BASS (2.0) ----
    // renders one held note into a stereo buffer
    auto hold = [&] (const Settings& t, int note, int samples)
    {
        Engine e; e.prepare (sr);
        juce::AudioBuffer<float> all (2, samples), buf (2, 256);
        for (int pos = 0; pos < samples; pos += 256)
        {
            juce::MidiBuffer midi;
            if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.9f), 0);
            e.render (buf, midi, t, nullptr);
            for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, buf, c, 0, juce::jmin (256, samples - pos));
        }
        return all;
    };
    auto sane = [] (const juce::AudioBuffer<float>& b)
    {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
                if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 1.0f) return false;
        return true;
    };
    {
        auto t = s; t.uni = 7; t.uniDet = 0.6f; t.uniWidth = 1.0f; t.o2level = 0.6f; t.as = 1.0f;
        const auto b = hold (t, 33, 24000);
        double side = 0, mid = 0;
        for (int i = 0; i < 24000; ++i) { const float l = b.getSample (0, i), r = b.getSample (1, i); side += (l - r) * (l - r); mid += (l + r) * (l + r); }
        expect (sane (b) && side > mid * 0.05, "UNISON 7 voices spread into stereo", "side/mid " + juce::String (side / mid, 3));
        t.uniWidth = 0.0f;
        const auto m = hold (t, 33, 4800);
        expect (m.getMagnitude (0, 0, 4800) > 0.01f && std::abs (m.getRMSLevel (0, 0, 4800) - m.getRMSLevel (1, 0, 4800)) < 1.0e-6f, "UNISON with WIDTH 0 stays mono");
    }
    {
        auto t = s; t.pEnv = 24.0f; t.pDecay = 300.0f;
        Engine e; e.prepare (sr);
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 33, 0.9f), 0);
        e.render (buf, midi, t, nullptr);
        const float early = e.uiFreq.load();
        juce::MidiBuffer none;
        for (int b = 0; b < 200; ++b) e.render (buf, none, t, nullptr);
        const float late = e.uiFreq.load(), base = (float) juce::MidiMessage::getMidiNoteInHertz (33);
        expect (early > base * 2.5f && std::abs (late - base) < base * 0.02f, "PITCH ENV drops from +24 st to the note (808)",
                juce::String (early, 1) + " Hz -> " + juce::String (late, 1) + " Hz");
    }
    {
        // the band under the crossover keeps its level even with the dirtiest distortion on top
        auto lowRms = [&] (const Settings& t)
        {
            const auto b = hold (t, 36, 48000); // the sub alone, an octave under C2: 33 Hz
            double a = 0, c = 0, sum = 0;
            const double k = 1.0 - std::exp (-juce::MathConstants<double>::twoPi * 50.0 / sr);
            for (int i = 0; i < 48000; ++i) { a += (b.getSample (0, i) - a) * k; c += (a - c) * k; if (i > 9600) sum += c * c; }
            return std::sqrt (sum / 38400.0);
        };
        auto t = s; t.as = 1.0f; t.f1cut = 2000; t.f1env = 0; t.sublevel = 1.0f; t.drive = 0; t.o1level = 0; t.o2level = 0;
        const double clean = lowRms (t);
        t.split = true; t.xover = 120; t.dsOn = true; t.dsType = 4; t.dsAmt = 1.0f; t.ott = 1.0f; t.drive = 1.0f;
        const double split = lowRms (t);
        t.split = false;
        const double dirty = lowRms (t);
        expect (std::abs (juce::Decibels::gainToDecibels (split / clean)) < 1.5,
                "CLEAN SUB keeps the low end through max distortion",
                "clean " + juce::String (clean, 3) + "  split " + juce::String (split, 3) + "  no split " + juce::String (dirty, 3));
    }
    {
        bool ok = true;
        for (int type = 0; type < 8; ++type)
        {
            auto t = s; t.dsOn = true; t.dsType = type; t.dsAmt = 1.0f; t.fmOn = true; t.vowel = type / 7.0f; t.fmRes = 1.0f; t.ott = 1.0f;
            t.split = type % 2 == 0; t.uni = 1 + type % 7; t.l1dest = DDist; t.l1depth = 1.0f; t.l2dest = DVowel; t.l2depth = 1.0f; t.l2sync = true;
            ok = ok && sane (hold (t, 30 + type, 24000));
            const auto r2 = play (t, bassline(), (int) sr);
            ok = ok && r2.finite && r2.rms > 0.01;
        }
        expect (ok, "every DIST type + FORMANT + OTT + wobble stays clean");
    }
    {
        // PUMP at 1/4 and 120 bpm: deepest right after each beat, back up before the next
        auto t = s; t.as = 1.0f; t.f1env = 0; t.pump = 1.0f; t.pumpRate = 2; t.pumpRel = 0.4f;
        const auto b = hold (t, 40, 48000);
        const int beat = 24000;
        const float dip = b.getMagnitude (0, beat + 200, 1200), up = b.getMagnitude (0, beat + 17000, 1200);
        expect (dip < up * 0.2f, "PUMP ducks on the beat and comes back", "dip " + juce::String (dip, 3) + "  up " + juce::String (up, 3));
    }

    // presets
    const auto& list = presets();
    std::set<juce::String> names;
    std::set<std::map<juce::String, float>> values;
    std::map<juce::String, int> perCat;
    int bad = 0, missing = 0;
    const auto defs = defaultValues();
    for (auto& p : list)
    {
        names.insert (p.name);
        values.insert (p.values);
        perCat[p.category]++;
        for (auto& [id, val] : p.values) if (defs.count (id) == 0) ++missing;
        const auto ps = Settings::fromValues ([&p] (const char* id) { return p.values.at (id); });
        const auto rr = play (ps, bassline(), (int) (sr * 1.2));
        if (! (rr.finite && rr.peak <= 1.0f && rr.rms > 0.01))
        {
            if (++bad <= 5) std::printf ("  bad preset %s / %s  peak %.2f rms %.4f\n", p.category.toRawUTF8(), p.name.toRawUTF8(), rr.peak, rr.rms);
        }
    }
    std::printf ("\n%d presets:", (int) list.size());
    for (auto& [c, n] : perCat) std::printf (" %s %d,", c.toRawUTF8(), n);
    std::printf ("\n");
    expect (list.size() == 1200, "1200 presets");
    expect (names.size() == list.size(), "every preset name unique");
    expect (values.size() == list.size(), "every preset's settings different");
    expect (missing == 0, "presets only use real parameters");
    expect (bad == 0, "every preset plays the bassline cleanly", juce::String (bad) + " bad");

    juce::Random rnd (5);
    int badRandom = 0;
    for (int i = 0; i < 100; ++i)
    {
        const auto p = randomPreset (rnd);
        const auto rr = play (Settings::fromValues ([&p] (const char* id) { return p.values.at (id); }), bassline(), (int) sr);
        if (! (rr.finite && rr.peak <= 1.0f && rr.rms > 0.01)) ++badRandom;
    }
    expect (badRandom == 0, "100 RANDOM rolls play cleanly", juce::String (badRandom) + " bad");

    // ---- VARIETY: how different the presets sound from each other ----
    // Six features per preset from one held bass note (C2, 1 s, then 0.5 s of tail):
    // brightness, sustain, tail, sub weight, movement, stereo width. Each is scaled by its spread over
    // all presets; a preset's distance to its closest neighbour says how much it stands apart.
    {
        const auto& all = presets();
        std::vector<std::array<double, 8>> feats;
        for (auto& p : all)
        {
            const auto ps = Settings::fromValues ([&p] (const char* id) { return p.values.at (id); });
            Engine e; e.prepare (sr);
            const int total = (int) (sr * 1.5), off = (int) sr;
            juce::AudioBuffer<float> buf (2, 256);
            std::vector<float> L, R;
            for (int pos = 0; pos < total; pos += 256)
            {
                juce::MidiBuffer midi;
                if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 36, 0.9f), 0);
                if (off >= pos && off < pos + 256) midi.addEvent (juce::MidiMessage::noteOff (1, 36), off - pos);
                e.render (buf, midi, ps, nullptr);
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
        // the 1.x presets measured 0.254 nearest-neighbour and 3e-5 spread: the 2.0 set must stay far richer
        expect (nnSum / (double) feats.size() > 0.35 && spread > 0.002 && twins <= 3, "presets sound different from each other",
                "nearest " + juce::String (nnSum / (double) feats.size(), 3) + "  spread " + juce::String (spread, 3) + "  twins " + juce::String (twins));
    }

    std::printf ("\n%s (%d failures)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
