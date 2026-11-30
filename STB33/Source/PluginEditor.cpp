#include "PluginEditor.h"
#include "BinaryData.h"
#include "Presets.h"

using namespace stb33;

namespace
{
    juce::WebBrowserComponent::Options options (std::function<void (const juce::String&, const juce::var&)> on, juce::WebBrowserComponent::ResourceProvider provider)
    {
        using O = juce::WebBrowserComponent::Options;
        auto o = O {}
            .withBackend (O::Backend::webview2)
            .withWinWebView2Options (O::WinWebView2 {}
                                         .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("STB33-WebView2"))
                                         .withBackgroundColour (juce::Colour (0xff1a0303)))
            .withNativeIntegrationEnabled()
            .withKeepPageLoadedWhenBrowserIsHidden()
            .withResourceProvider (std::move (provider));
        for (auto* type : { "ready", "set", "gesture", "sound", "random", "pattern", "run", "panic" })
            o = o.withEventListener (type, [on, t = juce::String (type)] (const juce::var& v) { on (t, v); });
        return o;
    }
    const char* mime (const juce::String& n)
    {
        if (n.endsWith (".html")) return "text/html";
        if (n.endsWith (".png")) return "image/png";
        return "application/octet-stream";
    }
}

Stb33Editor::Stb33Editor (Stb33Processor& p)
    : AudioProcessorEditor (p), proc (p),
      web (options ([this] (const juce::String& t, const juce::var& v) { onEvent (t, v); }, [this] (const juce::String& u) { return resource (u); }))
{
    addAndMakeVisible (web);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
    setResizable (true, true);
    setResizeLimits (600, 380, 2400, 1520);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio (1200.0 / 760.0);
    setSize (1200, 760);
    startTimerHz (30);
}

Stb33Editor::~Stb33Editor()
{
    stopTimer();
    for (auto& id : gestures) if (auto* prm = proc.apvts.getParameter (id)) prm->endChangeGesture();
}

std::optional<juce::WebBrowserComponent::Resource> Stb33Editor::resource (const juce::String& url)
{
    auto name = url.fromLastOccurrenceOf ("/", false, false).upToFirstOccurrenceOf ("?", false, false);
    if (name.isEmpty()) name = "index.html";
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        if (name != BinaryData::originalFilenames[i]) continue;
        int size = 0;
        auto* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
        std::vector<std::byte> bytes ((size_t) size);
        std::memcpy (bytes.data(), data, (size_t) size);
        return juce::WebBrowserComponent::Resource { std::move (bytes), mime (name) };
    }
    return std::nullopt;
}

static float norm (Stb33Processor& p, int i) { return p.apvts.getParameter (paramDefs[(size_t) i].id)->getValue(); }

void Stb33Editor::sendInit()
{
    auto* o = new juce::DynamicObject();
    auto* params = new juce::DynamicObject();
    for (int i = 0; i < NUM_PARAMS; ++i) params->setProperty (paramDefs[(size_t) i].id, lastSent[i] = norm (proc, i));
    o->setProperty ("params", params);
    o->setProperty ("patterns", proc.patternsVar());
    juce::Array<juce::var> list; for (auto& s : soundPresets) list.add (juce::String (s.name));
    o->setProperty ("sounds", list);
    // sequence library: sections of 16-step lines the panel can load into any slot
    juce::Array<juce::var> library;
    auto addSection = [&library] (const char* title, const auto& seqs) {
        auto* sec = new juce::DynamicObject();
        sec->setProperty ("title", title);
        juce::Array<juce::var> items;
        for (auto& s : seqs)
        {
            auto* it = new juce::DynamicObject();
            it->setProperty ("name", juce::String (s.name));
            juce::Array<juce::var> st; for (int x : s.steps) st.add (x);
            it->setProperty ("steps", st);
            items.add (juce::var (it));
        }
        sec->setProperty ("items", items);
        library.add (juce::var (sec));
    };
    addSection ("CLASSIC ACID", classicSeqs);
    addSection ("FACTORY", seqPresets);
    o->setProperty ("library", library);
    o->setProperty ("sound", proc.getCurrentProgram());
    o->setProperty ("soundName", proc.soundName());
    web.emitEventIfBrowserIsVisible ("init", juce::var (o));
    lastName = proc.soundName();
    proc.patternsChanged = false;
    ready = true;
}

void Stb33Editor::sendSound()
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("index", proc.getCurrentProgram());
    o->setProperty ("name", proc.soundName());
    web.emitEventIfBrowserIsVisible ("sound", juce::var (o));
    lastName = proc.soundName();
}

void Stb33Editor::onEvent (const juce::String& type, const juce::var& v)
{
    if (type == "ready") { sendInit(); return; }
    if (type == "set")
    {
        if (auto* obj = v.getDynamicObject())
            for (auto& prop : obj->getProperties())
                if (auto* prm = proc.apvts.getParameter (prop.name.toString()))
                {
                    const bool held = gestures.contains (prop.name.toString());
                    if (! held) prm->beginChangeGesture();
                    prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (float) prop.value));
                    if (! held) prm->endChangeGesture();
                    for (int i = 0; i < NUM_PARAMS; ++i) // the UI already shows it, don't echo
                        if (prop.name.toString() == paramDefs[(size_t) i].id) { lastSent[i] = norm (proc, i); break; }
                }
        return;
    }
    if (type == "gesture")
    {
        const auto id = v["id"].toString();
        auto* prm = proc.apvts.getParameter (id);
        if (prm == nullptr) return;
        if ((bool) v["on"] && ! gestures.contains (id)) { gestures.add (id); prm->beginChangeGesture(); }
        else if (! (bool) v["on"] && gestures.contains (id)) { gestures.removeString (id); prm->endChangeGesture(); }
        return;
    }
    if (type == "sound") { proc.setCurrentProgram ((int) v["index"]); sendSound(); return; }
    if (type == "random") { proc.randomSound(); sendSound(); return; }
    if (type == "pattern")
    {
        if (auto* steps = v["steps"].getArray()) proc.setPattern ((int) v["slot"], *steps, (int) v["len"], v["name"].toString());
        return;
    }
    if (type == "run") { proc.run ((bool) v["on"]); return; }
    if (type == "panic") proc.panic();
}

void Stb33Editor::timerCallback()
{
    {
        bool up = false;
        for (auto* c : getChildren()) // the update banner, not the resize corner or border JUCE adds
            if (c != &web && c->isVisible() && dynamic_cast<juce::ResizableCornerComponent*> (c) == nullptr && dynamic_cast<juce::ResizableBorderComponent*> (c) == nullptr) up = true;
        if (up != bannerUp) { bannerUp = up; resized(); }
    }
    if (! ready) return;

    auto* changed = new juce::DynamicObject();
    bool any = false;
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const float x = norm (proc, i);
        if (x != lastSent[i]) { lastSent[i] = x; changed->setProperty (paramDefs[(size_t) i].id, x); any = true; }
    }
    if (any) web.emitEventIfBrowserIsVisible ("params", juce::var (changed));
    else delete changed;

    if (proc.patternsChanged.exchange (false))
    {
        auto* o = new juce::DynamicObject(); o->setProperty ("list", proc.patternsVar());
        web.emitEventIfBrowserIsVisible ("patterns", juce::var (o));
    }
    if (proc.soundName() != lastName) sendSound();

    auto* t = new juce::DynamicObject();
    t->setProperty ("step", proc.step.load());
    t->setProperty ("running", proc.running.load());
    t->setProperty ("bpm", proc.bpmNow.load());
    t->setProperty ("hostTempo", proc.hostTempo.load());
    t->setProperty ("peak", proc.peak.load());
    web.emitEventIfBrowserIsVisible ("telemetry", juce::var (t));
}
