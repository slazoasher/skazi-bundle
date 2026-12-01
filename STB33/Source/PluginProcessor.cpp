#include "PluginProcessor.h"
#include "Presets.h"
#if ! STB33_NO_EDITOR
 #include "PluginEditor.h"
 #include "../../Common/UpdateNotice.h"
#endif

using namespace stb33;

juce::AudioProcessorValueTreeState::ParameterLayout Stb33Processor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& d : paramDefs)
    {
        juce::NormalisableRange<float> range (d.min, d.max, d.steps > 1 ? 1.0f : 0.0f);
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, 1 }, d.name, range, d.def));
    }
    return l;
}

Stb33Processor::Stb33Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STB33", layout())
{
    for (int i = 0; i < NUM_PARAMS; ++i) raw[(size_t) i] = apvts.getRawParameterValue (paramDefs[(size_t) i].id);
    loadFactoryBank();
    setCurrentProgram (0);
}

void Stb33Processor::loadFactoryBank()
{
    for (int p = 0; p < NumPatterns; ++p)
    {
        for (int s = 0; s < NumSteps; ++s)
            bank.steps[(size_t) p][(size_t) s] = (uint16_t) (p < (int) std::size (seqPresets) && s < 16 ? seqPresets[p].steps[s] : Step {}.pack());
        bank.length[(size_t) p] = 16;
        patNames[(size_t) p] = p < (int) std::size (seqPresets) ? seqPresets[p].name : "EMPTY";
    }
}

int Stb33Processor::getNumPrograms() { return (int) std::size (soundPresets); }

const juce::String Stb33Processor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, getNumPrograms()) ? juce::String (soundPresets[i].name) : juce::String ("RANDOM");
}

juce::String Stb33Processor::soundName() const
{
    return juce::isPositiveAndBelow (soundIndex, (int) std::size (soundPresets)) ? juce::String (soundPresets[soundIndex].name) : juce::String ("RANDOM");
}

static void setParam (juce::AudioProcessorValueTreeState& apvts, const char* id, float realValue)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
}

void Stb33Processor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    soundIndex = i;
    for (int k = 0; k < (int) std::size (soundKeys); ++k) setParam (apvts, soundKeys[k], soundPresets[i].v[k]);
    setParam (apvts, "tune", 0.5f);
}

void Stb33Processor::randomSound()
{
    // ranges that always make a usable acid sound: never a closed filter or a muted amp
    auto r = [this] (float lo, float hi) { return lo + (hi - lo) * rng.nextFloat(); };
    auto maybe = [this, &r] (float chance, float hi) { return rng.nextFloat() < chance ? r (0.05f, hi) : 0.0f; };
    setParam (apvts, "cutoff", r (0.2f, 0.65f));
    setParam (apvts, "reso", r (0.45f, 0.95f));
    setParam (apvts, "envmod", r (0.3f, 0.9f));
    setParam (apvts, "decay", r (0.15f, 0.75f));
    setParam (apvts, "accent", r (0.4f, 0.95f));
    setParam (apvts, "wave", rng.nextBool() ? 0.0f : 1.0f);
    setParam (apvts, "attack", maybe (0.15f, 0.4f));
    setParam (apvts, "ampdecay", r (0.3f, 0.7f));
    setParam (apvts, "sustain", r (0.4f, 1.0f));
    setParam (apvts, "release", maybe (0.5f, 0.35f));
    setParam (apvts, "glide", r (0.2f, 0.7f));
    setParam (apvts, "pglide", maybe (0.2f, 0.4f));
    setParam (apvts, "drive", maybe (0.5f, 0.7f));
    setParam (apvts, "ott", maybe (0.5f, 0.7f));
    setParam (apvts, "delay", maybe (0.3f, 0.4f));
    setParam (apvts, "reverb", maybe (0.4f, 0.5f));
    setParam (apvts, "width", maybe (0.5f, 0.8f));
    setParam (apvts, "volume", 0.62f); // random sounds can get loud: start them a bit lower
    soundIndex = -1;
}

void Stb33Processor::setPattern (int slot, const juce::Array<juce::var>& steps, int length, const juce::String& name)
{
    if (! juce::isPositiveAndBelow (slot, NumPatterns)) return;
    if (name.isNotEmpty()) patNames[(size_t) slot] = name.substring (0, 40);
    for (int s = 0; s < NumSteps; ++s)
        bank.steps[(size_t) slot][(size_t) s] = (uint16_t) juce::jlimit (0, 511, s < steps.size() ? (int) steps[s] : Step {}.pack());
    bank.length[(size_t) slot] = (uint8_t) juce::jlimit (1, NumSteps, length);
}

juce::var Stb33Processor::patternsVar() const
{
    juce::Array<juce::var> list;
    for (int p = 0; p < NumPatterns; ++p)
    {
        auto* o = new juce::DynamicObject();
        juce::Array<juce::var> steps;
        for (int s = 0; s < NumSteps; ++s) steps.add ((int) bank.steps[(size_t) p][(size_t) s].load());
        o->setProperty ("steps", steps);
        o->setProperty ("len", bank.len (p));
        o->setProperty ("name", patNames[(size_t) p]);
        list.add (juce::var (o));
    }
    return list;
}

void Stb33Processor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
}

void Stb33Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    for (int i = 0; i < NUM_PARAMS; ++i) vals[(size_t) i] = raw[(size_t) i]->load();

    Transport t;
    t.bpm = vals[P_bpm];
    bool hostHasTempo = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto b = pos->getBpm(); b && vals[P_sync] > 0.5f) { t.bpm = juce::jlimit (20.0, 999.0, *b); hostHasTempo = true; }
            t.playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition(); q && t.playing) t.ppq = *q;
        }
    if (t.ppq < 0) t.playing = false; // no position: treat as stopped
    bpmNow = t.bpm; hostTempo = hostHasTempo;

    if (panicRequest.exchange (false)) engine.reset();

    buffer.clear();
    float* l = buffer.getWritePointer (0);
    if (buffer.getNumChannels() > 1)
        engine.process (l, buffer.getWritePointer (1), n, midi, t, bank, vals);
    else
    {
        float scratch[512];
        for (int done = 0; done < n;)
        {
            const int m = juce::jmin (512, n - done);
            juce::MidiBuffer part;
            part.addEvents (midi, done, m, -done);
            // each chunk starts where it really sits in the song, or the pattern jumps back every chunk
            Transport tc = t;
            if (tc.ppq >= 0) tc.ppq += done / getSampleRate() * t.bpm / 60.0;
            engine.process (l + done, scratch, m, part, tc, bank, vals);
            for (int i = 0; i < m; ++i) l[done + i] = 0.5f * (l[done + i] + scratch[i]);
            done += m;
        }
    }

    step = engine.playingStep();
    running = engine.isRunning();
    peak = juce::jmax (peak.load() * 0.8f, buffer.getMagnitude (0, n));
}

void Stb33Processor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("sound", soundIndex, nullptr);
    juce::ValueTree pats ("PATTERNS");
    for (int p = 0; p < NumPatterns; ++p)
    {
        juce::StringArray s;
        for (int i = 0; i < NumSteps; ++i) s.add (juce::String (bank.steps[(size_t) p][(size_t) i].load()));
        pats.setProperty ("p" + juce::String (p), s.joinIntoString (","), nullptr);
        pats.setProperty ("l" + juce::String (p), bank.len (p), nullptr);
        pats.setProperty ("n" + juce::String (p), patNames[(size_t) p], nullptr);
    }
    state.removeChild (state.getChildWithName ("PATTERNS"), nullptr);
    state.appendChild (pats, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void Stb33Processor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);
    soundIndex = state.getProperty ("sound", 0);
    if (auto pats = state.getChildWithName ("PATTERNS"); pats.isValid())
        for (int p = 0; p < NumPatterns; ++p)
        {
            juce::StringArray s;
            s.addTokens (pats.getProperty ("p" + juce::String (p)).toString(), ",", "");
            juce::Array<juce::var> steps;
            for (auto& x : s) steps.add (x.getIntValue());
            if (steps.size() == NumSteps) setPattern (p, steps, pats.getProperty ("l" + juce::String (p), 16), pats.getProperty ("n" + juce::String (p)).toString());
        }
    state.removeChild (state.getChildWithName ("PATTERNS"), nullptr);
    apvts.replaceState (state);
    patternsChanged = true;
}

juce::AudioProcessorEditor* Stb33Processor::createEditor()
{
   #if STB33_NO_EDITOR
    return nullptr;
   #else
    return skazi::withUpdateNotice (new Stb33Editor (*this));
   #endif
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Stb33Processor(); }
