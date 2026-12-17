#include "Presets.h"
#include "Params.h"

namespace subich
{
namespace
{
    using Values = std::map<juce::String, float>;

    // Note lengths (index into the LFO rate list): 0 1/1, 1 1/2, 2 1/4, 3 1/8, 4 1/16, 5 1/32, 6 1/2T, 7 1/4T,
    // 8 1/8T, 9 1/16T, 10 1/2D, 11 1/4D, 12 1/8D, 13 1/16D, 14 2/1, 15 4/1
    struct Gen
    {
        juce::Random& r;
        Values& v;
        float rr (float lo, float hi) { return std::round ((lo + r.nextFloat() * (hi - lo)) * 10.0f) / 10.0f; }
        int pick (std::initializer_list<int> l) { return *(l.begin() + r.nextInt ((int) l.size())); }
        int ri (int lo, int hi) { return lo + r.nextInt (hi - lo + 1); }
        bool chance (float p) { return r.nextFloat() < p; }
        void set (const char* id, float x) { v[id] = x; }

        void amp (float a0, float a1, float d0, float d1, float s0, float s1, float r0, float r1)
        { set ("aa", rr (a0, a1)); set ("ad", rr (d0, d1)); set ("as", rr (s0, s1)); set ("ar", rr (r0, r1)); }
        void fenv (float a0, float a1, float d0, float d1, float s0, float s1, float r0, float r1)
        { set ("fa", rr (a0, a1)); set ("fd", rr (d0, d1)); set ("fs", rr (s0, s1)); set ("fr", rr (r0, r1)); }
        void f1 (int type, float c0, float c1, float res0, float res1, float e0, float e1, float dr0 = 0, float dr1 = 30)
        { set ("f1type", (float) type); set ("f1cut", rr (c0, c1)); set ("f1res", rr (res0, res1)); set ("f1env", rr (e0, e1)); set ("f1drive", rr (dr0, dr1)); set ("f1key", rr (30, 70)); }
        void osc1 (int wave, int oct, float shape0 = 0, float shape1 = 30, float lvl = 80)
        { set ("o1wave", (float) wave); set ("o1oct", (float) oct); set ("o1shape", rr (shape0, shape1)); set ("o1level", lvl); }
        void osc2 (int wave, int oct, float det0, float det1, float lvl0, float lvl1, int semi = 0)
        { set ("o2wave", (float) wave); set ("o2oct", (float) oct); set ("o2semi", (float) semi); set ("o2detune", rr (det0, det1)); set ("o2level", rr (lvl0, lvl1)); set ("o2shape", rr (0, 60)); }
        void sub (float l0, float l1) { set ("sublevel", rr (l0, l1)); set ("subwave", chance (0.8f) ? 0.0f : 1.0f); }
        void lfo (int n, int shape, int rate, float d0, float d1, int dest, bool sync = true, float hz = 1.0f)
        {
            const juce::String p = "l" + juce::String (n);
            v[p + "shape"] = (float) shape; v[p + "sync"] = sync ? 1.0f : 0.0f; v[p + "rate"] = (float) rate;
            v[p + "hz"] = hz; v[p + "depth"] = rr (d0, d1); v[p + "dest"] = (float) dest;
        }
        void hp (float c0 = 28, float c1 = 45) { set ("f2type", HP12); set ("f2cut", rr (c0, c1)); set ("f2res", rr (5, 25)); }
    };

    // Every preset = a bass TYPE (its folder: the oscillators and what makes it that sound)
    // + a SHAPE (how it moves in time) + a TONE (dark to bright). Inside a folder each next preset
    // changes both the shape and the tone, so no two neighbours feel alike.
    enum Shape { Pluck, Punch, Hold, LongTail, Swell, NumShapes };

    void shape (Gen& g, int s)
    {
        switch (s)
        {
            case Pluck:    g.amp (0, 1, 70, 200, 0, 0, 15, 50);        g.fenv (0, 1, 30, 120, 0, 5, 20, 50); break;
            case Punch:    g.amp (0, 2, 180, 420, 20, 55, 30, 90);     g.fenv (0, 2, 60, 220, 5, 25, 30, 90); break;
            case Hold:     g.amp (0, 3, 300, 900, 85, 100, 50, 140);   g.fenv (0, 3, 150, 500, 25, 60, 60, 160); break;
            case LongTail: g.amp (0, 2, 900, 2600, 25, 60, 700, 1800); g.fenv (0, 2, 400, 1600, 10, 40, 500, 1500); break;
            default:       g.amp (40, 280, 600, 1500, 85, 100, 300, 900); g.fenv (60, 500, 600, 1800, 40, 80, 300, 900); break; // SWELL
        }
    }

    // tone 0..4: where the filter sits and how hard it opens
    void tone (Gen& g, int t, int filterType)
    {
        static const float lo[5] = { 70, 140, 300, 700, 1800 }, hi[5] = { 130, 280, 650, 1500, 5000 };
        g.f1 (filterType, lo[t], hi[t], 5 + t * 6.0f, 15 + t * 10.0f, 20 + t * 8.0f, 45 + t * 12.0f, 0, 15 + t * 8.0f);
    }

    struct Type { const char* name; int filter; std::function<void (Gen&)> build; };

    const std::vector<Type>& types()
    {
        static const std::vector<Type> t = {
            { "SINE SUB", LP24, [] (Gen& g)
              { g.osc1 (Sine, -1, 0, 25, 90); g.set ("o2level", 0); g.set ("sublevel", g.rr (0, 25)); g.set ("drive", g.rr (0, 20)); g.set ("f1env", g.rr (0, 25)); } },
            { "808", LP24, [] (Gen& g)
              { g.osc1 (Sine, -1, 0, 35, 90); g.set ("o2level", 0); g.set ("sublevel", g.rr (0, 30));
                g.set ("penv", g.rr (7, 36)); g.set ("pdec", g.rr (20, 160)); g.set ("drive", g.rr (20, 75));
                if (g.chance (0.5f)) { g.set ("dson", 1); g.set ("dstype", (float) g.pick ({ 0, 1, 2, 3 })); g.set ("dsamt", g.rr (15, 55)); }
                g.set ("glide", g.rr (0, 140)); } },
            { "TRIANGLE", LP12, [] (Gen& g)
              { g.osc1 (Tri, -1, 0, 70); g.osc2 (Sine, 0, -4, 4, 0, 30); g.sub (30, 60); g.set ("drive", g.rr (5, 35)); } },
            { "SQUARE", LP24, [] (Gen& g)
              { g.osc1 (Square, -1, 0, 25); g.osc2 (Square, -1, -9, 9, 0, 40); g.sub (30, 60); g.set ("drive", g.rr (10, 40)); } },
            { "PULSE", LP12, [] (Gen& g)
              { g.osc1 (Pulse, -1, 0, 80); g.osc2 (Pulse, 0, -6, 6, 0, 35); g.sub (35, 65); g.set ("f1res", g.rr (35, 70)); g.set ("drive", g.rr (15, 45)); } },
            { "SAW", LP24, [] (Gen& g)
              { g.osc1 (Saw, -1, 0, 30); g.osc2 (Saw, -1, -12, 12, 20, 55); g.sub (30, 55); g.set ("drive", g.rr (15, 45)); } },
            { "ROLLING PSY", LP24, [] (Gen& g)
              { g.osc1 (g.pick ({ Saw, Square, Pulse }), -1, 0, 40); g.set ("o2level", 0); g.sub (25, 50);
                g.set ("f1env", g.rr (60, 95)); g.set ("f1key", g.rr (40, 80)); g.set ("mode", Mono); g.set ("drive", g.rr (25, 55)); g.hp (30, 45);
                if (g.chance (0.5f)) { g.set ("split", 1); g.set ("xover", g.rr (90, 130)); } } },
            { "ACID", Acid, [] (Gen& g)
              { g.osc1 (g.pick ({ Saw, Square }), -1, 0, 30); g.set ("o2level", 0); g.sub (10, 35);
                g.set ("f1res", g.rr (60, 92)); g.set ("f1env", g.rr (55, 100)); g.set ("mode", Legato); g.set ("glide", g.rr (30, 110));
                g.set ("drive", g.rr (30, 70)); g.set ("velo", g.rr (50, 90)); } },
            { "REESE", LP24, [] (Gen& g)
              { g.osc1 (Saw, -1, 0, 20); g.osc2 (Saw, -1, -25, 25, 40, 70); g.sub (35, 65);
                g.set ("uni", (float) g.pick ({ 3, 5, 7 })); g.set ("unidet", g.rr (30, 80)); g.set ("uniwid", g.rr (50, 100));
                g.lfo (1, LSine, g.pick ({ 0, 14, 15, 1 }), 10, 35, DCut1); g.set ("split", 1); g.set ("xover", g.rr (100, 160)); g.set ("mode", Legato); g.set ("glide", g.rr (20, 90)); } },
            { "HOOVER", LP12, [] (Gen& g)
              { g.osc1 (Saw, -1, 30, 70); g.osc2 (Pulse, -1, -30, 30, 40, 70); g.sub (20, 45);
                g.set ("uni", 7); g.set ("unidet", g.rr (50, 100)); g.set ("uniwid", g.rr (60, 100));
                g.set ("penv", -g.rr (5, 12)); g.set ("pdec", g.rr (150, 500)); g.set ("split", 1); g.set ("mode", Legato); g.set ("glide", g.rr (60, 200)); } },
            { "FM METAL", LP12, [] (Gen& g)
              { g.osc1 (FM, -1, 20, 90); g.osc2 (Sine, g.pick ({ 0, 1 }), -3, 3, 30, 90, g.pick ({ 0, 7, 12, 5 })); g.set ("o2fm", 1); g.sub (30, 60);
                g.lfo (1, g.pick ({ LTri, LSine }), g.pick ({ 2, 3 }), 10, 40, DShape); g.set ("drive", g.rr (10, 40)); } },
            { "SYNC SCREAM", LP24, [] (Gen& g)
              { g.osc1 (Saw, -1, 0, 20); g.osc2 (Saw, -1, -3, 3, 50, 80, g.pick ({ 7, 12, 19, 5 })); g.set ("o2sync", 1); g.sub (30, 60);
                g.lfo (1, LSaw, g.pick ({ 2, 3, 0 }), 20, 60, DShape); g.set ("drive", g.rr (25, 60)); } },
            { "OCTAVE", LP24, [] (Gen& g)
              { g.osc1 (g.pick ({ Square, Saw, Pulse }), -1, 0, 40); g.osc2 (g.pick ({ Square, Saw }), 0, -6, 6, 35, 70); g.sub (30, 60); g.set ("drive", g.rr (10, 40)); } },
            { "FIFTH", LP24, [] (Gen& g)
              { g.osc1 (g.pick ({ Saw, Square }), -1, 0, 30); g.osc2 (g.pick ({ Saw, Square, Tri }), -1, -5, 5, 30, 60, 7); g.sub (30, 60); g.set ("drive", g.rr (15, 45)); } },
            { "DONK", BP, [] (Gen& g)
              { g.osc1 (g.pick ({ Square, Pulse }), -1, 10, 60); g.osc2 (Square, 0, -4, 4, 30, 60, g.pick ({ 0, 7 })); g.sub (40, 70);
                g.set ("f1res", g.rr (40, 75)); g.set ("routing", 1); g.set ("f2type", LP12); g.set ("f2cut", g.rr (200, 600)); } },
            { "TALKING", LP12, [] (Gen& g)
              { g.osc1 (g.pick ({ Saw, Square }), -1, 0, 40); g.osc2 (Saw, -1, -15, 15, 30, 60); g.sub (40, 70);
                g.set ("fmon", 1); g.set ("fmres", g.rr (45, 85)); g.set ("fmmix", g.rr (55, 95)); g.set ("split", 1); g.set ("xover", g.rr (100, 150));
                g.lfo (1, g.pick ({ LSine, LTri, LSaw, LSH }), g.pick ({ 2, 3, 4, 7, 8 }), 45, 95, DVowel); g.set ("mode", Legato); g.set ("glide", g.rr (10, 60)); } },
            { "WOBBLE", LP24, [] (Gen& g)
              { g.osc1 (g.pick ({ Saw, Square }), -1, 0, 50); g.osc2 (Saw, -1, -12, 12, 40, 70); g.sub (50, 80);
                g.lfo (1, g.pick ({ LSine, LTri, LSquare }), g.pick ({ 2, 3, 4, 7, 8, 1 }), 60, 100, DCut1);
                if (g.chance (0.5f)) g.lfo (2, LSine, (int) g.v["l1rate"], 25, 60, DDist);
                g.set ("split", 1); g.set ("xover", g.rr (100, 140)); g.set ("dson", 1); g.set ("dstype", (float) g.pick ({ 0, 4, 3 })); g.set ("dsamt", g.rr (20, 50)); } },
            { "DIGITAL CRUSH", LP12, [] (Gen& g)
              { g.osc1 (g.pick ({ Square, Saw, Tri, FM }), -1, 0, 60); g.osc2 (Pulse, 0, -10, 10, 0, 40); g.sub (40, 70);
                g.set ("split", 1); g.set ("xover", g.rr (90, 140)); g.set ("dson", 1); g.set ("dstype", (float) g.pick ({ 5, 6 })); g.set ("dsamt", g.rr (40, 85)); g.set ("dsmix", g.rr (50, 100)); } },
            { "FUZZ", LP24, [] (Gen& g)
              { g.osc1 (g.pick ({ Saw, Square, Tri }), -1, 0, 50); g.osc2 (Saw, -1, -20, 20, 30, 60); g.sub (50, 80);
                g.set ("split", 1); g.set ("xover", g.rr (100, 160)); g.set ("dson", 1); g.set ("dstype", (float) g.pick ({ 4, 7, 2 })); g.set ("dsamt", g.rr (45, 90));
                g.set ("ott", g.rr (30, 70)); } },
            { "NOISE BREATH", BP, [] (Gen& g)
              { g.osc1 (g.pick ({ Sine, Tri }), -1, 0, 30); g.set ("o2level", 0); g.set ("noise", g.rr (25, 70)); g.set ("sublevel", g.rr (50, 85));
                g.set ("routing", 1); g.set ("f2type", LP24); g.set ("f2cut", g.rr (120, 400)); g.set ("f1res", g.rr (30, 60)); } },
            { "RANDOM S&H", LP24, [] (Gen& g)
              { g.osc1 (g.pick ({ Saw, Square, Pulse, FM }), -1, 0, 60); g.osc2 (g.pick ({ Saw, Square }), -1, -10, 10, 20, 50); g.sub (30, 60);
                g.lfo (1, LSH, g.pick ({ 3, 4, 8, 9 }), 35, 80, g.pick ({ DCut1, DReso1, DShape }));
                if (g.chance (0.5f)) g.lfo (2, LSH, g.pick ({ 3, 4, 2 }), 3, 10, DPitch); g.set ("drive", g.rr (20, 50)); } },
            { "NOTCH PHASE", Notch, [] (Gen& g)
              { g.osc1 (g.pick ({ Saw, Square }), -1, 0, 40); g.osc2 (Saw, -1, -8, 8, 30, 60); g.sub (40, 70);
                g.set ("f1res", g.rr (30, 70)); g.set ("routing", 0); g.set ("f2type", LP24); g.set ("f2cut", g.rr (250, 900));
                g.lfo (1, g.pick ({ LTri, LSine }), g.pick ({ 0, 1, 14 }), 40, 80, DCut1); } },
            { "PUMP", LP24, [] (Gen& g)
              { g.osc1 (g.pick ({ Saw, Square, Pulse }), -1, 0, 40); g.osc2 (g.pick ({ Square, Saw }), -1, -10, 10, 0, 40); g.sub (40, 70);
                g.set ("pump", g.rr (55, 95)); g.set ("prate", (float) g.pick ({ 2, 2, 3, 1 })); g.set ("prel", g.rr (25, 75));
                g.set ("split", 1); g.set ("xover", g.rr (90, 140)); g.set ("drive", g.rr (20, 45)); } },
            { "WEIRD", LP24, [] (Gen& g)
              { // anything goes, inside safe limits
                g.osc1 (g.r.nextInt (NumWaves - 1), -1, 0, 100); g.osc2 (g.r.nextInt (NumWaves - 1), g.pick ({ -1, 0, 1 }), -50, 50, 20, 80, g.pick ({ 0, 1, 3, 6, 7, 11, -5 }));
                g.set ("o2sync", g.chance (0.3f) ? 1.0f : 0.0f); g.set ("o2fm", g.chance (0.3f) ? 1.0f : 0.0f); g.sub (20, 70);
                // no high-pass on filter 2 and no LFO on VOLUME: those can leave a bass with no bass
                g.set ("f1type", (float) g.pick ({ LP24, LP12, BP, Notch, Acid })); g.set ("f2type", (float) g.pick ({ LP24, LP12, Notch, Acid }));
                g.set ("f2cut", g.rr (300, 4000)); g.set ("routing", g.chance (0.5f) ? 1.0f : 0.0f);
                g.lfo (1, g.r.nextInt (5), g.r.nextInt (16), 20, 80, g.pick ({ DCut1, DCut2, DCutBoth, DShape, DReso1, DDist, DVowel }));
                g.lfo (2, g.r.nextInt (5), g.r.nextInt (16), 5, 40, g.pick ({ DCut1, DPitch, DShape, DDist, DVowel }), g.chance (0.5f), g.rr (0.1f, 12.0f));
                g.set ("split", 1); g.set ("dson", g.chance (0.6f) ? 1.0f : 0.0f); g.set ("dstype", (float) g.r.nextInt (8)); g.set ("dsamt", g.rr (10, 70));
                g.set ("fmon", g.chance (0.3f) ? 1.0f : 0.0f); g.set ("vowel", g.rr (0, 100)); g.set ("uni", (float) g.ri (1, 5)); g.set ("unidet", g.rr (10, 60)); } },
        };
        return t;
    }

    constexpr int kPerType = 50;

    // the sound itself: type, then shape and tone picked from the preset's place in its folder
    void make (Gen& g, const Type& t, int i, bool random)
    {
        const bool pureSine = juce::String (t.name) == "SINE SUB" || juce::String (t.name) == "808";
        int s = random ? g.r.nextInt (NumShapes) : i % NumShapes;
        if (pureSine && s == Swell) s = LongTail; // a slow sine swell is just quiet
        if (pureSine) g.set ("vol", 1.0f);
        const int tn = random ? g.r.nextInt (5) : (i / NumShapes + i) % 5; // shifts every lap so shape/tone pairs don't repeat in step
        shape (g, s);
        tone (g, tn, t.filter);
        g.set ("mode", s == Swell || s == LongTail ? (g.chance (0.5f) ? (float) Legato : (float) Mono) : (float) Mono);
        g.set ("glide", s == Pluck ? 0.0f : g.rr (0, 60));
        t.build (g);
        // a touch of life on some: slow cutoff drift, or a velocity-sensitive filter
        if (g.v["l2depth"] <= 0.0f && g.chance (0.3f)) g.lfo (2, g.pick ({ LSine, LTri }), g.pick ({ 0, 14, 15, 1 }), 3, 12, DCut1);
        if (g.chance (0.3f)) g.set ("velo", g.rr (40, 90));
        // some get width: a few detuned voices spread out over a mono floor
        if (g.v["uni"] <= 1.0f && g.chance (0.3f))
        {
            g.set ("uni", (float) g.pick ({ 2, 3, 3, 5 })); g.set ("unidet", g.rr (8, 35)); g.set ("uniwid", g.rr (60, 100));
            g.set ("split", 1); g.set ("xover", g.rr (100, 180));
        }
        if (g.v["f2type"] == HP12) g.set ("f2cut", g.rr (20, 38)); // keep the floor
    }

    std::vector<skazi::Preset> build()
    {
        std::vector<skazi::Preset> list;
        int g = 0;
        for (size_t ti = 0; ti < types().size(); ++ti)
            for (int i = 0; i < kPerType; ++i, ++g)
            {
                juce::Random r ((juce::int64) g * 7919 + 271828);
                skazi::Preset p { skazi::presetName (g), types()[ti].name, defaultValues() };
                Gen gen { r, p.values };
                make (gen, types()[ti], i, false);
                list.push_back (std::move (p));
            }
        return list;
    }
} // namespace

const std::vector<skazi::Preset>& presets()
{
    static const std::vector<skazi::Preset> list = build();
    return list;
}

skazi::Preset randomPreset (juce::Random& rng)
{
    const auto& t = types()[(size_t) rng.nextInt ((int) types().size())];
    skazi::Preset p { "Random", t.name, defaultValues() };
    juce::Random r (rng.nextInt64());
    Gen gen { r, p.values };
    make (gen, t, 0, true);
    return p;
}
} // namespace subich
