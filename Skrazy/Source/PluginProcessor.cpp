#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include "../../Common/UpdateNotice.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout SkrazyProcessor::makeLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("crazy", "Crazy", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("mix", "Mix", juce::NormalisableRange<float> (0.0f, 1.0f), 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("range", "Range", juce::StringArray { "12 st", "24 st", "48 st", "96 st", "144 st" }, 3));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("mode", "Mode", juce::StringArray { "Up", "Down", "Zigzag", "Rise" }, 3));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("div", "Stutter", juce::StringArray { "Auto", "1/8", "1/16", "1/32", "1/64" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("pitchOn", "Pitch", true));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("stutOn", "Stutter On", true));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("grab", "Grab", true));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("quant", "Quantize", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("smooth", "Smooth", false));
    for (auto [id, nm] : { std::pair<const char*, const char*> { "rev", "Reverse" }, { "crush", "Crush" }, { "filt", "Filter" }, { "chaos", "Chaos" } })
        p.push_back (std::make_unique<juce::AudioParameterBool> (id, nm, false));
    return { p.begin(), p.end() };
}

SkrazyProcessor::SkrazyProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SKRAZY", makeLayout())
{
}

bool SkrazyProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == l.getMainOutputChannelSet()
        && (l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono());
}

void SkrazyProcessor::prepareToPlay (double rate, int)
{
    sr = rate;
    W = juce::jmax (256, (int) (0.03 * sr)) & ~1;      // 30 ms grain
    latency = W / 2 + 2;                                // mean delay of the two taps
    N = 4 * W;
    stutMax = (int) (sr * 1.0);                         // slice never longer than 1 s
    sw = juce::jmax (16, (int) (0.0015 * sr));          // 1.5 ms slice edge fade
    for (int c = 0; c < 2; ++c)
    {
        dl[c].assign ((size_t) N, 0.0f);
        dry[c].assign ((size_t) N, 0.0f);
        sb[c].assign ((size_t) stutMax, 0.0f);
        rec[c].assign ((size_t) stutMax + 8, 0.0f);
    }
    wp = 0; d0 = 0.0f; ratio = 1.0f; stSm = 0.0f; act = 0.0f; pg = 0.0f; pos = 0.0; st = St::idle; rp = 0; grabbed = false; gg = 0.0f; gPhase = 0.0; grabOn = false; lastCell = -1;
    setLatencySamples (latency);
}

void SkrazyProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nCh = juce::jmin (2, buf.getNumChannels()), n = buf.getNumSamples();
    if (dl[0].empty()) return;

    const float a = apvts.getRawParameterValue ("crazy")->load();
    const float mix = apvts.getRawParameterValue ("mix")->load();
    static const float ranges[] { 12.0f, 24.0f, 48.0f, 96.0f, 144.0f };
    const float range = ranges[juce::jlimit (0, 4, (int) apvts.getRawParameterValue ("range")->load())];
    const float a0 = apvts.getRawParameterValue ("crazy")->load();
    const bool grab = apvts.getRawParameterValue ("grab")->load() > 0.5f && a0 > 0.015f;   // knob leaves zero = grab starts
    const bool smoothOn = apvts.getRawParameterValue ("smooth")->load() > 0.5f;
    const bool revOn = apvts.getRawParameterValue ("rev")->load() > 0.5f, crushOn = apvts.getRawParameterValue ("crush")->load() > 0.5f;
    const bool filtOn = apvts.getRawParameterValue ("filt")->load() > 0.5f, chaosOn = apvts.getRawParameterValue ("chaos")->load() > 0.5f;
    if (! chaosOn) chaosSt = 0.0f;
    const int holdN = 1 + (int) (a * a * 7.0f);
    const float crushL = std::exp2 (juce::jmax (4.0f, 15.0f - 11.0f * a));
    const float hpK = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 80.0f * std::exp2 (a * 5.0f) / (float) sr);
    const bool quant = apvts.getRawParameterValue ("quant")->load() > 0.5f;
    const int mode = (int) apvts.getRawParameterValue ("mode")->load();
    const int divSel = (int) apvts.getRawParameterValue ("div")->load();
    const bool pitchOn = apvts.getRawParameterValue ("pitchOn")->load() > 0.5f;
    const bool stutOn = apvts.getRawParameterValue ("stutOn")->load() > 0.5f;

    // tempo + position inside the current beat (free-runs at 120 bpm without a host)
    double bpm = 120.0, ppq = -1.0;
    bool playing = true;
    if (auto* ph = getPlayHead())
        if (auto pi = ph->getPosition())
        {
            if (auto b = pi->getBpm()) bpm = juce::jlimit (30.0, 400.0, *b);
            if (auto q = pi->getPpqPosition()) ppq = *q;
            playing = pi->getIsPlaying();
        }
    const double beatLen = sr * 60.0 / bpm;
    if (ppq >= 0.0 && playing)
    {
        const double expect = (ppq - std::floor (ppq)) * beatLen;
        double diff = expect - pos;
        diff -= std::round (diff / beatLen) * beatLen;
        if (std::abs (diff) > 2.0 || ppqLast < 0.0) { pos = expect; st = St::idle; }
    }
    ppqLast = ppq;

    const float coef = 1.0f - std::exp (-1.0f / ((quant ? 0.003f : smoothOn ? 0.025f : 0.010f) * (float) sr));
    const float gStep = 1.0f / (0.005f * (float) sr);
    const float actStep = 1.0f / (0.010f * (float) sr);
    const float amt = a * a * (3.0f - 2.0f * a) * 0.5f + a * 0.5f;       // gentle curve, soft start
    const bool on = a > 0.015f && mix > 0.0f;
    float ptr[2] { 0, 0 };
    juce::ignoreUnused (ptr);

    const int gridK = divSel == 0 ? 2 : divSel;                       // Auto = 1/16, locked to the grid
    const double gridLen = beatLen * 4.0 / (double) (4 << gridK);

    for (int i = 0; i < n; ++i)
    {
        // ---- beat clock: a new slice is captured at every beat
        pos += 1.0;
        if (pos >= beatLen)
        {
            pos -= beatLen;
            st = St::idle;
            if (stutOn && a > 0.04f)
            {
                const int k = divSel == 0 ? 1 + juce::jmin (3, (int) (a * 4.0f)) : divSel;   // 1..4 -> 1/8..1/64 of a note
                const int div = 4 << k;
                sliceLen = juce::jlimit (sw * 4, stutMax, (int) (beatLen * 4.0 / div));
                capIdx = 0; loopPos = 0; repeatNo = 0; st = St::capture;
                if (! grabOn) divShown = div;
            }
        }

        // ---- grab: waits for the next grid line, takes the last grid cell, loops it on the grid
        const int cellIdx = (int) (pos / gridLen);
        const bool cross = cellIdx != lastCell;
        lastCell = cellIdx;
        if (grab && ! grabOn && cross)
        {
            sliceLenG = juce::jlimit (sw * 4, stutMax, (int) std::lround (gridLen));
            const int rs = (int) rec[0].size();
            for (int c = 0; c < nCh; ++c)
                for (int j = 0; j < sliceLenG; ++j)
                    sb[c][(size_t) j] = rec[c][(size_t) (((rp - sliceLenG + j) % rs + rs) % rs)];
            gPhase = 0.0; grabOn = true; divShown = 4 << gridK;
        }
        else if (! grab && grabOn) grabOn = false;
        else if (grabOn && cross && ! revOn && ratio > 0.98f && ratio < 1.02f) gPhase = 0.0;   // keep the repeat glued to the grid

        // ---- target pitch for this sample
        const float prog = (float) (pos / beatLen);
        float target = 0.0f;
        if (pitchOn)
        {
            const float s = grab ? a * range : amt * range;
            switch (mode)
            {
                case 0: target = s; break;
                case 1: target = -s; break;
                case 2: target = (st == St::repeat && (repeatNo & 1)) ? -s : s; break;
                default: target = s * prog; break;     // rise through the beat
            }
        }
        target += chaosSt;
        if (quant) target = std::round (target);
        stSm += (target - stSm) * coef;
        ratio = std::exp2 (stSm / 12.0f);
        act += ((on ? 1.0f : 0.0f) - act) * juce::jmin (1.0f, actStep);
        const float pgTarget = pitchOn ? juce::jlimit (0.0f, 1.0f, std::abs (stSm) / 0.4f) : 0.0f;
        pg += (pgTarget - pg) * coef;

        // slice window position (shared by channels)
        float stutGain = 1.0f;
        if (st == St::repeat)
        {
            const int e = juce::jmin (loopPos, sliceLen - 1 - loopPos);
            const int f = smoothOn ? juce::jmax (sw, sliceLen / 8) : sw;
            if (e < f) { stutGain = (float) e / (float) f; if (smoothOn) stutGain = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * stutGain); }
        }

        gg += ((grabOn ? 1.0f : 0.0f) - gg) * juce::jmin (1.0f, gStep);
        float gGain = 1.0f;
        if (grabOn)
        {
            const int e = juce::jmin ((int) gPhase, sliceLenG - 1 - (int) gPhase);
            const int f = smoothOn ? juce::jmax (sw, sliceLenG / 8) : sw;
            if (e < f) { gGain = (float) juce::jmax (0, e) / (float) f; if (smoothOn) gGain = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * gGain); }
        }
        const double gp = gPhase;
        const int gi = (int) gp; const float gf = (float) (gp - gi);

        const float wA = std::sin (juce::MathConstants<float>::pi * d0 / (float) W);
        const float w0 = wA * wA, w1 = 1.0f - w0;
        float d1 = d0 + (float) (W / 2);
        if (d1 >= (float) W) d1 -= (float) W;

        if (++holdCnt >= holdN) holdCnt = 0;
        const bool takeNew = holdCnt == 0;
        for (int c = 0; c < nCh; ++c)
        {
            float* data = buf.getWritePointer (c);
            const float in = data[i];

            // ---- stutter
            float s = in;
            if (st == St::capture)
            {
                sb[c][(size_t) capIdx] = in;
            }
            else if (st == St::repeat)
                s = sb[c][(size_t) loopPos] * stutGain;

            // ---- pitch: write, then two crossfaded taps
            dl[c][(size_t) wp] = s;
            dry[c][(size_t) wp] = in;
            auto tap = [&] (float d)
            {
                const float rp = (float) wp - (d + 2.0f);
                const int ip = (int) std::floor (rp);
                const float fr = rp - (float) ip;
                auto at = [&] (int k) { return dl[c][(size_t) (((ip + k) % N + N) % N)]; };
                return hermite (at (-1), at (0), at (1), at (2), fr);
            };
            const float shifted = w0 * tap (d0) + w1 * tap (d1);
            const float plain = dl[c][(size_t) (((wp - latency) % N + N) % N)];
            const float wet = plain + (shifted - plain) * pg;
            const float dryD = dry[c][(size_t) (((wp - latency) % N + N) % N)];
            float wetF = wet;
            if (gg > 0.0f)
            {
                auto at = [&] (int k) { return sb[c][(size_t) (((gi + k) % sliceLenG + sliceLenG) % sliceLenG)]; };
                const float g1 = hermite (at (-1), at (0), at (1), at (2), gf) * gGain;
                wetF = wet + (g1 - wet) * gg;
            }
            if (crushOn && a > 0.0f)
            {
                if (takeNew) held[c] = std::round (wetF * crushL) / crushL;
                wetF = held[c];
            }
            if (filtOn) { lpS[c] += hpK * (wetF - lpS[c]); wetF -= a * lpS[c]; }
            rec[c][(size_t) rp] = in;
            data[i] = dryD + (wetF - dryD) * (mix * act);
        }

        // advance shared state
        if (st == St::capture)
        {
            if (++capIdx >= sliceLen) { st = St::repeat; loopPos = 0; repeatNo = 1; }
        }
        else if (st == St::repeat)
        {
            if (++loopPos >= sliceLen) { loopPos = 0; ++repeatNo; if (chaosOn) chaosSt = (rng.nextFloat() * 2.0f - 1.0f) * range * 0.25f * a; }
        }
        rp = (rp + 1) % (int) rec[0].size();
        if (grabOn)
        {
            gPhase += revOn ? -(double) ratio : (double) ratio;
            while (gPhase >= sliceLenG || gPhase < 0.0)
            {
                gPhase += gPhase < 0.0 ? sliceLenG : -sliceLenG;
                if (chaosOn) chaosSt = (rng.nextFloat() * 2.0f - 1.0f) * range * 0.25f * a;
            }
        }
        d0 += 1.0f - ratio;
        while (d0 >= (float) W) d0 -= (float) W;
        while (d0 < 0.0f) d0 += (float) W;
        wp = (wp + 1) % N;
    }

    // mono hosts: nothing more to do; extra channels pass through untouched
    shownSemis.store (stSm); shownBeat.store ((float) (pos / beatLen));
    shownDiv.store (! on ? 0 : grabOn ? divShown : (st == St::idle ? 0 : divShown));
    shownLoop.store (grabOn && sliceLenG > 0 ? (float) (gPhase / sliceLenG) : st == St::repeat && sliceLen > 0 ? (float) loopPos / (float) sliceLen : 0.0f);
}

juce::AudioProcessorEditor* SkrazyProcessor::createEditor() { return skazi::withUpdateNotice (new SkrazyEditor (*this)); }

void SkrazyProcessor::getStateInformation (juce::MemoryBlock& d)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, d);
}

void SkrazyProcessor::setStateInformation (const void* d, int sz)
{
    if (auto xml = getXmlFromBinary (d, sz))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SkrazyProcessor(); }
