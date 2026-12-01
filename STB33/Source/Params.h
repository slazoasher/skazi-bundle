#pragma once

// STB33 parameters. IDs are permanent (saved in projects): add new ones at the end, never rename.
#include <array>

namespace stb33
{
enum ParamIndex
{
    P_volume, P_tune, P_wave, P_cutoff, P_reso, P_envmod, P_decay, P_accent,
    P_attack, P_ampdecay, P_sustain, P_release, P_glide, P_pglide,
    P_drive, P_ott, P_delay, P_reverb, P_width,
    P_mode, P_swing, P_gate, P_pattern, P_bpm, P_sync, P_dawstart,
    P_root, P_scale, P_burnon, P_burn,
    NUM_PARAMS
};

enum Mode { ModePattern, ModeKey, ModeSynth };

struct ParamDef
{
    const char* id;
    const char* name;
    float min, max, def;
    int steps; // 0 = continuous, otherwise a stepped (int/choice) parameter with this many values
};

// Knobs are 0..1 on screen; the engine maps them to real units (see Engine.h).
inline const std::array<ParamDef, NUM_PARAMS> paramDefs { {
    { "volume",   "Volume",          0, 1, 0.75f, 0 },
    { "tune",     "Tune",            0, 1, 0.5f,  0 },
    { "wave",     "Wave",            0, 1, 0.0f,  0 },
    { "cutoff",   "Cutoff",          0, 1, 0.38f, 0 },
    { "reso",     "Resonance",       0, 1, 0.75f, 0 },
    { "envmod",   "Env Mod",         0, 1, 0.6f,  0 },
    { "decay",    "Decay",           0, 1, 0.45f, 0 },
    { "accent",   "Accent",          0, 1, 0.65f, 0 },
    { "attack",   "Attack",          0, 1, 0.0f,  0 },
    { "ampdecay", "Amp Decay",       0, 1, 0.5f,  0 },
    { "sustain",  "Sustain",         0, 1, 1.0f,  0 },
    { "release",  "Release",         0, 1, 0.0f,  0 },
    { "glide",    "Glide",           0, 1, 0.35f, 0 },
    { "pglide",   "Pitch Glide",     0, 1, 0.0f,  0 },
    { "drive",    "Distortion",      0, 1, 0.0f,  0 },
    { "ott",      "OTT",             0, 1, 0.0f,  0 },
    { "delay",    "Delay",           0, 1, 0.0f,  0 },
    { "reverb",   "Reverb",          0, 1, 0.0f,  0 },
    { "width",    "Width",           0, 1, 0.0f,  0 },
    { "mode",     "Mode",            0, 2, 0,     3 },  // PATTERN, KEY, SYNTH
    { "swing",    "Swing",           0, 1, 0.0f,  0 },
    { "gate",     "Gate",            0, 1, 0.55f, 0 },
    { "pattern",  "Pattern",         0, 31, 0,    32 }, // A1..D8
    { "bpm",      "Tempo",           40, 240, 130, 201 },
    { "sync",     "DAW Tempo",       0, 1, 1,     2 },
    { "dawstart", "DAW Play Starts", 0, 1, 1,     2 },
    { "root",     "Root",            0, 11, 0,    12 }, // C..B
    { "scale",    "Scale",           0, 6, 0,     7 },  // see scaleMasks
    { "burnon",   "Burn",            0, 1, 0,     2 },
    { "burn",     "Burn Amount",     0, 1, 0.6f,  0 },
} };

constexpr int NumSteps = 64, NumPatterns = 32;

// Scale lock: bit n set = n semitones above the root is in the scale. OFF lets every note through.
constexpr int NumScales = 7;
inline const char* const scaleNames[NumScales] { "OFF", "MINOR", "MAJOR", "PHRYGIAN", "HARMONIC", "DORIAN", "PENTA" };
constexpr int scaleMasks[NumScales] {
    0xFFF,
    1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10, // natural minor
    1 << 0 | 1 << 2 | 1 << 4 | 1 << 5 | 1 << 7 | 1 << 9 | 1 << 11, // major
    1 << 0 | 1 << 1 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10, // phrygian
    1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 11, // harmonic minor
    1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 9 | 1 << 10, // dorian
    1 << 0 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 10,                   // minor pentatonic
};

// Moves a semitone value (any octave) to the nearest note of the scale; a tie goes down.
// web/index.html has the same table and rule, keep them in step.
inline int snapToScale (int semis, int root, int scale)
{
    const int mask = scaleMasks[scale < 0 || scale >= NumScales ? 0 : scale];
    const auto in = [&] (int s) { return (mask >> ((((s - root) % 12) + 12) % 12) & 1) != 0; };
    for (int d = 0; d < 12; ++d)
    {
        if (in (semis - d)) return semis - d;
        if (in (semis + d)) return semis + d;
    }
    return semis;
}

// One step packed in 16 bits: note 0..11 | octave 0..2 (-1, 0, +1) << 4 | accent << 6 | slide << 7 | on << 8
struct Step
{
    int note = 0, oct = 1;
    bool acc = false, sld = false, on = false;
    static Step unpack (int v) { return { v & 15, (v >> 4) & 3, (v >> 6 & 1) != 0, (v >> 7 & 1) != 0, (v >> 8 & 1) != 0 }; }
    int pack() const { return (note % 12) | (oct < 0 ? 0 : oct > 2 ? 2 : oct) << 4 | (int) acc << 6 | (int) sld << 7 | (int) on << 8; }
};
} // namespace stb33
