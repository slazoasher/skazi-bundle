"""Generate STB33/Source/Presets.h: 30 sounds and 30 sequences (pattern slots A1..D6).
Run from the STB33 folder:  py -3 tools/make_presets.py"""
import random

# name, cutoff, res, env, decay, accent, wave, attack, amp decay, sustain, release, drive, ott, reverb, width
SOUNDS = [
    ("Classic Squelch",   .38, .82, .62, .45, .65, 0, 0, .5, 1, 0, 0, 0, 0, 0),
    ("Deep Sub Acid",     .18, .45, .30, .35, .40, 0, 0, .5, 1, 0, 0, .15, 0, 0),
    ("Screaming Lead",    .55, .95, .80, .55, .85, 0, 0, .5, 1, .1, .45, .35, .15, .3),
    ("Rubber Bass",       .25, .70, .55, .25, .55, 1, 0, .5, 1, 0, .1, .2, 0, 0),
    ("Square Bleep",      .60, .60, .35, .15, .30, 1, 0, .35, .6, .15, 0, 0, .25, .4),
    ("Dark Pluck",        .22, .65, .70, .18, .50, 0, 0, .25, .3, .1, 0, .2, .1, .2),
    ("Wide Wobble",       .35, .85, .75, .65, .70, 0, 0, .5, 1, .1, .15, .3, .2, .9),
    ("Distorted Acid",    .42, .88, .70, .50, .75, 0, 0, .5, 1, 0, .75, .3, 0, .2),
    ("OTT Fizz",          .48, .78, .60, .40, .60, 0, 0, .5, 1, 0, .2, .9, 0, .3),
    ("Cathedral Acid",    .40, .80, .55, .55, .60, 0, 0, .5, 1, .35, .1, .2, .85, .6),
    ("Slow Swell",        .30, .75, .45, .70, .40, 0, .65, .6, .9, .5, 0, .2, .5, .7),
    ("Goa Squeak",        .62, .90, .85, .30, .80, 0, 0, .5, 1, 0, .3, .4, .2, .4),
    ("Psy Kick Bass",     .20, .35, .40, .12, .45, 0, 0, .2, .0, .05, .25, .3, 0, 0),
    ("Gritty Square",     .33, .72, .58, .40, .65, 1, 0, .5, 1, 0, .6, .25, 0, .2),
    ("Liquid Acid",       .45, .70, .50, .60, .50, 0, .1, .6, .85, .25, 0, .15, .35, .5),
    ("Rave Stab",         .58, .55, .65, .20, .85, 1, 0, .3, .2, .2, .35, .5, .4, .6),
    ("Mellow Sub",        .15, .25, .20, .45, .30, 0, .05, .5, 1, .1, 0, .1, 0, 0),
    ("Acid Whistle",      .70, 1.0, .40, .45, .55, 0, 0, .5, 1, .1, .1, .2, .3, .3),
    ("Hard Techno",       .36, .80, .72, .30, .90, 0, 0, .4, .7, 0, .85, .6, .1, .3),
    ("Thunder Bass",      .28, .78, .80, .35, .95, 0, 0, .5, 1, 0, .65, .7, .15, .5),
    ("Glass Square",      .66, .50, .30, .30, .40, 1, 0, .4, .5, .3, 0, .2, .55, .8),
    ("Smooth Glide",      .34, .60, .45, .75, .45, 0, 0, .6, 1, .2, 0, .1, .2, .3),
    ("Night Drive",       .26, .84, .66, .50, .60, 0, 0, .5, 1, .1, .4, .4, .3, .5),
    ("Laser Zap",         .75, .92, .95, .10, .80, 0, 0, .15, .0, .1, .2, .3, .2, .4),
    ("Soft Pad Acid",     .32, .68, .35, .80, .35, 0, .8, .7, .9, .7, 0, .25, .7, .9),
    ("Fat Saw",           .40, .55, .50, .45, .60, 0, 0, .5, 1, 0, .3, .5, 0, .4),
    ("Hollow Tube",       .50, .85, .30, .55, .40, 1, 0, .5, 1, .15, .15, .2, .25, .3),
    ("Dub Acid",          .30, .76, .48, .60, .55, 0, 0, .5, 1, .4, .1, .2, .75, .6),
    ("Crunch Pluck",      .44, .74, .82, .14, .75, 0, 0, .2, .1, .1, .7, .4, .1, .3),
    ("SKAZI Rock Acid",   .46, .90, .78, .48, .88, 0, 0, .5, 1, .05, .55, .55, .2, .6),
]
GLIDES = {"Laser Zap": (.6, .5), "Psy Kick Bass": (.5, .2), "Smooth Glide": (.85, 0), "Goa Squeak": (.55, .1),
          "Thunder Bass": (.55, .15), "Liquid Acid": (.75, 0), "Slow Swell": (.8, .05), "Rave Stab": (.45, .12)}
DELAYS = {"Dub Acid": .45, "Cathedral Acid": .25, "Glass Square": .3, "Square Bleep": .25, "Liquid Acid": .2, "Soft Pad Acid": .3}
# per-sound level (volume knob), measured by Stb33Test so every sound plays at about the same loudness
VOLUMES = {'Classic Squelch': 0.729, 'Deep Sub Acid': 0.814, 'Screaming Lead': 0.644, 'Rubber Bass': 0.999, 'Square Bleep': 0.531, 'Dark Pluck': 0.709, 'Wide Wobble': 0.814, 'Distorted Acid': 0.674, 'OTT Fizz': 0.878, 'Cathedral Acid': 0.542, 'Slow Swell': 0.584, 'Goa Squeak': 0.658, 'Psy Kick Bass': 1.0, 'Gritty Square': 0.706, 'Liquid Acid': 0.536, 'Rave Stab': 0.56, 'Mellow Sub': 0.814, 'Acid Whistle': 0.586, 'Hard Techno': 0.677, 'Thunder Bass': 0.825, 'Glass Square': 0.499, 'Smooth Glide': 0.584, 'Night Drive': 0.609, 'Laser Zap': 0.733, 'Soft Pad Acid': 0.559, 'Fat Saw': 0.83, 'Hollow Tube': 0.777, 'Dub Acid': 0.54, 'Crunch Pluck': 0.707, 'SKAZI Rock Acid': 0.599}
KEYS = ["cutoff", "reso", "envmod", "decay", "accent", "wave", "attack", "ampdecay", "sustain", "release",
        "drive", "ott", "reverb", "width", "glide", "pglide", "delay", "volume"]

SCALES = {"minor": [0, 2, 3, 5, 7, 8, 10, 12], "phrygian": [0, 1, 3, 5, 7, 8, 10, 12],
          "dorian": [0, 2, 3, 5, 7, 9, 10, 12], "penta": [0, 3, 5, 7, 10, 12]}
R = {  # 16-step rhythms: R = root note, n = any note, t = tie (slide into the same note), r = rest
    "gallop":  "rRnRrRnRrRnRrRnR",
    "roller":  "rRRRrRRRrRRRrRRR",
    "acid":    "nnrnnntnnrnnntnn",
    "offbeat": "rrnrrrnrrrnrrrnr",
    "busy":    "nnnnnnnnnnnnnnnn",
    "broken":  "nrnnrnrnnrnnrntn",
    "stab":    "nrrnrrnrrnrrnrnr",
    "tied":    "nttnntnnnttnntnn",
}
SEQS = [  # name, rhythm, style extras
    ("Acid Tracks", "acid", {}), ("Psy Gallop", "gallop", {"scale": "phrygian", "root": .7}),
    ("Goa Roller", "roller", {"scale": "phrygian", "root": .8, "acc": .1}), ("Offbeat Rubber", "offbeat", {"root": .6}),
    ("Endless Squelch", "busy", {"slide": .35}), ("Broken Robot", "broken", {"scale": "dorian"}),
    ("Rave Stabs", "stab", {"oct": [0, 4, 4]}), ("Slide City", "tied", {"slide": .5}),
    ("Thunder Run", "busy", {"scale": "phrygian", "acc": .35}), ("Hard Techno Loop", "acid", {"acc": .4}),
    ("Night Driver", "roller", {"root": .5}), ("Penta Bleeps", "broken", {"scale": "penta", "oct": [0, 3, 4]}),
    ("Deep Dub", "stab", {"slide": .3}), ("Screamer Riff", "acid", {"oct": [0, 3, 5], "slide": .3}),
    ("Liquid Lines", "tied", {"scale": "dorian"}), ("Laser Show", "busy", {"oct": [0, 2, 6]}),
    ("OTT Pressure", "gallop", {"root": .5}), ("Wide Wobbler", "tied", {"slide": .45}),
    ("Crunch Groove", "broken", {"acc": .3}), ("Sub Pressure", "offbeat", {"oct": [4, 2, 0], "root": .8}),
    ("Phrygian Storm", "busy", {"scale": "phrygian", "slide": .25}), ("Square Funk", "broken", {"scale": "dorian", "acc": .3}),
    ("Cathedral Acid", "acid", {"slide": .3}), ("Fat Saw Roll", "roller", {"scale": "minor", "root": .6}),
    ("Hollow Steps", "stab", {"scale": "penta"}), ("Psy Morning", "gallop", {"scale": "dorian", "root": .6}),
    ("Zapper", "offbeat", {"oct": [0, 2, 5]}), ("Glass Arp", "busy", {"scale": "penta", "oct": [0, 3, 5], "slide": .1}),
    ("Mellow Walk", "tied", {"scale": "dorian", "slide": .3}), ("SKAZI Rock Acid", "acid", {"scale": "phrygian", "acc": .35, "slide": .3}),
]
assert len(SOUNDS) == 30 and len(SEQS) == 30

def pack(note, octv, acc, sld, on):
    return note | octv << 4 | acc << 6 | sld << 7 | on << 8

def make_sequence(rng, style):
    scale = SCALES[style.get("scale", "minor")]
    steps = []
    for i, kind in enumerate(style["rhythm"]):
        if kind == "r":
            steps.append([0, 1, 0, 0, 0])
        elif kind == "t":
            if steps and steps[-1][4]:
                steps[-1][3] = 1                       # slide from the previous note...
                steps.append([*steps[-1][:3], 0, 1])   # ...into the same pitch: one long held note
            else:
                steps.append([0, 1, 0, 0, 0])
        else:
            root = kind == "R" or rng.random() < style.get("root", .4)
            pitch = 0 if root else rng.choice(scale)
            octv = rng.choices([0, 1, 2], style.get("oct", [1, 6, 2]))[0]
            if pitch == 12:
                pitch, octv = 0, min(2, octv + 1)
            acc = int(i % 4 == 0 and rng.random() < .6 or rng.random() < style.get("acc", .2))
            sld = int(rng.random() < style.get("slide", .2))
            steps.append([pitch, octv, acc, sld, 1])
    assert len(steps) == 16
    return [pack(*s) for s in steps]

# CLASSIC ACID library: original lines written in the style of each acid era (not copies of records).
# 16 tokens: "." rest, else NOTE [' = octave up | , = octave down] [> accent] [~ slide into the next step]
CLASSICS = [
    ("Chicago Jack '87",    "C> . C' . C . D# C~ C . G, . C> C' . A#,"),
    ("Warehouse Squelch",   "C . C~ C> . C D#~ F . C . C' C~ A#, C> ."),
    ("UK Bounce '88",       "C> C' . C . C' C . C> C' . G . A# C' ."),
    ("Second Summer",       "C . D# . F . G~ G# . G . F D#~ D . C~"),
    ("Detroit Acid",        "C> . . C D# . . F . F#~ G . . A#, C' ."),
    ("Hamburg Roll",        "C C C' C C> C C' C~ D# C C' C C> C G, A#,"),
    ("Rolling Trance '93",  "C C' C D# C C' C F C C' C G C> C' A# G"),
    ("Goa Sunrise",         "C C' G C' C D# C' G C C' G# C' C G C' D#'"),
    ("Psy Gallop Classic",  ". C C C . C C D# . C C C . C C# C"),
    ("London Acid Techno",  "C> C C~ C' C C> D#~ C C C' C> C~ C# C C' C>"),
    ("Acid Breaks",         "C> . . C . . C~ D# . F . . G~ A# . C'"),
    ("Minimal Acid",        "C . . . C> . . . . . C~ C' . . . ."),
    ("Slow Build '96",      "C> C . C C . C C C> C . C D#~ C . C"),
    ("Hypnotic One Note",   "C C> C C C C~ C C> C C C C C> C~ C C"),
    ("Octave Jumper",       "C, C' C, C' C,> C' C, C'~ C, C' C, C'> C, C' C,~ C"),
    ("Phrygian Menace",     "C> . C# C . C C#~ C . G, . C> C# . F, ."),
    ("Miami Electro Acid",  "C> . . C . . D#> . . C . . G~ A# . ."),
    ("Rave Siren",          "C~ C' C~ C' C~ C' G~ G' C~ C' C~ C' A#~ A#' G~ G'"),
    ("Dub Acid",            "C> . . . . . D#~ C . . . . G, . . ."),
    ("Industrial Acid",     "C> C> . C> C . C#> C . C> C> . C C#~ D ."),
    ("Melodic Acid",        "C . D# G A# . G D#~ F . G# . G F D# D"),
    ("Acid Trance Arp",     "C D# G C' C D# G C' C D# G# C' C D# A# D'"),
    ("Slow Jam Acid",       "C> . . C~ D# . . . G, . . A#,~ C . . ."),
    ("Peak Time Acid",      "C> C C' C C> D# C C' C> C F C' C> G C' A#"),
]
NOTE = {n: i for i, n in enumerate(["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"])}

def parse_line(line):
    steps = []
    for tok in line.split():
        if tok == ".":
            steps.append(pack(0, 1, 0, 0, 0)); continue
        name = tok[:2] if len(tok) > 1 and tok[1] == "#" else tok[:1]
        rest = tok[len(name):]
        octv = 2 if "'" in rest else 0 if "," in rest else 1
        steps.append(pack(NOTE[name], octv, int(">" in rest), int("~" in rest), 1))
    assert len(steps) == 16, line
    return steps

rng = random.Random(33)
out = ["#pragma once", "// Generated by tools/make_presets.py: do not edit by hand.", "#include <array>", "",
       "namespace stb33", "{", "struct SoundPreset { const char* name; float v[%d]; };" % len(KEYS),
       "inline const char* soundKeys[%d] { %s };" % (len(KEYS), ", ".join('"%s"' % k for k in KEYS)),
       "inline const SoundPreset soundPresets[] {"]
for t in SOUNDS:
    name = t[0]
    cut, res, env, dec, acc, wave, a, d, su, r, dr, ott, rev, w = t[1:]
    gl, pg = GLIDES.get(name, (.35, 0))
    vals = [cut, res, env, dec, acc, wave, a, d, su, r, dr, ott, rev, w, gl, pg, DELAYS.get(name, 0), VOLUMES[name]]
    out.append('    { "%s", { %s } },' % (name, ", ".join("%.3ff" % x for x in vals)))
out += ["};", "", "struct SeqPreset { const char* name; int steps[16]; };", "inline const SeqPreset seqPresets[] {"]
for name, rhythm, extra in SEQS:
    out.append('    { "%s", { %s } },' % (name, ", ".join(str(x) for x in make_sequence(rng, {"rhythm": R[rhythm], **extra}))))
out += ["};", "", "// CLASSIC ACID library (load into any slot from the panel's SEQ LIBRARY)", "inline const SeqPreset classicSeqs[] {"]
for name, line in CLASSICS:
    out.append('    { "%s", { %s } },' % (name, ", ".join(str(x) for x in parse_line(line))))
out += ["};", "} // namespace stb33", ""]
open("Source/Presets.h", "w", newline="\n").write("\n".join(out))
print("wrote Source/Presets.h:", len(SOUNDS), "sounds,", len(SEQS), "sequences,", len(CLASSICS), "classics")
