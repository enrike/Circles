// Clinamen — tests of the sessions, the presets and the plugin's state. Part of clinamen_plugin_tests.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "field_tests.h"
#include "PluginProcessor.h"

#include <thread>

using namespace juce;
using namespace clinamen;

namespace
{
struct Told : Model::Listener
{
    explicit Told (Model& m) : model (m) { model.addListener (this); }
    ~Told() override { model.removeListener (this); }
    void toast (const String& s, bool isError) override { last = s; error = isError; }
    void sessionsChanged() override { ++sessions; }
    void padsReplaced() override { ++replaced; }
    Model& model;
    String last;
    bool error = false;
    int sessions = 0, replaced = 0;
};

struct App
{
    std::unique_ptr<ClinamenProcessor> made = std::make_unique<ClinamenProcessor>();      // not on the stack: 150 KB each, and Windows gives 1 MB
    ClinamenProcessor& proc = *made;
    Model& model = proc.model;
    Told told { model };
    App() { proc.prepareToPlay (48000, 512); }

    float run (int blocks)
    {
        AudioBuffer<float> buf (2, 512);
        MidiBuffer midi;
        float peak = 0;
        for (int i = 0; i < blocks; ++i) { proc.processBlock (buf, midi); peak = std::max (peak, buf.getMagnitude (0, 512)); }
        model.control.update();
        model.readEngine();
        return peak;
    }
    MemoryBlock state() { MemoryBlock mb; proc.getStateInformation (mb); return mb; }
    void setState (const MemoryBlock& mb) { proc.setStateInformation (mb.getData(), (int) mb.getSize()); }
    int preset (const String& name) const { return model.store.displayNames().indexOf (name); }
};

String text (const var& v) { return JSON::toString (v, true); }

/** The first thing that is not the same, or nothing. Numbers: to 1e-4, as the files have them. */
String difference (const var& a, const var& b, const StringArray& skip, const String& at = {})
{
    if (const auto* o = a.getDynamicObject())
    {
        const auto* p = b.getDynamicObject();
        if (p == nullptr) return at + ": not an object";
        for (auto& [key, value] : o->getProperties())
            if (! skip.contains (key.toString()))
                if (const auto d = difference (value, p->getProperty (key), skip, at + "." + key.toString()); d.isNotEmpty()) return d;
        for (auto& [key, value] : p->getProperties()) if (! skip.contains (key.toString()) && ! o->hasProperty (key)) return at + "." + key.toString() + ": only in the second";
        return {};
    }
    if (const auto* l = a.getArray())
    {
        if (b.size() != l->size() || ! b.isArray()) return at + ": " + String (l->size()) + " against " + String (b.size());
        for (int i = 0; i < l->size(); ++i) if (const auto d = difference ((*l)[i], b[i], skip, at + "[" + String (i) + "]"); d.isNotEmpty()) return d;
        return {};
    }
    const auto isNumber = [] (const var& v) { return v.isDouble() || v.isInt() || v.isInt64(); };
    const bool same = isNumber (a) && isNumber (b) ? std::abs ((double) a - (double) b) < 1e-4 : a.isVoid() == b.isVoid() && a.isBool() == b.isBool() && a.toString() == b.toString();
    return same ? String() : at + ": " + a.toString() + " against " + b.toString();
}

/** What the web saves after opening the same files: sessions of all its versions (web/make-sessions.js). */
void againstTheWeb (const Check& check, const File& folder)
{
    const var cases = JSON::parse (File (CLINAMEN_REFERENCE).getChildFile ("sessions.json"));
    check (cases.size() >= 15, "there are sessions of the web to open");
    for (int i = 0; i < cases.size(); ++i)
    {
        const var& c = cases[i];
        const String name = c["name"].toString();
        App app;
        check (app.model.store.isSessionObject (c["session"]), "\"" + name + "\", of " + c["session"]["app"].toString() + ", can join the list");
        app.model.aspect = 1.25;
        if (c.hasProperty ("before")) app.model.applySessionJson (c["before"], {});
        app.model.applySessionJson (c["session"], {});
        const var mine = app.model.toSessionJson();
        // of `samples`, ours has also the missing ones, and the paths; id: the web gives a new one to the image every time
        const auto d = difference (c["result"], mine, { "version", "samples", "activeSample", "id" });
        check (d.isEmpty(), "a session of the web, \"" + name + "\": as the web opens it " + d);

        App other;
        other.model.applySessionJson (JSON::parse (text (mine)), {});
        const auto again = difference (mine, other.model.toSessionJson(), {});
        check (again.isEmpty(), "and saved and opened again it is the same " + again);
        if (folder != File()) folder.getChildFile ("session-" + String (i + 1).paddedLeft ('0', 2) + ".json").replaceWithText (JSON::toString (mine));
    }
}

void opening (const Check& check)
{
    App app;
    auto& m = app.model;
    m.playing = true;
    app.run (20);
    const var session = m.toSessionJson();
    m.setSolo (true);
    m.select ([] (const PadItem&) { return true; });
    const auto before = m.pads.front().given;
    check (m.applySessionJson (session, {}) && app.told.replaced == 1, "the field hears that other pads come");
    check (m.pads.front().id == 1 && m.selectedIds().empty() && m.primary() == nullptr && ! m.solo && m.pads.front().given == before, "opened: the colours begin again, none selected, no Solo");
    check (m.isPlaying() && app.run (40) > 0.001f, "it does not stop Play, and it sounds");
    m.playing = false;
    m.applySessionJson (session, {});
    check (! m.isPlaying(), "nor start it");

    // broken files: nothing goes out of its limits, nor to the engine
    const auto bad = JSON::parse (R"({ "app": "Clinamen", "schema": 2, "vol": "loud", "backgroundColor": "red", "image": { "data": "no" }, "samples": 3, "activeSample": 99,
        "settings": { "speed": -5, "reach": 1e300, "pitchMin": 20, "pitchMax": -20, "grid": 7, "scale": null, "plate": true },
        "pads": [ { "hx": 1e999, "hy": -3, "ha": 1e300, "hm": 1e9, "x": "a", "sx": 0, "volDb": 900, "note": 1e12, "partials": -4, "trim": [0.9, 0.2] }, 5, null, { "trim": [1, 1], "source": "piano", "sample": "" } ] })");
    check (m.applySessionJson (bad, {}) && m.pads.size() == 4, "a broken session is opened, with what can be read of it");
    bool inside = true;
    for (auto& p : m.pads)
        inside = inside && p.hx >= 0 && p.hx <= 1 && p.hy >= 0 && p.hy <= 1 && p.x >= 0 && p.x <= 1 && std::isfinite (p.ha) && p.hm <= HANDLE_MAX && p.volDb <= 6 && p.synth.note <= 84
                        && p.synth.partials >= 2 && p.t1 - p.t0 >= 0.0099 && p.t1 <= 1 && (p.sx < -0.5 || p.sx > 0.5);
    check (inside && m.param ("pitchMax") > m.param ("pitchMin") && m.param ("reach") <= 600 && m.background == Colours::white && ! m.hasImage(), "and everything is in its limits");
    m.playing = true;
    const float peak = app.run (60);
    check (std::isfinite (peak) && peak < 1.0f, "and the engine goes on");
    check (! m.applySessionJson (var ("text"), {}) && m.pads.size() == 4, "something else is refused");

    // pads with a sample but no list of samples: neither the web nor the app write it, but a hand may
    const auto by = [] (const String& name) { return JSON::parse (R"({ "pads": [ { "source": "sample", "sample": ")" + name + R"(" } ] })"); };
    m.applySessionJson (by ("bells.wav"), {});
    check (m.library.size() == 6 && m.getSample (m.pads[0].sampleId) != nullptr && m.getSample (m.pads[0].sampleId)->name == "bells.wav", "pads that name a sample, without a list of them: from the library");
    m.applySessionJson (by ("nothing.wav"), {});
    check (m.pads[0].pending && ! m.pads[0].pending->loading, "or it is missing");

    // more than there is room for
    Array<var> many;
    for (int k = 0; k < 50; ++k) many.add (session["pads"][0]);
    auto o = std::make_unique<DynamicObject>();
    o->setProperty ("pads", many);
    const var crowd (o.release());
    m.applySessionJson (crowd, {});
    for (int k = 0; k < 6; ++k) { app.run (1); m.applySessionJson (crowd, {}); }       // again and again, while the ones before still fade out
    app.run (60);
    bool all = (int) m.pads.size() == MAX_PADS;
    for (auto& p : m.pads) all = all && app.proc.engine.status.pads[(size_t) p.slot].active;
    check (all, "32 pads opened again and again: they all get to the engine");
}

void lists (const Check& check)
{
    App app;
    auto& m = app.model;
    auto& store = m.store;
    check (store.displayNames() == StringArray { "1 Calm", "2 Rhythm", "3 Melody", "4 Extreme" } && store.selectedIndex() == -1, "the four presets are in the list, and none is selected");
    m.setPadSample ({ m.pads[1].id }, m.library[2]->id);
    const auto region = [] (Model& mm, int k) { return std::pair (mm.pads[(size_t) k].t0, mm.pads[(size_t) k].t1); };
    m.editPads ({ m.pads[1].id }, [] (PadItem& p) { p.t0 = 0.25; p.t1 = 0.5; });
    const int sound = m.pads[1].sampleId;
    auto picture = std::make_unique<DynamicObject>();
    picture->setProperty ("name", "mine.png");
    picture->setProperty ("path", "/nowhere/mine.png");
    m.setImage (var (picture.release()), {});
    m.playing = true;
    const auto said = m.selectSession (app.preset ("2 Rhythm"));
    check (said == String::fromUTF8 ("Preset \"2 Rhythm\" loaded \xc2\xb7 7 pads.") && ! store.messageIsError, "a preset says its name: " + said);
    check (m.pads[1].sampleId == sound && region (m, 1) == std::pair (0.25, 0.5) && m.imageName() == "mine.png", "the samples, their regions and the image of the user stay");
    for (int i = 0; i < 4; ++i)
    {
        m.selectSession (i);
        check (m.isPlaying(), store.displayNames()[i] + ": Play goes on");
        const float peak = app.run (400);
        check (peak > 0.02f && peak < 1.0f, "it sounds, and under 0 dBFS (" + String (Decibels::gainToDecibels (peak), 1) + ")");
    }

    // the list goes with the state; a preset that was taken off stays off
    store.remove (app.preset ("1 Calm"));
    const File f = File::createTempFile (".json");
    f.replaceWithText (JSON::toString (m.toSessionJson()));
    int index = -1;
    store.importFiles ({ f }, index);
    check (index >= 0 && m.selectSession (index).startsWith ("Session "), "a file joins the list");
    const auto state = app.state();
    App other;
    other.setState (state);
    check (! other.model.store.displayNames().contains ("1 Calm") && other.model.store.displayNames().size() == 4 && other.model.store.selected == f.getFileName() && other.told.sessions > 0,
           "the list and the selected one come back with the state, without the preset that was removed");
    f.deleteFile();
    const auto foreign = File::createTempFile (".json");
    foreign.replaceWithText (R"({ "app": "SpinDrum", "pads": [] })");
    index = -1;
    const auto refused = store.importFiles ({ foreign }, index);
    check (index == -1 && store.messageIsError, "a session of another app is refused: " + refused);
    foreign.deleteFile();

    // new session, and reset to default
    m.editPads ({ m.pads[0].id }, [] (PadItem& p) { p.src = Source::Klang; });
    m.setParam ("masterVolume", -10);
    m.setParam ("speed", 2.5f);
    const auto samples = m.library.size();
    m.newSession();
    bool lines = m.pads.size() == 8;
    for (auto& p : m.pads) lines = lines && p.src == Source::Lines && p.sampleId == 0;
    check (lines && m.pads.front().id == 1 && m.primary() == nullptr, "New session: eight pads with Lines, none selected");
    check (m.library.size() == samples && std::abs (m.param ("masterVolume") + 10) < 0.01f && m.param ("speed") < 2 && ! m.hasImage() && store.selected.isEmpty() && m.isPlaying(),
           "the samples, the volume and Play stay; the settings and the image do not");
    check (! m.isCardOpen ("sess") && ! m.isCardOpen ("smp") && m.isCardOpen ("pad"), "SESSIONS is closed the first time");
    m.resetToDefault();
    check (! m.isCardOpen ("sess"), "and reset to default does not open it");
}

std::unique_ptr<App> handed;                                   // it got its state from another thread: applied in the message loop
var handedSession;

/** What a DAW does: ask for the state, and give it to another one. */
void states (const Check& check)
{
    App app;
    auto& m = app.model;
    m.playing = true;
    m.scrambleVectors();
    m.setParam ("bounce", 1);
    m.setParam ("speed", 3);
    m.editPads ({ m.pads[2].id }, [] (PadItem& p) { p.src = Source::Klang; p.synth.partials = 5; p.volDb = -7.5f; p.muted = true; });
    m.deleteSample (m.library[1]->id);
    m.guides = ! m.guides;
    m.background = Colour (0xff102030);
    m.aspect = 1.7;
    app.proc.editorSize = { 1111, 777 };
    app.run (500);
    App other;
    auto picture = std::make_unique<DynamicObject>();
    picture->setProperty ("name", String::fromUTF8 ("a <picture> & \"more\" \xc3\xb1.png"));
    picture->setProperty ("data", "data:image/png;base64,AAAA");
    m.setImage (var (picture.release()), {});
    const var was = m.toSessionJson();
    const auto state = app.state();
    other.setState (state);
    const auto d = difference (was, other.model.toSessionJson(), {});
    check (d.isEmpty(), "the state brings the pads, the samples, the settings, the image and the places of the circles " + d);
    check (other.model.library.size() == 5 && other.model.guides == m.guides && std::abs (other.model.aspect.load() - 1.7) < 1e-9 && other.proc.editorSize == Point<int> (1111, 777),
           "a sample that was deleted does not come back; the guides, the shape of the field and the window do");
    other.run (1);
    bool there = true;
    for (size_t k = 0; k < m.pads.size(); ++k)
    {
        const auto& s = other.proc.engine.status.pads[(size_t) other.model.pads[k].slot];
        there = there && std::abs (s.x - (float) was["pads"][(int) k]["x"]) < 0.01f && std::abs (s.y - (float) was["pads"][(int) k]["y"]) < 0.01f;
    }
    check (there, "and in the engine they are there too");

    // asked right after it was given, before the engine works again: the new one, not what the engine still says
    const auto now = other.model.toSessionJson();
    other.setState (state);
    const auto e = difference (was, other.model.toSessionJson(), {});
    check (e.isEmpty(), "asked before the engine has it: the one that was given " + e);
    ignoreUnused (now);

    // from another thread, with the message thread busy (it is waiting here): the state that was given is the one that comes back
    handed = std::make_unique<App>();
    handedSession = was;
    MemoryBlock back;
    std::thread host ([&] { handed->setState (state); back = handed->state(); });
    host.join();
    check (back == state, "from the host's thread: what was given is what comes back, before it has been applied");

    // the states of before the sessions (stage 3): only settings
    ValueTree root ("CLINAMENSTATE"), model ("MODEL");
    model.setProperty ("guides", true, nullptr);
    model.setProperty ("background", "ff203040", nullptr);
    root.appendChild (app.proc.apvts.copyState(), nullptr);
    root.appendChild (model, nullptr);
    MemoryBlock old;
    AudioProcessor::copyXmlToBinary (*root.createXml(), old);
    App fourth;
    fourth.setState (old);
    check (fourth.model.pads.size() == 8 && fourth.model.library.size() == 6 && fourth.model.guides && fourth.model.background == Colour (0xff203040) && std::abs (fourth.model.param ("speed") - 3) < 1e-4f && fourth.model.store.displayNames().size() == 4,
           "a state without a session: its settings, and the pads of the start");
}

/** The state is written once a second in the message thread, for the hosts that ask from another one: how long it takes when the list is the same, only told. */
void stateTime()
{
    App app;
    auto& m = app.model;
    const auto ms = [&] { app.state(); const double t = Time::getMillisecondCounterHiRes(); for (int i = 0; i < 5; ++i) app.state(); return String ((Time::getMillisecondCounterHiRes() - t) / 5, 2).toStdString(); };
    std::cout << "         the state as it opens: " << ms() << " ms";
    auto picture = std::make_unique<DynamicObject>();
    picture->setProperty ("name", "big.jpg");
    picture->setProperty ("data", "data:image/jpeg;base64," + String::repeatedString ("AbCdEfGh", 75000));        // 600 KB
    m.setImage (var (picture.release()), {});
    std::cout << "; with an image of 600 KB: " << ms();
    for (int k = 0; k < 8; ++k) m.store.sessions["with image " + String (k) + ".json"] = { File(), JSON::parse (JSON::toString (m.toSessionJson())) };
    std::cout << "; and 8 sessions with one: " << ms() << std::endl;
}

// ---------------------------------------------------------------- the files come from another thread: this needs the message loop
struct Files
{
    File folder;
    std::unique_ptr<App> app, moved;
    MemoryBlock state;
    int step = 0;
};
std::unique_ptr<Files> files;

void wav (const File& f, float dc)
{
    f.deleteFile();
    std::unique_ptr<OutputStream> out = f.createOutputStream();
    WavAudioFormat format;
    auto writer = format.createWriterFor (out, AudioFormatWriterOptions {}.withSampleRate (48000).withNumChannels (1).withBitsPerSample (24));
    AudioBuffer<float> buf (1, 48000);
    FloatVectorOperations::fill (buf.getWritePointer (0), dc, 48000);
    writer->writeFromAudioSampleBuffer (buf, 0, 48000);
}

/** The value of the file that a pad plays, 0 = it has none. */
float plays (App& a, int k)
{
    const auto& p = a.model.pads[(size_t) k];
    const auto* s = p.sampleId != 0 ? a.model.control.findSample (p.sampleId) : nullptr;
    return s != nullptr && ! s->data.empty() ? s->data[100] : 0.0f;
}

var filesSession (const File& folder)
{
    // the first one is there; the second one has moved with the session; the third is nowhere; the fourth is a sound of the app; the fifth is a file with the name of one of them
    auto o = std::make_unique<DynamicObject>();
    Array<var> samples, pads;
    const auto sample = [&] (const String& name, const String& path) { auto s = std::make_unique<DynamicObject>(); s->setProperty ("name", name); s->setProperty ("path", path); samples.add (var (s.release())); };
    sample ("one.wav", folder.getChildFile ("one.wav").getFullPathName());
    sample ("two.wav", "/somewhere/else/two.wav");
    sample ("three.wav", "/somewhere/else/three.wav");
    sample ("wind.wav", "builtin:wind.wav");
    for (auto* name : { "one.wav", "two.wav", "three.wav", "wind.wav" })
    {
        auto p = std::make_unique<DynamicObject>();
        p->setProperty ("source", "sample");
        p->setProperty ("sample", name);
        p->setProperty ("trim", Array<var> { 0.25, 0.5 });
        pads.add (var (p.release()));
    }
    o->setProperty ("app", "Clinamen");
    o->setProperty ("schema", 2);
    o->setProperty ("samples", samples);
    o->setProperty ("activeSample", 1);
    o->setProperty ("pads", pads);
    return var (o.release());
}

bool regionsKept (App& a)
{
    return std::all_of (a.model.pads.begin(), a.model.pads.end(), [] (auto& p) { return std::abs (p.t0 - 0.25) < 1e-9 && std::abs (p.t1 - 0.5) < 1e-9; });
}

void load()
{
    files = std::make_unique<Files>();
    auto& f = *files;
    f.folder = File::createTempFile ("clinamen-sessions");
    f.folder.getChildFile ("away").createDirectory();
    wav (f.folder.getChildFile ("one.wav"), 0.125f);
    wav (f.folder.getChildFile ("two.wav"), 0.25f);
    wav (f.folder.getChildFile ("away/three.wav"), 0.375f);
    wav (f.folder.getChildFile ("away/wind.wav"), 0.5f);
    const auto session = f.folder.getChildFile ("mine.json");
    session.replaceWithText (JSON::toString (filesSession (f.folder)));
    f.app = std::make_unique<App>();
    int index = -1;
    f.app->model.store.importFiles ({ session }, index);
    f.app->told.last = f.app->model.selectSession (index);
    f.state = f.app->state();                                  // asked while they load
}

bool loaded (const Check& check)
{
    auto& f = *files;
    auto& a = *f.app;
    auto& m = a.model;
    if (m.isLoading() || (f.moved != nullptr && f.moved->model.isLoading())) return false;
    const auto near = [] (float x, float y) { return std::abs (x - y) < 1e-3f; };
    switch (f.step++)
    {
        case 0:
        {
            const auto d = difference (handedSession, handed->model.toSessionJson(), {});
            check (d.isEmpty(), "and then the message thread applies it " + d);
            handed.reset();
            check (a.told.last == String::fromUTF8 ("Session \"mine\" loaded \xc2\xb7 4 pads \xc2\xb7 loading 2 samples \xc2\xb7 missing: three.wav (they link when you load them)."), "it says what loads and what is missing: " + a.told.last);
            check (near (plays (a, 0), 0.125f) && near (plays (a, 1), 0.25f) && regionsKept (a), "the samples come from their paths, or from the folder of the session, with their regions");
            check (m.pads[2].pending && ! m.pads[2].pending->loading && m.soundName (m.pads[2]) == "three.wav" && ! m.pads[2].hasSound(), "the pad of the missing one keeps its name");
            check (m.getSample (m.pads[3].sampleId) != nullptr && m.getSample (m.pads[3].sampleId)->path.isEmpty(), "the sounds of the app need no file");
            check (m.library.size() == 8 && m.armedSampleId == 0 && m.getSample (m.lastSampleId)->name == "two.wav", "the samples that were there stay, and none is given to the next pad");
            f.moved = std::make_unique<App>();
            f.moved->setState (f.state);                       // the one that was asked while they loaded
            return false;
        }
        case 1:
        {
            auto& b = *f.moved;
            check (near (plays (b, 0), 0.125f) && near (plays (b, 1), 0.25f) && regionsKept (b), "a state asked while the samples loaded is whole, and knows where they were found");
            check (! b.model.pads[1].pending && b.model.pads[2].pending && b.model.library.size() == 8, "the missing one is still missing");
            check (b.told.error && b.told.last == "Missing: three.wav (they link when you load them)", "and it is told: " + b.told.last);
            const auto again = b.model.toSessionJson();
            check (again["samples"].size() == 9 && again["pads"][2]["sample"].toString() == "three.wav", "saved again, the missing ones are not lost");
            b.model.selectSession (b.preset ("1 Calm"));
            check (b.model.pads[2].pending && near (plays (b, 0), 0.125f), "nor with a preset: each pad keeps its sound, also the one that is missing (guide 5)");
            // the missing one is loaded by hand
            m.importAudioFiles ({ f.folder.getChildFile ("away/three.wav") }, {});
            return false;
        }
        case 2:
            check (near (plays (a, 2), 0.375f) && ! m.pads[2].pending && regionsKept (a), "a missing sample that is loaded links by itself, and its region is kept");
            check (near (plays (a, 0), 0.125f), "and nobody else takes it");
            // a file with the name of a sound of the app takes its place, and it comes back in a new one
            m.importAudioFiles ({ f.folder.getChildFile ("away/wind.wav") }, {});
            return false;
        case 3:
            check (near (plays (a, 3), 0.5f), "a file with the name of a sound of the app takes its place");
            f.moved = std::make_unique<App>();
            f.moved->setState (a.state());
            return false;
        case 4:
            check (near (plays (*f.moved, 3), 0.5f) && near (plays (*f.moved, 2), 0.375f) && f.moved->model.library.size() == m.library.size(), "and the state brings the file, not the sound of the app");
            // one session after another: only the last one counts. A file that the user was loading comes to the library, not to the new pads
            m.select ([] (const PadItem&) { return true; });
            m.importAudioFiles ({ f.folder.getChildFile ("one.wav") }, {});
            m.selectSession (m.store.selectedIndex());
            m.selectSession (a.preset ("1 Calm"));
            m.selectSession (m.store.displayNames().indexOf ("mine"));
            return false;
        default:
            check (m.pads.size() == 4 && near (plays (a, 1), 0.25f) && near (plays (a, 2), 0.375f) && regionsKept (a), "sessions opened one after another while they load: the pads are the ones of the last");
            f.folder.deleteRecursively();
            files.reset();
            return true;
    }
}
} // namespace

void sessionTests (const Check& check, const File& shots)
{
    const auto folder = shots != File() ? shots.getChildFile ("sessions") : File();
    if (folder != File()) folder.createDirectory();
    againstTheWeb (check, folder);
    opening (check);
    lists (check);
    states (check);
    stateTime();
    load();
}
bool sessionTestsDone (const Check& check) { return loaded (check); }
