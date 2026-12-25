#pragma once

#include <array>
#include <cmath>
#include <vector>
#include <juce_core/juce_core.h>

namespace dev
{
    enum Id { radio, megaphone, telephone, walkie, gramophone, mobile, intercom, stadium, cassette, blown, numDevices };

    struct Peak { float hz, q, db; };

    // The fixed character of each device. Everything the user can turn lives in the parameters.
    struct Voicing
    {
        Peak body[3];                          // resonances of the horn, case or speaker cone
        float hiss, crackle, buzz, flutter;    // what NOISE is made of
        float wowHz;                           // speed of WOBBLE
    };

    inline const Voicing voicings[numDevices]
    {
        /* radio      */ { { { 220, 1.0f, 5 }, { 900, 1.2f, 4 },  { 2600, 2.0f, 6 } },  0.7f, 0.5f, 0.10f, 0.4f, 0.35f },
        /* megaphone  */ { { { 850, 3.0f, 8 }, { 1700, 3.5f, 12 }, { 3100, 4.0f, 9 } }, 0.9f, 0.0f, 0.15f, 0.0f, 0.8f },
        /* telephone  */ { { { 500, 0.8f, -5 }, { 1900, 1.6f, 5 }, { 2900, 2.2f, 10 } }, 0.6f, 0.4f, 0.35f, 0.0f, 0.5f },
        /* walkie     */ { { { 1000, 2.0f, 6 }, { 1900, 4.0f, 8 }, { 2800, 6.0f, 6 } }, 1.0f, 0.1f, 0.0f, 0.7f, 0.6f },
        /* gramophone */ { { { 480, 4.0f, 8 }, { 1100, 5.0f, 11 }, { 2300, 5.0f, 8 } }, 0.4f, 1.0f, 0.0f, 0.2f, 1.3f },
        /* mobile     */ { { { 1200, 1.0f, 2 }, { 2200, 2.0f, 5 }, { 3200, 3.0f, 5 } }, 0.6f, 0.1f, 0.2f, 0.9f, 0.9f },
        /* intercom   */ { { { 600, 5.0f, 9 }, { 1350, 6.0f, 10 }, { 3900, 4.0f, -8 } }, 0.5f, 0.0f, 0.7f, 0.0f, 0.5f },
        /* stadium    */ { { { 700, 2.0f, 7 }, { 1600, 2.5f, 9 }, { 3000, 3.0f, 6 } },   0.5f, 0.0f, 0.30f, 0.0f, 0.5f },
        /* cassette   */ { { { 110, 1.2f, 4 }, { 800, 1.0f, -2 }, { 4800, 1.2f, -3 } },  1.4f, 0.0f, 0.05f, 0.0f, 0.7f },
        /* blown      */ { { { 140, 2.0f, 8 }, { 900, 1.5f, 4 },  { 2500, 2.0f, 5 } },   0.5f, 0.6f, 0.30f, 0.3f, 0.8f },
    };

    // What makes a thing sound like that thing: the small ragged resonances of its case or horn,
    // the reflection inside it, and how sharply its band ends.
    struct Case
    {
        Peak modes[5];
        float reflectMs, reflect;              // sound bouncing back inside the horn, case or helmet
        bool brickWall;                        // lines, codecs, radio channels and soundboxes end abruptly; loudspeakers fade out
    };

    inline const Case cases[numDevices]
    {
        /* radio      */ { { { 330, 3, 4 }, { 560, 4, -5 }, { 1500, 5, 5 }, { 2100, 6, -6 }, { 3400, 4, 6 } },    1.6f, 0.25f, true },
        /* megaphone  */ { { { 620, 5, 6 }, { 1150, 8, -7 }, { 1350, 8, 7 }, { 2300, 8, -8 }, { 2700, 9, 8 } },   2.3f, 0.45f, false },
        /* telephone  */ { { { 430, 3, -3 }, { 950, 6, 5 }, { 1150, 8, -5 }, { 2100, 6, -6 }, { 3100, 7, 6 } },   0.4f, 0.15f, true },
        /* walkie     */ { { { 650, 5, -5 }, { 1300, 7, 5 }, { 1550, 8, -6 }, { 2350, 8, -5 }, { 3300, 6, 5 } },  0.5f, 0.20f, true },
        /* gramophone */ { { { 330, 7, 7 }, { 640, 8, -8 }, { 820, 8, 8 }, { 1550, 8, -7 }, { 1800, 9, 7 } },     3.4f, 0.42f, true },
        /* mobile     */ { { { 700, 4, -3 }, { 1700, 7, 4 }, { 1950, 8, -5 }, { 2700, 7, -4 }, { 3400, 6, 4 } },  0.3f, 0.10f, true },
        /* intercom   */ { { { 420, 6, 5 }, { 850, 8, -8 }, { 1050, 8, 6 }, { 1800, 9, -7 }, { 2400, 8, 7 } },    1.3f, 0.40f, false },
        /* stadium    */ { { { 500, 4, 4 }, { 950, 6, -5 }, { 1300, 7, 6 }, { 2100, 7, -5 }, { 2600, 8, 6 } },  2.8f, 0.35f, false },
        /* cassette   */ { { { 240, 2, -3 }, { 1800, 3, 3 }, { 2700, 5, -3 }, { 7000, 3, -3 }, { 10000, 2, -9 } }, 0.9f, 0.12f, false },
        /* blown      */ { { { 210, 6, 7 }, { 430, 7, -6 }, { 620, 8, 6 }, { 1700, 8, -7 }, { 3300, 6, 5 } },    1.1f, 0.35f, false },
    };

    // The early digital phone codec: every 10 ms the voice is reduced to eight filter numbers plus one pulse in three
    // at 3 bits, then rebuilt from that. This is what "talking on a mobile" sounds like.
    // It works at 8 kHz and hands the voice back one frame (10 ms) later.
    struct Codec
    {
        static constexpr int N = 80, order = 8;
        std::array<float, N> in {}, out {};
        std::array<float, order> past {}, rebuilt {}; // newest first
        int pos = 0;

        void reset() { *this = {}; }

        float process (float x)
        {
            const float y = out[(size_t) pos];
            in[(size_t) pos] = x;
            if (++pos == N) { pos = 0; encode(); }
            return y;
        }

    private:
        template <typename T> static void push (T& h, float v)
        {
            for (size_t k = h.size() - 1; k > 0; --k) h[k] = h[k - 1];
            h[0] = v;
        }
        void encode()
        {
            double r[order + 1] {}, a[order + 1] { 1.0 };
            for (int k = 0; k <= order; ++k)
                for (int i = k; i < N; ++i)
                    r[k] += (double) in[(size_t) i] * in[(size_t) (i - k)];
            r[0] = r[0] * 1.002 + 1e-9;
            double err = r[0];
            for (int m = 1; m <= order; ++m)
            {
                double acc = r[m];
                for (int k = 1; k < m; ++k) acc += a[k] * r[m - k];
                const double refl = -acc / err;
                double next[order + 1];
                std::copy (a, a + order + 1, next);
                for (int k = 1; k < m; ++k) next[k] = a[k] + refl * a[m - k];
                next[m] = refl;
                std::copy (next, next + order + 1, a);
                err *= 1.0 - refl * refl;
            }
            for (int k = 1; k <= order; ++k) a[k] *= std::pow (0.98, k);

            float residual[N];
            for (int i = 0; i < N; ++i)
            {
                double e = in[(size_t) i];
                for (int k = 1; k <= order; ++k) e += a[k] * past[(size_t) (k - 1)];
                residual[i] = (float) e;
                push (past, in[(size_t) i]);
            }
            for (int block = 0; block < N; block += N / 2)
            {
                int grid = 0;
                float best = -1.0f, top = 1e-9f;
                for (int g = 0; g < 3; ++g)
                {
                    float energy = 0.0f;
                    for (int i = g; i < N / 2; i += 3) energy += residual[block + i] * residual[block + i];
                    if (energy > best) { best = energy; grid = g; }
                }
                for (int i = grid; i < N / 2; i += 3) top = juce::jmax (top, std::abs (residual[block + i]));
                for (int i = 0; i < N / 2; ++i)
                {
                    double y = i % 3 == grid ? (std::floor (residual[block + i] / top * 3.999f) + 0.5f) / 4.0f * top * 1.8f : 0.0f;
                    for (int k = 1; k <= order; ++k) y -= a[k] * rebuilt[(size_t) (k - 1)];
                    const float v = juce::jlimit (-4.0f, 4.0f, (float) y);
                    push (rebuilt, v);
                    out[(size_t) (block + i)] = v;
                }
            }
        }
    };

    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

        float process (float x)
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
        void reset() { z1 = z2 = 0; }

        void highpass (double sr, float hz, float q) { pass (sr, hz, q, true); }
        void lowpass  (double sr, float hz, float q) { pass (sr, hz, q, false); }

        void peak (double sr, float hz, float q, float db)
        {
            const double A = std::pow (10.0, db / 40.0), w = omega (sr, hz), al = std::sin (w) / (2.0 * q), c = std::cos (w);
            set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
        }

    private:
        static double omega (double sr, float hz) { return 2.0 * juce::MathConstants<double>::pi * juce::jmin ((double) hz, sr * 0.45) / sr; }
        void pass (double sr, float hz, float q, bool high)
        {
            const double w = omega (sr, hz), al = std::sin (w) / (2.0 * q), c = std::cos (w);
            const double k = high ? (1 + c) * 0.5 : (1 - c) * 0.5;
            set (k, high ? -2 * k : 2 * k, k, 1 + al, -2 * c, 1 - al);
        }
        void set (double B0, double B1, double B2, double A0, double A1, double A2)
        {
            b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0);
            a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
        }
    };

    // Each device overloads in its own way.
    // shortcut: no oversampling, the signal is already band-limited well below Nyquist; add it if HI CUT ever goes above 12 kHz.
    inline float shape (int device, float x)
    {
        switch (device)
        {
            case radio:      return std::tanh (x + 0.35f) - 0.3364f;                              // single-ended tube
            case megaphone:  { const float c = juce::jlimit (-1.0f, 1.0f, x); return 1.5f * c - 0.5f * c * c * c * c * c; }
            case telephone:  { const float a = x + 0.45f * x * x / (1.0f + x * x); return a / (1.0f + std::abs (a)) * 1.4f; } // carbon capsule
            case walkie:     return juce::jlimit (-0.7f, 0.7f, x);
            case gramophone: return std::sin (juce::jlimit (-1.9f, 1.9f, x));
            case mobile:     return std::tanh (x);
            case intercom:   return x > 0.0f ? std::tanh (x) : 0.45f * std::tanh (x * 0.8f);      // tired diode
            case stadium:    return std::tanh (1.25f * x);                                        // overdriven PA horns
            case cassette:   return std::tanh (x * 0.9f + 0.1f * x * std::abs (x) / (1.0f + std::abs (x)));
            default:         return juce::jlimit (-0.8f, 0.6f, std::tanh (x * 1.3f));
        }
    }

    struct Channel
    {
        Biquad hp[2], lp[2], wall[2], body[3], modes[5], postHp, postLp, meterDry, meterWet;
        std::vector<float> wow, echo, inside;
        Codec codec;
        float heldA = 0.0f, heldB = 0.0f, bounce = 0.0f, tilt = 0.0f, untilt = 0.0f;

        void reset()
        {
            for (auto* b : { &hp[0], &hp[1], &lp[0], &lp[1], &wall[0], &wall[1], &modes[0], &modes[1], &modes[2], &modes[3], &modes[4], &body[0], &body[1], &body[2], &postHp, &postLp, &meterDry, &meterWet })
                b->reset();
            std::fill (wow.begin(), wow.end(), 0.0f);
            std::fill (echo.begin(), echo.end(), 0.0f);
            std::fill (inside.begin(), inside.end(), 0.0f);
            codec.reset();
            heldA = heldB = bounce = tilt = untilt = 0.0f;
        }
    };

    inline float readDelay (const std::vector<float>& buf, int writePos, float delay)
    {
        const int mask = (int) buf.size() - 1;
        const int d = (int) delay;
        const float f = delay - (float) d;
        const float a = buf[(size_t) ((writePos - d) & mask)], b = buf[(size_t) ((writePos - d - 1) & mask)];
        return a + f * (b - a);
    }
}
