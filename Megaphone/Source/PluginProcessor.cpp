#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "../../Common/UpdateNotice.h"

namespace
{
    constexpr float twoPi = 6.2831853f;
    float onePole (float seconds, float sr) { return 1.0f - std::exp (-1.0f / (seconds * sr)); }
}

MegaphoneAudioProcessor::MegaphoneAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MEGAPHONE", createParameterLayout())
{
    setCurrentProgram (0);
}

juce::AudioProcessorValueTreeState::ParameterLayout MegaphoneAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::power, 1 }, "Power", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::device, 1 }, "Device",
        StringArray { "Tube Radio", "Megaphone", "Telephone", "Walkie-Talkie", "Gramophone", "Mobile", "Intercom", "Stadium", "Cassette", "Blown Speaker" }, 0));

    auto hz = [&layout] (const char* id, const char* name, float lo, float hi, float def)
    {
        NormalisableRange<float> range (lo, hi, 1.0f);
        range.setSkewForCentre (std::sqrt (lo * hi));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (roundToInt (v)) + " Hz"; })
            .withValueFromStringFunction ([] (const String& t)
                { return t.getFloatValue() * (t.containsIgnoreCase ("k") ? 1000.0f : 1.0f); })));
    };
    hz (ParamIDs::loCut, "Lo Cut", 20.0f, 1500.0f, 180.0f);
    hz (ParamIDs::hiCut, "Hi Cut", 800.0f, 12000.0f, 4200.0f);

    auto percent = [&layout] (const char* id, const char* name, float def)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 100.0f, 0.1f), def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; })));
    };
    percent (ParamIDs::body, "Body", 80.0f);
    percent (ParamIDs::drive, "Drive", 30.0f);
    percent (ParamIDs::damage, "Damage", 0.0f);
    percent (ParamIDs::squash, "Squash", 50.0f);
    percent (ParamIDs::noise, "Noise", 20.0f);
    percent (ParamIDs::special, "Special", 10.0f);
    percent (ParamIDs::wobble, "Wobble", 0.0f);
    percent (ParamIDs::breakup, "Breakup", 0.0f);
    percent (ParamIDs::space, "Space", 0.0f);
    percent (ParamIDs::size, "Size", 20.0f);
    percent (ParamIDs::mix, "Mix", 100.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::output, 1 }, "Output", NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));
    return layout;
}

bool MegaphoneAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        && layouts.getMainInputChannelSet() == out;
}

void MegaphoneAudioProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr;
    const auto pow2 = [sr] (double seconds) { return (size_t) juce::nextPowerOfTwo ((int) (seconds * sr) + 4); };
    for (auto& c : ch)
    {
        c.wow.assign (pow2 (0.05), 0.0f);
        c.inside.assign (pow2 (0.005), 0.0f);
        c.echo.assign (pow2 (3.0), 0.0f);
        c.reset();
        c.meterDry.highpass (sr, 400.0f, 0.6f); // rough loudness weighting for the level match
        c.meterWet.highpass (sr, 400.0f, 0.6f);
    }
    noiseHp.reset();
    noiseLp.reset();
    reverb.setSampleRate (sr);
    reverb.reset();
    wetBuffer.setSize (2, samplesPerBlock);
    revBuffer.setSize (2, samplesPerBlock);

    device = (int) get (ParamIDs::device);
    duck = 1.0f;
    loCut.reset (sr, 0.03);
    hiCut.reset (sr, 0.03);
    loCut.setCurrentAndTargetValue (get (ParamIDs::loCut));
    hiCut.setCurrentAndTargetValue (get (ParamIDs::hiCut));
    const std::pair<juce::SmoothedValue<float>*, const char*> percents[] {
        { &bodyAmt, ParamIDs::body }, { &driveAmt, ParamIDs::drive }, { &damageAmt, ParamIDs::damage }, { &squashAmt, ParamIDs::squash },
        { &noiseAmt, ParamIDs::noise }, { &specialAmt, ParamIDs::special }, { &wobbleAmt, ParamIDs::wobble }, { &spaceAmt, ParamIDs::space }, { &mixAmt, ParamIDs::mix } };
    for (auto& [v, id] : percents)
    {
        v->reset (sr, 0.03);
        v->setCurrentAndTargetValue (get (id) * 0.01f);
    }
    outGain.reset (sr, 0.03);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (get (ParamIDs::output)));
    powerAmt.reset (sr, 0.05);
    powerAmt.setCurrentAndTargetValue (get (ParamIDs::power));
    echoTime.reset (sr, 0.2);
    echoTime.setCurrentAndTargetValue (echoSamples (device));
    echoFade = 1.0f;

    insidePos = wowPos = echoPos = filterCount = scopePos = scopeCount = quietCount = beepLeft = dropLeft = 0;
    inPeak = 0.0f;
    limiter = 1.0f;
    compEnv = voiceEnv = level = dryPow = wetPow = noiseGate = crackle = flutter = chew = chewTarget = 0.0f;
    holdCount = tonePhase = buzzPhase = beepPhase = squeal = burst = 0.0f;
    autoGain = dropTarget = dropGain = 1.0f;
    phraseOpen = false;
    time = 0.0;
    crowd = 0.0f;
    random.setSeed (1); // the same bounce twice gives the same crackle
    updateFilters();
}

// SIZE sets the echo time. In the stadium it is the slap coming back from the far stand.
float MegaphoneAudioProcessor::echoSamples (int d) const
{
    const float size = get (ParamIDs::size) * 0.01f;
    return (d == dev::stadium ? 0.12f + 0.58f * size : 0.06f + 0.34f * size) * (float) sampleRate;
}

void MegaphoneAudioProcessor::updateFilters()
{
    const float lo = loCut.getCurrentValue(), hi = juce::jmax (hiCut.getCurrentValue(), lo * 1.2f), amt = bodyAmt.getCurrentValue();
    const auto& v = dev::voicings[device];
    for (auto& c : ch)
    {
        c.hp[0].highpass (sampleRate, lo, 0.541f);
        c.hp[1].highpass (sampleRate, lo, 1.307f);
        c.lp[0].lowpass (sampleRate, hi, 0.541f);
        c.lp[1].lowpass (sampleRate, hi, 1.307f);
        c.wall[0].lowpass (sampleRate, hi, 0.541f); // again after the distortion, where a line or radio channel cuts
        c.wall[1].lowpass (sampleRate, hi, 1.307f);
        for (int k = 0; k < 5; ++k)
        {
            const auto& m = dev::cases[device].modes[k];
            c.modes[k].peak (sampleRate, m.hz, m.q, m.db * amt);
        }
        for (int k = 0; k < 3; ++k)
            c.body[k].peak (sampleRate, v.body[k].hz, v.body[k].q, v.body[k].db * amt * 1.25f);
        // the speaker itself: rounds off what the distortion added, and removes its DC
        c.postHp.highpass (sampleRate, lo * 0.8f, 0.707f);
        c.postLp.lowpass (sampleRate, hi * 1.4f, 0.707f);
    }
    noiseHp.highpass (sampleRate, lo, 0.707f);
    noiseLp.lowpass (sampleRate, hi * 1.2f, 0.707f);
}

void MegaphoneAudioProcessor::startBeep (float a, float b, float seconds)
{
    beepA = a;
    beepB = b;
    beepLeft = beepTotal = juce::jmax (1, (int) (seconds * sampleRate));
}

void MegaphoneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int chans = juce::jmin (2, buffer.getNumChannels());
    if (n == 0 || chans == 0)
        return;

    const float sr = (float) sampleRate;
    const int wantedDevice = (int) get (ParamIDs::device);
    loCut.setTargetValue (get (ParamIDs::loCut));
    hiCut.setTargetValue (get (ParamIDs::hiCut));
    bodyAmt.setTargetValue (get (ParamIDs::body) * 0.01f);
    driveAmt.setTargetValue (get (ParamIDs::drive) * 0.01f);
    damageAmt.setTargetValue (get (ParamIDs::damage) * 0.01f);
    squashAmt.setTargetValue (get (ParamIDs::squash) * 0.01f);
    noiseAmt.setTargetValue (get (ParamIDs::noise) * 0.01f);
    specialAmt.setTargetValue (get (ParamIDs::special) * 0.01f);
    wobbleAmt.setTargetValue (get (ParamIDs::wobble) * 0.01f);
    spaceAmt.setTargetValue (get (ParamIDs::space) * 0.01f);
    mixAmt.setTargetValue (get (ParamIDs::mix) * 0.01f);
    outGain.setTargetValue (juce::Decibels::decibelsToGain (get (ParamIDs::output)));
    powerAmt.setTargetValue (get (ParamIDs::power));
    const float breakup = get (ParamIDs::breakup) * 0.01f;

    wetBuffer.setSize (2, n, false, false, true);
    revBuffer.setSize (2, n, false, false, true);
    const float* in[2] = { buffer.getReadPointer (0), buffer.getReadPointer (chans - 1) };
    float* wet[2] = { wetBuffer.getWritePointer (0), wetBuffer.getWritePointer (1) };

    const float voiceRel = onePole (0.05f, sr), compAtt = onePole (0.003f, sr), compRel = onePole (0.12f, sr);
    const float powCoef = onePole (0.3f, sr), gainUp = onePole (0.15f, sr), gainDown = onePole (0.01f, sr);
    const float gateOn = onePole (0.01f, sr), gateOff = onePole (0.25f, sr), slow = onePole (0.08f, sr), levelRel = onePole (3.0f, sr);
    const float duckStep = 1.0f / (0.006f * sr), dropCoef = onePole (0.002f, sr), squealFall = onePole (0.35f, sr), burstFall = onePole (0.05f, sr);
    const float peakFall = onePole (0.3f, sr), limiterRise = onePole (0.05f, sr);
    const float crackleFall = onePole (0.0006f, sr);
    const int insideMask = (int) ch[0].inside.size() - 1;
    const float tiltCoef = 1.0f - std::exp (-twoPi * 3000.0f / sr), untiltCoef = 1.0f - std::exp (-twoPi * 300.0f / sr);
    const float crowdCoef = 1.0f - std::exp (-twoPi * 1200.0f / sr), bounceCoef = 1.0f - std::exp (-twoPi * 3500.0f / sr);
    const int wowMask = (int) ch[0].wow.size() - 1;

    for (int i = 0; i < n; ++i)
    {
        // A new device: fade the old one out, swap, fade the new one in.
        if (device != wantedDevice)
        {
            duck -= duckStep;
            if (duck <= 0.0f)
            {
                duck = 0.0f;
                device = wantedDevice;
                for (auto& c : ch)
                {
                    for (auto& b : c.body) b.reset();
                    for (auto& b : c.modes) b.reset();
                    for (auto& b : c.wall) b.reset();
                    std::fill (c.inside.begin(), c.inside.end(), 0.0f);
                    c.codec.reset();
                    c.heldA = c.heldB = c.bounce = c.tilt = c.untilt = 0.0f;
                }
                beepLeft = 0;
                squeal = burst = 0.0f;
                filterCount = 0;
            }
        }
        else
            duck = juce::jmin (1.0f, duck + duckStep);

        loCut.getNextValue();
        hiCut.getNextValue();
        bodyAmt.getNextValue();
        if (--filterCount < 0)
        {
            filterCount = 31;
            updateFilters();
        }

        const auto& v = dev::voicings[device];
        const auto& room = dev::cases[device];
        const float special = specialAmt.getNextValue(), noise = noiseAmt.getNextValue();
        time += 1.0 / sampleRate;
        if (time >= 1000.0) time -= 1000.0;
        const float t = (float) time;

        // Phrases: noise breathes with the voice, and beeps fire when it starts or stops.
        const float ax = juce::jmax (std::abs (in[0][i]), std::abs (in[1][i]));
        voiceEnv += (ax > voiceEnv ? 0.2f : voiceRel) * (ax - voiceEnv);
        level += (voiceEnv > level ? slow : levelRel) * (voiceEnv - level);
        const bool wasOpen = phraseOpen;
        if (voiceEnv > 0.008f) { phraseOpen = true; quietCount = 0; }
        else if (phraseOpen && voiceEnv < 0.004f && ++quietCount > (int) (0.22f * sr)) phraseOpen = false;
        // Radios cut their noise dead when the channel closes; everything else just fades.
        const bool squelch = device == dev::walkie;
        noiseGate += (phraseOpen || squelch ? gateOn : gateOff) * ((phraseOpen ? 1.0f : 0.0f) - noiseGate);

        if (special > 0.001f && phraseOpen != wasOpen)
        {
            if (device == dev::megaphone && phraseOpen) squeal = 1.0f;
            if (device == dev::walkie) { burst = 1.0f; if (! phraseOpen) startBeep (1250.0f, 950.0f, 0.16f); }
            if (device == dev::intercom && phraseOpen) startBeep (110.0f, 110.0f, 0.35f);
        }

        // WOBBLE moves the read point of a short delay; CHEW on the cassette drags it at random.
        if (device == dev::cassette && special > 0.001f && random.nextFloat() < 5.0f / sr)
            chewTarget = random.nextFloat();
        chew += slow * (chewTarget - chew);
        const float chewAmt = device == dev::cassette ? special : 0.0f;
        const float wobble = wobbleAmt.getNextValue();
        const float lfo = 0.8f * std::sin (twoPi * v.wowHz * t) + 0.12f * std::sin (twoPi * 6.3f * t) + 0.08f * std::sin (twoPi * 9.7f * t);
        const float delay = sr * (wobble * wobble * 0.008f * (1.0f + lfo) + chewAmt * 0.012f * chew);

        float s[2];
        for (int c = 0; c < 2; ++c)
        {
            auto& q = ch[c];
            q.wow[(size_t) wowPos] = in[c][i];
            s[c] = dev::readDelay (q.wow, wowPos, delay);
            s[c] = q.lp[1].process (q.lp[0].process (q.hp[1].process (q.hp[0].process (s[c]))));
        }
        wowPos = (wowPos + 1) & wowMask;

        // SQUASH: the crude automatic gain these devices have. It lifts breaths and flattens shouts.
        const float peak = juce::jmax (std::abs (s[0]), std::abs (s[1]));
        compEnv += (peak > compEnv ? compAtt : compRel) * (peak - compEnv);
        const float squash = std::pow (0.25f / juce::jmax (compEnv, 0.01f), squashAmt.getNextValue() * 0.85f);

        // BREAKUP: the signal drops out in random chunks.
        if (--dropLeft <= 0)
        {
            dropLeft = (int) (sr * (0.03f + 0.12f * random.nextFloat()));
            dropTarget = random.nextFloat() < breakup * 0.55f ? 0.35f * random.nextFloat() * (1.2f - breakup) : 1.0f;
        }
        dropGain += dropCoef * (dropTarget - dropGain);

        const float drv = driveAmt.getNextValue(), dmg = damageAmt.getNextValue();
        const bool horn = device == dev::megaphone;
        const float driveGain = horn ? 1.0f + 14.0f * drv + 60.0f * drv * drv : 0.8f + 30.0f * drv * drv;
        const float hornBreak = horn ? juce::jmin (1.0f, drv * 1.8f) : 0.0f;
        float fade = 1.0f;
        if (device == dev::radio)
            fade = 1.0f - 0.6f * special * (0.5f + 0.5f * std::sin (twoPi * 0.31f * t) * std::sin (twoPi * 0.17f * t + 1.0f));
        if (device == dev::cassette)
            fade = 1.0f - 0.5f * special * chew;

        // The mobile codec runs at 8 kHz and gives the voice back 10 ms late, like the real thing.
        bool grab = true;
        if (device == dev::mobile)
        {
            holdCount += 8000.0f / sr;
            grab = holdCount >= 1.0f;
            if (grab) holdCount -= std::floor (holdCount);
        }

        const float rattle = white();
        // Carbon granules pass loud sounds better than quiet ones.
        const float carbon = device == dev::telephone ? std::sqrt (juce::jlimit (0.2f, 1.0f, compEnv / 0.03f)) : 1.0f;
        for (int c = 0; c < 2; ++c)
        {
            auto& q = ch[c];
            float pre = s[c] * squash * carbon;
            if (device == dev::mobile) // through the codec first, then out of the tiny speaker
            {
                if (grab) { q.heldA = q.heldB; q.heldB = q.codec.process (pre); }
                pre = q.heldA + juce::jmin (1.0f, holdCount) * (q.heldB - q.heldA);
            }
            if (device == dev::walkie) // voice radios boost treble 6 dB per octave (0 dB at 1 kHz) before the clipper and undo it after
            {
                q.tilt += tiltCoef * (pre - q.tilt);
                pre = 3.16f * (pre - q.tilt);
            }
            float y = dev::shape (device, pre * driveGain);
            if (device == dev::walkie)
            {
                q.untilt += untiltCoef * (y - q.untilt);
                y = 3.48f * q.untilt;
            }
            if (device == dev::telephone) // carbon grains: the noise rides on the voice itself
                y += 0.16f * rattle * std::abs (y);
            if (device == dev::blown && special > 0.0f) // the torn flap slaps the frame every time the cone pushes out far
            {
                const float flap = juce::jmax (0.0f, std::abs (y) - 0.18f);
                y += special * flap * (2.6f * rattle - 0.6f * (y > 0.0f ? 1.0f : -1.0f));
            }
            if (dmg > 0.0f)
            {
                // torn cone: the middle of the wave goes missing and the loud parts rattle
                const float torn = (y > 0.0f ? 1.0f : -1.0f) * juce::jmax (0.0f, std::abs (y) - 0.35f * dmg);
                y += dmg * (torn * 1.5f + 0.5f * rattle * std::abs (y) + 0.4f * std::abs (y) - y);
            }
            for (auto& b : q.body) y = b.process (y);
            for (auto& b : q.modes) y = b.process (y);
            {   // sound bouncing inside the horn or case, duller every time round
                const float back = dev::readDelay (q.inside, insidePos, room.reflectMs * 0.001f * sr);
                q.bounce += bounceCoef * (back - q.bounce);
                y += room.reflect * bodyAmt.getCurrentValue() * q.bounce;
                q.inside[(size_t) insidePos] = y;
            }
            if (horn) // the driver in the horn's throat gives up too, hardest where the horn rings
            {
                const float hit = juce::jlimit (-0.55f, 0.75f, y * 1.4f); // uneven, so it rasps
                y += hornBreak * (hit - y);
            }
            s[c] = q.postLp.process (q.postHp.process (y));
            if (room.brickWall) s[c] = q.wall[1].process (q.wall[0].process (s[c]));
        }

        insidePos = (insidePos + 1) & insideMask;

        // Come out about as loud as the voice went in, whatever the preset does.
        const float md = 0.5f * (std::pow (ch[0].meterDry.process (in[0][i]), 2.0f) + std::pow (ch[1].meterDry.process (in[1][i]), 2.0f));
        const float mw = 0.5f * (std::pow (ch[0].meterWet.process (s[0]), 2.0f) + std::pow (ch[1].meterWet.process (s[1]), 2.0f));
        dryPow += powCoef * (md - dryPow);
        wetPow += powCoef * (mw - wetPow);
        if (dryPow > 1e-7f)
        {
            const float want = juce::jlimit (0.02f, 4.0f, std::sqrt (dryPow / (wetPow + 1e-12f)));
            autoGain += (want < autoGain ? gainDown : gainUp) * (want - autoGain);
        }

        // NOISE, made of what this device is made of.
        flutter += slow * (white() * 4.0f - flutter);
        buzzPhase += 50.0f / sr;
        buzzPhase -= std::floor (buzzPhase);
        const float buzz = std::exp (-buzzPhase * 9.0f) - 0.11f;
        if (random.nextFloat() < 14.0f / sr) crackle = white() * 2.0f;
        crackle -= crackleFall * crackle;
        const float hiss = white() * (1.0f + v.flutter * juce::jlimit (-1.0f, 1.5f, flutter * 2.0f));
        float extra = noise * noise * (0.8f * v.hiss * hiss + 1.6f * v.crackle * crackle + 1.2f * v.buzz * buzz)
                    + breakup * (1.0f - dropGain) * 0.35f * white();

        // The signature sound: each device has its own.
        float tone = 0.0f;
        switch (device)
        {
            case dev::radio: // a neighbouring station whistling past
                tonePhase += (900.0f + 650.0f * std::sin (twoPi * 0.13f * t) + 120.0f * std::sin (twoPi * 0.9f * t)) / sr;
                tone = 0.22f * special * special * std::sin (twoPi * tonePhase);
                break;
            case dev::megaphone: // feedback howl when the talker starts
                squeal -= squealFall * squeal;
                tonePhase += (2350.0f + 60.0f * std::sin (twoPi * 5.0f * t)) / sr;
                tone = 0.7f * special * std::sqrt (squeal) * (1.0f - squeal * squeal) * std::sin (twoPi * tonePhase);
                break;
            case dev::telephone: // dial tone under the voice
                tonePhase += 1.0f / sr;
                tone = 0.22f * special * (std::sin (twoPi * 350.0f * tonePhase) + std::sin (twoPi * 440.0f * tonePhase));
                break;
            case dev::walkie: // squelch bursts
                burst -= burstFall * burst;
                extra += 1.1f * special * burst * white();
                break;
            case dev::gramophone: // the needle passes the same scratch every turn
            {
                const float turn = t * 1.3f - std::floor (t * 1.3f);
                extra += special * white() * (2.2f * std::exp (-turn * 260.0f) + 1.3f * std::exp (-std::abs (turn - 0.12f) * 300.0f) + 0.12f * (0.5f + 0.5f * std::cos (twoPi * turn)));
                break;
            }
            case dev::mobile: // the buzz speakers make just before a text arrives
            {
                tonePhase += 217.0f / sr;
                const float beat = t * 1.6f - std::floor (t * 1.6f);
                const bool on = beat < 0.5f && std::fmod (beat, 0.125f) < 0.075f;
                const float saw = tonePhase - std::floor (tonePhase);
                tone = on ? 0.8f * special * (saw < 0.125f ? 1.0f : -0.14f) : 0.0f;
                break;
            }
            case dev::stadium: // the crowd: a roar that swells and sinks around the voice
                crowd += crowdCoef * (white() - crowd);
                extra += 2.2f * special * crowd * (0.7f + 0.2f * std::sin (twoPi * 0.23f * t) + 0.1f * std::sin (twoPi * 1.7f * t));
                break;
            default: break;
        }
        tonePhase -= tonePhase > 1000.0f ? 1000.0f : 0.0f;
        if (beepLeft > 0)
        {
            const int done = beepTotal - beepLeft;
            beepPhase += (done < beepTotal / 2 ? beepA : beepB) / sr;
            beepPhase -= std::floor (beepPhase);
            const float edge = juce::jmin (1.0f, (float) juce::jmin (done, beepLeft) / (0.004f * sr));
            const float wave = device == dev::intercom ? (beepPhase < 0.5f ? 1.0f : -1.0f) * 0.7f : std::sin (twoPi * beepPhase);
            tone += 0.8f * special * edge * wave;
            --beepLeft;
            extra += tone; // may outlive the gate
            tone = 0.0f;
        }
        const float added = noiseLp.process (noiseHp.process (extra)) * juce::jmax (noiseGate, beepLeft > 0 ? 1.0f : 0.0f) + tone * noiseGate;

        // The speaker can only move so far: no louder than 1.3 x the voice's own peaks, so attacks never jump out.
        inPeak = juce::jmax (ax, inPeak - peakFall * inPeak);
        const float loudest = juce::jmax (std::abs (s[0]), std::abs (s[1])) * autoGain;
        const float ceiling = 1.3f * inPeak + 1e-6f;
        limiter += limiterRise * (1.0f - limiter);
        if (loudest * limiter > ceiling) limiter = ceiling / loudest;

        for (int c = 0; c < 2; ++c)
            wet[c][i] = duck * (s[c] * autoGain * limiter * dropGain * fade + added * level);
    }
    signal.store (dropGain);

    // SPACE: a slap echo and a room behind the device.
    {
        const float size = get (ParamIDs::size) * 0.01f;
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.3f + 0.62f * size;
        rp.damping = 0.45f;
        rp.wetLevel = 0.5f;
        rp.dryLevel = 0.0f;
        rp.width = 1.0f;
        reverb.setParameters (rp);

        for (int c = 0; c < 2; ++c)
            revBuffer.copyFrom (c, 0, wetBuffer, c, 0, n);
        reverb.processStereo (revBuffer.getWritePointer (0), revBuffer.getWritePointer (1), n);

        const int mask = (int) ch[0].echo.size() - 1;
        const bool far = device == dev::stadium;
        const float echoTarget = echoSamples (device), feedback = far ? 0.48f : 0.38f;
        const float echoStep = 1.0f / (0.01f * sr);
        const bool jump = std::abs (echoTarget - echoTime.getTargetValue()) > 0.3f * sr; // too far to glide without a chirp
        if (! jump) echoTime.setTargetValue (echoTarget);
        bool jumping = jump;
        float* rev[2] = { revBuffer.getWritePointer (0), revBuffer.getWritePointer (1) };
        for (int i = 0; i < n; ++i)
        {
            const float sp = spaceAmt.getNextValue(), dt = echoTime.getNextValue();
            if (jumping)
            {
                echoFade -= echoStep;
                if (echoFade <= 0.0f) { echoFade = 0.0f; echoTime.setCurrentAndTargetValue (echoTarget); jumping = false; }
            }
            else
                echoFade = juce::jmin (1.0f, echoFade + echoStep);
            const float direct = far ? 1.0f - 0.3f * sp : 1.0f; // far from the horns you hear more stands than voice
            for (int c = 0; c < 2; ++c)
            {
                auto& e = ch[c].echo;
                const float d = dev::readDelay (e, echoPos, dt * (c == 0 ? 1.0f : far ? 1.31f : 1.13f)) * echoFade;
                e[(size_t) echoPos] = wet[c][i] + feedback * d;
                wet[c][i] = (wet[c][i] * direct + sp * (0.45f * d + 1.1f * rev[c][i])) / (1.0f + 0.35f * sp);
            }
            echoPos = (echoPos + 1) & mask;
        }
    }

    // MIX, OUTPUT, and POWER, which fades to the untouched input.
    float peakOut = 0.0f;
    const int scopeStep = juce::jmax (1, (int) (sr / 6000.0f));
    float* out[2] = { buffer.getWritePointer (0), buffer.getWritePointer (chans - 1) };
    for (int i = 0; i < n; ++i)
    {
        const float power = powerAmt.getNextValue(), mix = mixAmt.getNextValue() * power;
        const float gain = 1.0f + (outGain.getNextValue() - 1.0f) * power;
        for (int c = 0; c < chans; ++c)
        {
            const float dry = in[c][i];
            out[c][i] = (dry + mix * (wet[c][i] - dry)) * gain;
            peakOut = juce::jmax (peakOut, std::abs (out[c][i]));
        }
        if (++scopeCount >= scopeStep)
        {
            scopeCount = 0;
            scope[(size_t) scopePos].store (out[0][i], std::memory_order_relaxed);
            scopePos = (scopePos + 1) & 127;
        }
    }
    outLevel.store (peakOut);
}

void MegaphoneAudioProcessor::set (const char* id, float value)
{
    if (auto* param = apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

void MegaphoneAudioProcessor::randomise()
{
    auto& r = dice;
    auto chance = [&r] (float p) { return r.nextFloat() < p; };
    auto range = [&r] (float lo, float hi) { return lo + r.nextFloat() * (hi - lo); };
    const float lo = range (80.0f, 600.0f);

    set (ParamIDs::device, (float) r.nextInt (dev::numDevices));
    set (ParamIDs::loCut, lo);
    set (ParamIDs::hiCut, juce::jmax (lo * 4.0f, range (1800.0f, 8000.0f)));
    set (ParamIDs::body, range (30.0f, 100.0f));
    set (ParamIDs::drive, range (10.0f, 95.0f));
    set (ParamIDs::damage, chance (0.6f) ? 0.0f : range (5.0f, 70.0f));
    set (ParamIDs::squash, range (30.0f, 100.0f));
    set (ParamIDs::noise, chance (0.3f) ? 0.0f : range (5.0f, 60.0f));
    set (ParamIDs::special, chance (0.4f) ? 0.0f : range (10.0f, 90.0f));
    set (ParamIDs::wobble, chance (0.6f) ? 0.0f : range (5.0f, 80.0f));
    set (ParamIDs::breakup, chance (0.6f) ? 0.0f : range (5.0f, 60.0f));
    set (ParamIDs::space, chance (0.5f) ? 0.0f : range (5.0f, 70.0f));
    set (ParamIDs::size, range (5.0f, 100.0f));
    randomised = true;
}

// Program i: device i % 10, row i / 10.
int MegaphoneAudioProcessor::getNumPrograms() { return numPresets; }

const juce::String MegaphoneAudioProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, numPresets) ? presetTable[index % dev::numDevices][index / dev::numDevices].name : "";
}

void MegaphoneAudioProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, numPresets))
        return;

    currentPreset = index;
    randomised = false;
    const auto& p = presetTable[index % dev::numDevices][index / dev::numDevices];
    set (ParamIDs::device, (float) (index % dev::numDevices));
    set (ParamIDs::loCut, p.loCut);
    set (ParamIDs::hiCut, p.hiCut);
    set (ParamIDs::body, p.body);
    set (ParamIDs::drive, p.drive);
    set (ParamIDs::damage, p.damage);
    set (ParamIDs::squash, p.squash);
    set (ParamIDs::noise, p.noise);
    set (ParamIDs::special, p.special);
    set (ParamIDs::wobble, p.wobble);
    set (ParamIDs::breakup, p.breakup);
    set (ParamIDs::space, p.space);
    set (ParamIDs::size, p.size);
    set (ParamIDs::mix, p.mix);
}

void MegaphoneAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    state.setProperty ("random", randomised.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void MegaphoneAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            currentPreset = juce::jlimit (0, numPresets - 1, (int) state.getProperty ("preset", 0));
            randomised = (bool) state.getProperty ("random", false);
            apvts.replaceState (state);
        }
}

juce::AudioProcessorEditor* MegaphoneAudioProcessor::createEditor() { return skazi::withUpdateNotice (new MegaphoneAudioProcessorEditor (*this)); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MegaphoneAudioProcessor(); }
