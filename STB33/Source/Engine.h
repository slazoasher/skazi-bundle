#pragma once

// STB33 engine: the SKAZI acid voice (shared with TBON 303), a 64-step pattern sequencer in the
// accent / slide / note / octave / on grid style, and the post chain: OTT -> width -> delay -> reverb.
// Distortion runs inside the voice (its post drive stage).
#include "Params.h"
#include "../../TBON303/Source/dsp/AcidVoice.h"
#include "../../TBON303/Source/dsp/Effects.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <climits>
#include <vector>

namespace stb33
{
struct PatternBank
{
    std::array<std::array<std::atomic<uint16_t>, NumSteps>, NumPatterns> steps {};
    std::array<std::atomic<uint8_t>, NumPatterns> length {};
    PatternBank() { for (auto& l : length) l = 16; }

    Step get (int pat, int i) const { return Step::unpack (steps[(size_t) pat][(size_t) i].load (std::memory_order_relaxed)); }
    int len (int pat) const { return juce::jlimit (1, NumSteps, (int) length[(size_t) pat].load (std::memory_order_relaxed)); }
};

struct Transport
{
    double bpm = 120, ppq = -1; // ppq < 0: the host is not playing (or gives no position)
    bool playing = false;
};

inline float timeTaper (float knob, float lo, float hi) { return lo * std::pow (hi / lo, juce::jlimit (0.0f, 1.0f, knob)); }

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        voice.prepare (sr);
        ott.prepare (sr);
        burnDist.prepare (sr);
        delay.prepare (sr);
        reverb.setSampleRate (sr);
        haas.assign ((size_t) juce::jmax (1, (int) (0.013 * sr)), 0.0f);
        keys.reserve (128); // held notes never allocate on the audio thread
        reset();
    }

    void reset()
    {
        voice.reset();
        ott.reset();
        burnDist.reset();
        delay.reset();
        reverb.reset();
        std::fill (haas.begin(), haas.end(), 0.0f);
        haasPos = 0; sideLp = 0;
        stopSequence();
        running = false; keyRunning = false;
        keys.clear();
        midiHeld = false;
    }

    // UI / host requests, applied at the start of the next block
    void requestRun (bool on) { runRequest = on ? 1 : 0; }
    bool isRunning() const { return running; }
    int playingStep() const { return running || keyRunning ? shownStep : -1; }

    void process (float* L, float* R, int n, const juce::MidiBuffer& midi, const Transport& t,
                  const PatternBank& bank, const std::array<float, NUM_PARAMS>& v)
    {
        setKnobs (v, t.bpm);
        const int mode = (int) v[P_mode];
        const int pat = juce::jlimit (0, NumPatterns - 1, (int) v[P_pattern]);
        const bool locked = v[P_sync] > 0.5f && t.playing && t.ppq > -1.0e8;

        // transport edges: DAW play can start the pattern, DAW stop always stops it
        if (t.playing && ! hostWasPlaying && v[P_dawstart] > 0.5f && mode == ModePattern) startSequence();
        if (! t.playing && hostWasPlaying && running) { running = false; stopSequence(); }
        hostWasPlaying = t.playing;
        if (const int r = runRequest.exchange (-1); r >= 0)
        {
            if (r == 1 && mode != ModeSynth) startSequence();
            else { running = false; stopSequence(); }
        }
        if (mode == ModeSynth && running) { running = false; stopSequence(); }
        if (mode != ModeKey && keyRunning) { keyRunning = false; if (! running) stopSequence(); }
        if (mode != ModeKey) transpose = 0; // leaving MIDI NOTE mode drops the last note's transpose

        const double stepsPerSample = t.bpm / 60.0 * 4.0 / sr;
        // RUN / DAW play follow the bar; a MIDI note's pattern counts from the note's own start
        if (locked && running) pos = t.ppq * 4.0;
        else if (locked && keyRunning && keyOrigin > -1.0e8) pos = t.ppq * 4.0 - keyOrigin;

        auto it = midi.begin();
        for (int i = 0; i < n; ++i)
        {
            for (; it != midi.end() && (*it).samplePosition <= i; ++it)
                handleMidi ((*it).getMessage(), mode, locked ? t.ppq * 4.0 + i * stepsPerSample : -1.0e9);

            if (running || keyRunning)
            {
                sequence (bank, pat);
                pos += stepsPerSample;
            }

            float l, r;
            renderSample (l, r);
            L[i] = l; R[i] = r;
        }

        if (knobReverb > 0.001f)
        {
            juce::Reverb::Parameters rp;
            rp.roomSize = 0.82f; rp.damping = 0.45f; rp.width = 1.0f;
            rp.wetLevel = 0.55f * knobReverb; rp.dryLevel = 1.0f;
            reverb.setParameters (rp);
            reverb.processStereo (L, R, n);
        }
        for (int i = 0; i < n; ++i) { L[i] *= outGain; R[i] *= outGain; }
    }

private:
    void setKnobs (const std::array<float, NUM_PARAMS>& v, double bpm)
    {
        vp.wave = v[P_wave];
        vp.tuneSemis = (v[P_tune] - 0.5f) * 24.0f;
        vp.drift = 0.25f;
        vp.cutoffHz = timeTaper (v[P_cutoff], 40.0f, 8000.0f);
        vp.resonance = v[P_reso];
        vp.envMod = v[P_envmod];
        vp.decaySec = timeTaper (v[P_decay], 0.05f, 2.5f);
        vp.accent = v[P_accent];
        vp.slideSec = timeTaper (v[P_glide], 0.01f, 0.5f);
        vp.softAttackSec = v[P_attack] < 0.005f ? 0.003f : timeTaper (v[P_attack], 0.001f, 2.0f);
        vp.ampDecaySec = timeTaper (v[P_ampdecay], 0.05f, 5.0f);
        vp.ampSustain = v[P_sustain];
        vp.ampReleaseSec = v[P_release] < 0.005f ? 0.004f : timeTaper (v[P_release], 0.005f, 5.0f);
        vp.postType = s303::DistType::Overdrive;
        vp.postDrive = v[P_drive];
        // the drive stage adds level as it squares the wave; pull it back toward the clean level
        driveTrim = 1.0f / (1.0f + 1.6f * v[P_drive]);
        knobOtt = v[P_ott];
        knobWidth = v[P_width];
        knobDelay = v[P_delay];
        knobReverb = v[P_reverb];
        pglideSemis = (int) std::lround (v[P_pglide] * 12.0f);
        swing = v[P_swing] * 0.5;  // odd steps start up to half a step late
        gateFrac = 0.1 + 0.85 * v[P_gate];
        delaySec = 60.0 / juce::jmax (20.0, bpm) * 0.75; // dotted eighth
        root = (int) v[P_root];
        scale = (int) v[P_scale];
        burn = v[P_burnon] > 0.5f ? v[P_burn] : 0.0f;
        const float vol = v[P_volume];
        outGain = vol < 0.001f ? 0.0f : juce::Decibels::decibelsToGain (40.0f * vol - 30.0f);
    }

    void renderSample (float& l, float& r)
    {
        float x = voice.render (vp) * driveTrim;
        // BURN: super distortion blended in, then OTT pushed up with it (more OTT pumps the level down)
        const float w = std::min (1.0f, 2.0f * burn); // fully in by half way; above that only the grit grows
        if (w > 0.0001f)
            x += w * (burnDist.process (x, s303::DistType::SuperDist, 0.35f + 0.65f * burn) * kBurnLevel - x);
        if (const float o = std::max (knobOtt, 0.4f * w); o > 0.0001f) x = ott.process (x, o, 0.3f) * (1.0f - 0.4f * o);

        // width: the side signal is a 13 ms copy, high-passed so the bass stays mono
        const float delayed = haas[(size_t) haasPos];
        haas[(size_t) haasPos] = x;
        if (++haasPos >= (int) haas.size()) haasPos = 0;
        sideLp += (delayed - sideLp) * (float) (1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * 200.0 / sr));
        const float side = (delayed - sideLp) * 0.8f * knobWidth;
        l = x + side; r = x - side;

        if (knobDelay > 0.0001f)
        {
            float dl, dr;
            delay.process (l, r, delaySec, 0.45f, 3500.0f, 0.5f * knobDelay, dl, dr);
            l = dl; r = dr;
        }
    }

    // ---- sequencer ----
    double stepStart (long long k) const { return (double) k + ((k & 1) != 0 ? swing : 0.0); }

    void startSequence()
    {
        stopSequence();
        running = true;
        pos = 0;
    }

    void stopSequence()
    {
        if (seqNote) voice.noteOff();
        seqNote = false; slideOn = false;
        lastAbs = LLONG_MIN; shownStep = -1;
    }

    void sequence (const PatternBank& bank, int pat)
    {
        long long k = (long long) std::floor (pos);
        if ((k & 1) != 0 && pos - (double) k < swing) --k;
        if (k != lastAbs)
        {
            lastAbs = k;
            const int len = bank.len (pat);
            const int idx = (int) (((k % len) + len) % len);
            shownStep = idx;
            trigger (bank.get (pat, idx), k);
        }
        if (seqNote && ! slideOn && pos >= gateOff) { voice.noteOff(); seqNote = false; }
    }

    void trigger (const Step& s, long long k)
    {
        if (! s.on)
        {
            if (seqNote) voice.noteOff();
            seqNote = false; slideOn = false;
            return;
        }
        const int note = juce::jlimit (0, 127, 36 + transpose + snapToScale ((s.oct - 1) * 12 + s.note, root, scale));
        play (note, s.acc, seqNote && slideOn);
        seqNote = true;
        slideOn = s.sld;
        const double start = stepStart (k);
        gateOff = start + gateFrac * (stepStart (k + 1) - start);
    }

    // one note with the pitch glide scoop (from below) when it is not a slide
    void play (int note, bool acc, bool slide)
    {
        if (pglideSemis > 0 && ! slide)
        {
            voice.noteOn (juce::jmax (0, note - pglideSemis), acc, false);
            voice.noteOn (note, acc, true);
        }
        else voice.noteOn (note, acc, slide);
    }

    // hostStep: the DAW position (in steps) of this message, or < -1e8 when the DAW is not playing
    void handleMidi (const juce::MidiMessage& m, int mode, double hostStep)
    {
        if (m.isAllNotesOff() || m.isAllSoundOff()) { keys.clear(); if (midiHeld) voice.noteOff(); midiHeld = false; return; }
        if (! m.isNoteOnOrOff()) return;
        const int n = m.getNoteNumber();
        const bool on = m.isNoteOn();
        if (on) { keys.erase (std::remove (keys.begin(), keys.end(), n), keys.end()); keys.push_back (n); }
        else keys.erase (std::remove (keys.begin(), keys.end(), n), keys.end());

        if (mode == ModeKey)
        {
            // a held note runs the pattern from step 1, transposed from C3 (MIDI 60);
            // a note that overlaps the last one only changes the key (legato)
            if (! keys.empty())
            {
                transpose = keys.back() - 60;
                if (! keyRunning) { stopSequence(); keyRunning = true; pos = 0; keyOrigin = hostStep; }
            }
            else if (keyRunning) { keyRunning = false; stopSequence(); }
            return;
        }
        if (running) return; // the pattern owns the voice while it runs

        // SYNTH (and PATTERN while stopped): mono, last note wins, overlapping notes slide
        if (on)
        {
            play (n, m.getFloatVelocity() >= 0.8f, midiHeld);
            midiHeld = true;
        }
        else if (midiHeld)
        {
            if (keys.empty()) { voice.noteOff(); midiHeld = false; }
            else voice.noteOn (keys.back(), false, true);
        }
    }

    double sr = 48000;
    s303::AcidVoice voice;
    s303::VoiceParams vp;
    s303::OTT ott;
    s303::BBDDelay delay;
    juce::Reverb reverb;
    std::vector<float> haas;
    int haasPos = 0;
    float sideLp = 0;
    float knobOtt = 0, knobWidth = 0, knobDelay = 0, knobReverb = 0, driveTrim = 1, outGain = 1, burn = 0;
    s303::Distortion burnDist;
    static constexpr float kBurnLevel = 0.45f; // set by Stb33Test so BURN is louder but not a jump
    int root = 0, scale = 0;
    double delaySec = 0.3;

    std::atomic<int> runRequest { -1 };
    bool running = false, keyRunning = false, hostWasPlaying = false;
    double pos = 0, swing = 0, gateFrac = 0.55, gateOff = 0, keyOrigin = -1.0e9;
    long long lastAbs = LLONG_MIN;
    int shownStep = -1, transpose = 0, pglideSemis = 0;
    bool seqNote = false, slideOn = false;

    std::vector<int> keys; // held MIDI notes, oldest first
    bool midiHeld = false;
};
} // namespace stb33
