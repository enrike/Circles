// Clinamen — the model's sessions and its part of the plugin's state. SPDX-License-Identifier: GPL-3.0-or-later
//
// The format is the web's (`sessionData`, `applySession`, schema 2), so each one opens the files of the other: the samples go by name, and the web
// ignores what it does not know (the path of a sample, activeSample). What the app remembers of its interface is not in the files, only in the plugin's state.
#include "Model.h"

namespace clinamen
{
using namespace juce;

static constexpr const char* SOURCE_IDS[NUM_SOURCES] = { "sample", "lines", "spectral", "breath", "pluck", "klang" };
static constexpr const char* BANDS_IDS[] = { "cont", "scale", "harm" };
static constexpr const char* BUILT_IN = "builtin:";            // the path of a sample that the app makes by itself: no file

/** The settings of the sources in the file: the web's `SYNTH`, with its limits. bands goes by name, and sync is 0 or 1. */
struct SynthKey { const char* key; double Synth::* value; double min, max; };
static const SynthKey SYNTH_KEYS[] = {
    { "note", &Synth::note, 24, 84 },       { "tone", &Synth::tone, 0, 1 },         { "glide", &Synth::glide, 0, 1 },      { "shimmer", &Synth::shimmer, 0, 1 },
    { "ringTime", &Synth::ringTime, 0, 1 }, { "bright", &Synth::bright, 0, 1 },     { "rate", &Synth::rate, 0, 12 },       { "partials", &Synth::partials, 2, 12 },
    { "harmonic", &Synth::harmonic, 0, 1 }, { "decay", &Synth::decay, 0, 1 },       { "attack", &Synth::attack, 0, 1 },    { "blows", &Synth::blows, 0, 12 },
    { "detune", &Synth::detune, 0, 100 },
};

/** The parameters that are numbers in `settings`, with the same name. */
static constexpr const char* NUMBER_SETTINGS[] = { "speed", "reach", "plate", "plateSize", "plateRing", "plateDamp", "pitchMin", "pitchMax" };

static const char* const LINK_LATER = " (they link when you load them)";

static double rounded (double v, int decimals) { const double k = std::pow (10.0, decimals); return std::round (v * k) / k; }

/** A number of the file, within its limits; the fallback when it is something else. */
static double number (const var& v, double lo, double hi, double fallback)
{
    if (! (v.isDouble() || v.isInt() || v.isInt64())) return fallback;
    const double n = (double) v;
    return std::isfinite (n) ? jlimit (lo, hi, n) : fallback;
}

static bool isNumber (const var& v) { return std::isfinite (number (v, -1e300, 1e300, std::numeric_limits<double>::infinity())); }

template <size_t N>
static int indexIn (const char* const (&ids)[N], const var& v)
{
    for (size_t i = 0; i < N; ++i) if (v.toString() == ids[i]) return (int) i;
    return -1;
}

static bool isImage (const var& v)
{
    if (! v.isObject()) return false;
    const auto data = v["data"].toString();
    return v["path"].toString().isNotEmpty() || (data.startsWith ("data:image/") && data.getNumBytesAsUTF8() < 8000000);
}

// ---------------------------------------------------------------- the background image: linked, as the samples; the web's sessions carry a copy, that is kept
var Model::imageToJson() const
{
    auto o = std::make_unique<DynamicObject>();
    if (const auto* link = image.link.getDynamicObject()) for (auto& [key, value] : link->getProperties()) o->setProperty (key, value);
    o->setProperty ("amount", rounded (image.amount, 4));
    o->setProperty ("fit", image.crop ? "crop" : "stretch");
    return var (o.release());
}

void Model::setImage (const var& v, const File& sessionFile)
{
    if (! isImage (v)) { clearImage(); return; }
    String name, path = v["path"].toString();
    const String data = v["data"].toString();
    const auto file = path.isNotEmpty() ? ixi::SessionStore::resolveFile (v, sessionFile, name) : File();
    if (name.isEmpty()) name = v["name"].toString();
    if (name.isEmpty()) name = "image";
    const bool copy = file == File() && data.isNotEmpty();
    if (file != File()) path = file.getFullPathName();         // it may have moved with its session

    ++imageRequest;
    auto o = std::make_unique<DynamicObject>();
    o->setProperty ("name", name);
    if (v.hasProperty ("id")) o->setProperty ("id", v["id"]);
    if (path.isNotEmpty()) o->setProperty ("path", path);
    if (data.isNotEmpty()) o->setProperty ("data", data);
    image.link = var (o.release());
    image.amount = (float) number (v["amount"], 0, 1, ixi::BackImage::kDefaultAmount);
    image.crop = v["fit"].toString() == "crop";
    const String key = copy ? "copy|" + String::toHexString (data.hashCode64()) : file != File() ? imageKeyOf (file) : String();
    if (key.isNotEmpty() && key == imageKey && image.picture.ok()) return;      // the same picture, that is there already
    imageKey = key;
    setPicture ({});
    if (key.isEmpty()) { outcome.image = name; return; }       // the plain colour; the link stays, to be saved again
    readImage ([copy, data, file] { return copy ? ixi::BackImage::unpack (data) : ixi::BackImage::load (file); }, [this, name] (ixi::BackImage::Picture p)
    {
        if (! p.ok()) { notifyToast ("Could not read the background image " + name, true); return; }
        setPicture (std::move (p));
        notifySettings();
    });
}

// ---------------------------------------------------------------- to a file
Model::Circle Model::circleNow (const PadItem& p) const
{
    const auto& s = status.pads[(size_t) p.slot];
    if (! control.isMarkReached() || ! s.active) return { p.x, p.y, p.sx, p.sy };
    return { s.x, s.y, s.sx, s.sy };
}

var Model::toSessionJson() const
{
    auto root = std::make_unique<DynamicObject>();
    root->setProperty ("app", "Clinamen");
    root->setProperty ("schema", 2);
    root->setProperty ("mode", "pads");
    root->setProperty ("version", CLINAMEN_VERSION);

    auto settings = std::make_unique<DynamicObject>();
    for (const auto* id : NUMBER_SETTINGS) settings->setProperty (id, rounded (param (id), 5));
    settings->setProperty ("grid", ixi::kPitchGridIds[(int) ixi::pitchGridFromIndex (roundToInt (param ("pitchGrid")))]);
    settings->setProperty ("scale", ixi::kScales[ixi::clampScale (roundToInt (param ("scale")))].id);
    root->setProperty ("settings", var (settings.release()));
    root->setProperty ("backgroundColor", "#" + background.toDisplayString (false).toLowerCase());
    if (hasImage()) root->setProperty ("image", imageToJson());
    root->setProperty ("vol", rounded (Decibels::decibelsToGain ((double) param ("masterVolume"), (double) MASTER_MIN_DB), 5));
    root->setProperty ("bounce", isBouncing());
    root->setProperty ("freeze", isFrozen());

    // the whole library, and what a session wanted and has not come: one that is still loading, or missing, is not lost by saving again.
    // The names are unique: what is to come will take the place of the one that has its name now
    std::vector<SampleRef> refs;
    const auto addRef = [&refs] (const SampleRef& r)
    {
        if (std::none_of (refs.begin(), refs.end(), [&r] (auto& o) { return o.name == r.name; })) refs.push_back (r);
    };
    for (auto& a : awaited) addRef (a);
    for (auto& p : pads) if (p.pending) addRef (*p.pending);
    for (auto& s : library) addRef ({ s->name, s->path.isNotEmpty() ? s->path : BUILT_IN + s->name });
    Array<var> samples;
    int active = 0;
    const auto* last = getSample (lastSampleId);
    const String activeName = awaitedActive ? awaitedActive->name : last != nullptr ? last->name : String();
    for (auto& r : refs)
    {
        if (r.name == activeName) active = samples.size();
        auto o = std::make_unique<DynamicObject>();
        o->setProperty ("name", r.name);
        if (r.path.isNotEmpty()) o->setProperty ("path", r.path);
        samples.add (var (o.release()));
    }
    root->setProperty ("samples", samples);
    root->setProperty ("activeSample", active);

    Array<var> list;
    for (auto& p : pads)
    {
        auto o = std::make_unique<DynamicObject>();
        o->setProperty ("source", SOURCE_IDS[(size_t) p.src]);
        for (auto& k : SYNTH_KEYS) o->setProperty (k.key, p.synth.*k.value);
        o->setProperty ("bands", BANDS_IDS[(size_t) p.synth.bands]);
        o->setProperty ("sync", p.synth.sync ? 1 : 0);
        const auto* s = getSample (p.sampleId);
        o->setProperty ("sample", s != nullptr ? var (s->name) : p.pending ? var (p.pending->name) : var());
        const auto c = circleNow (p);
        o->setProperty ("hx", rounded (p.hx, 5));
        o->setProperty ("hy", rounded (p.hy, 5));
        o->setProperty ("ha", rounded (p.ha, 4));
        o->setProperty ("hm", rounded (p.hm, 2));
        o->setProperty ("x", rounded (c.x, 5));
        o->setProperty ("y", rounded (c.y, 5));
        o->setProperty ("sx", c.sx < 0 ? -1 : 1);
        o->setProperty ("sy", c.sy < 0 ? -1 : 1);
        o->setProperty ("volDb", rounded (p.volDb, 4));
        o->setProperty ("reverse", p.reverse);
        o->setProperty ("loopXfade", p.loopXfade);
        o->setProperty ("muted", p.muted);
        o->setProperty ("locked", p.locked);
        o->setProperty ("trim", Array<var> { rounded (p.t0, 6), rounded (p.t1, 6) });
        list.add (var (o.release()));
    }
    root->setProperty ("pads", list);
    return var (root.release());
}

// ---------------------------------------------------------------- from a file
void Model::setParams (const std::map<String, float>& to)
{
    for (auto& [id, value] : to)
    {
        auto* p = apvts.getParameter (id);
        const float v = p->convertTo0to1 (value);
        if (approximatelyEqual (p->getValue(), v)) continue;   // the host records only what changes
        p->beginChangeGesture();
        p->setValueNotifyingHost (v);
        p->endChangeGesture();
    }
}

void Model::applySettings (const var& d)
{
    const var g = d["settings"];
    std::map<String, float> to;
    for (auto& def : PARAMS) to[def.id] = def.def;
    for (const auto* id : NUMBER_SETTINGS)
        for (auto& def : PARAMS) if (String (def.id) == id) to[id] = (float) number (g[id], def.min, def.max, def.def);
    if (! g.hasProperty ("plate")) to["plate"] = 0;            // saved before there was a plate
    if (to["pitchMax"] < to["pitchMin"] + 1) { to["pitchMin"] = -12; to["pitchMax"] = 12; }
    to["pitchGrid"] = (float) std::max (0, indexIn (ixi::kPitchGridIds, g["grid"]));
    for (int i = 0; i < ixi::kNumScales; ++i) if (g["scale"].toString() == ixi::kScales[i].id) to["scale"] = (float) i;
    to["bounce"] = (bool) d["bounce"] ? 1.0f : 0.0f;
    to["freeze"] = (bool) d["freeze"] ? 1.0f : 0.0f;
    if (isNumber (d["vol"])) to["masterVolume"] = (float) Decibels::gainToDecibels (number (d["vol"], 0, 2, 0.8), (double) MASTER_MIN_DB);
    else to.erase ("masterVolume");
    setParams (to);
}

int Model::findSample (const SampleRef& r) const
{
    for (auto& s : library)
        if (s->name == r.name && (r.path.isEmpty() || r.path.startsWith (BUILT_IN) == s->path.isEmpty())) return s->id;      // a file is not one that the app makes, with the same name
    return 0;
}

int Model::addBuiltIn (const String& name)
{
    for (auto& s : makeBuiltInSounds())
        if (name == String (s.name)) return addToLibrary ({ s.name, {}, std::move (s.sample), {} });
    return 0;
}

/** In the library, to be loaded from its file (toLoad), or missing. */
Model::Wanted Model::findWanted (SampleRef r, const File& sessionFile, Array<File>& toLoad)
{
    if (r.path.isEmpty() || r.path.startsWith (BUILT_IN))      // the web's have no path
    {
        int id = findSample (r);
        if (id == 0) id = addBuiltIn (r.name);
        if (id != 0) return { r, id };
    }
    auto item = std::make_unique<DynamicObject>();
    item->setProperty ("name", r.name);
    if (! r.path.startsWith (BUILT_IN)) item->setProperty ("path", r.path);
    const auto file = ixi::SessionStore::resolveFile (var (item.release()), sessionFile, r.name);
    if (file == File()) return { r, findSample (r) };
    r.path = file.getFullPathName();
    for (auto& s : library) if (s->path == r.path) return { r, s->id };
    toLoad.addIfNotAlreadyThere (file);
    r.loading = true;
    return { r };
}

/** All of them, fading out. */
void Model::clearPads()
{
    listeners.call ([] (Listener& l) { l.padsReplaced(); });
    for (const auto& p : pads)
    {
        PadChange f;
        f.active = false;
        control.setPad (p.slot, f);
    }
    pads.clear();
    mix.clear();
    nextPadId = 1;                                             // the colours begin again, as in the web
    primaryId = -1;                                            // none selected: the cards act on every pad until one is chosen
    ++padsSerial;
}

void Model::readPads (const var& d, const File& sessionFile)
{
    const bool keepSounds = ! d.hasProperty ("samples");
    std::vector<Wanted> wanted;
    Array<File> toLoad;
    const auto want = [&] (const SampleRef& r) -> Wanted&
    {
        for (auto& w : wanted) if (w.ref.name == r.name) return w;
        wanted.push_back (findWanted (r, sessionFile, toLoad));
        return wanted.back();
    };
    const var samples = d["samples"], list = d["pads"];        // kept while their arrays are walked
    if (const auto* all = samples.getArray())
        for (const auto& s : *all)
        {
            SampleRef r { s["name"].toString(), s["path"].toString() };
            if (r.name.isEmpty()) r.name = r.path.fromLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("\\", false, false);
            if (r.name.isNotEmpty()) want (r);
        }

    const auto before = pads;
    clearPads();
    if (const auto* all = list.getArray())
        for (const auto& q : *all)
        {
            if ((int) pads.size() >= MAX_PADS) break;
            PadItem p;
            p.src = (Source) std::max (0, indexIn (SOURCE_IDS, q["source"]));               // older sessions have no source: their pads play samples
            const Synth def;
            for (auto& k : SYNTH_KEYS) p.synth.*k.value = number (q[k.key], k.min, k.max, def.*k.value);
            p.synth.note = std::round (p.synth.note);
            p.synth.bands = std::max (0, indexIn (BANDS_IDS, q["bands"]));
            p.synth.sync = number (q["sync"], 0, 1, 0) > 0;
            p.hx = number (q["hx"], 0, 1, 0.5);
            p.hy = number (q["hy"], 0, 1, 0.5);
            if (isNumber (q["hm"]))
            {
                p.ha = number (q["ha"], -1e6, 1e6, 0);
                p.hm = number (q["hm"], 0, HANDLE_MAX, 0);
            }
            else                                               // older than the handles: away from the centre, as fast as the original's square at that place
            {
                const double dx = (p.hx - 0.5) * UNITS_H * aspect.load(), dy = (p.hy - 0.5) * UNITS_H;
                p.ha = std::atan2 (dy, dx);
                p.hm = std::min (HANDLE_MAX, std::hypot (dx, dy) * 0.5);
            }
            p.x = number (q["x"], 0, 1, p.hx);
            p.y = number (q["y"], 0, 1, p.hy);
            p.sx = number (q["sx"], -1, 1, 1) < 0 ? -1 : 1;
            p.sy = number (q["sy"], -1, 1, 1) < 0 ? -1 : 1;
            p.volDb = (float) number (q["volDb"], -60, 6, DEFAULT_PAD_DB);
            p.reverse = (bool) q["reverse"];
            p.loopXfade = (bool) (q.hasProperty ("loopXfade") ? q["loopXfade"] : d["settings"]["loopXfade"]);          // once it was one for all
            p.muted = (bool) q["muted"];
            p.locked = (bool) q["locked"];
            if (keepSounds && ! q.hasProperty ("sample"))      // each pad keeps its sample and its region; a new one takes the last sample
            {
                if (pads.size() < before.size())
                {
                    const auto& own = before[pads.size()];
                    p.sampleId = own.sampleId;
                    p.pending = own.pending;
                    p.t0 = own.t0;
                    p.t1 = own.t1;
                }
                if (p.sampleId == 0 && ! p.pending) p.sampleId = getSample (lastSampleId) != nullptr ? lastSampleId : library.empty() ? 0 : library.front()->id;
            }
            else if (const auto name = q["sample"].toString(); name.isNotEmpty())
            {
                auto& w = want ({ name, {} });
                w.used = true;
                p.sampleId = w.id;
                if (w.id == 0) p.pending = w.ref;
            }
            if (const auto* trim = q["trim"].getArray(); trim != nullptr && trim->size() == 2)
            {
                constexpr double MIN_SPAN = 0.01;
                p.t0 = number ((*trim)[0], 0, 1 - MIN_SPAN, 0);
                p.t1 = number ((*trim)[1], p.t0 + MIN_SPAN, 1, 1);
            }
            addPad (p);
        }
    if (! keepSounds)
    {
        awaited.clear();
        awaitedActive.reset();
    }
    for (auto& w : wanted)
        if (w.id == 0)
        {
            awaited.push_back (w.ref);
            if (! w.ref.loading && (w.used || w.ref.path.isNotEmpty())) outcome.missing.add (w.ref.name);
        }
    if (const int i = (int) number (d["activeSample"], -1, 1e6, -1); i >= 0 && i < samples.size())
        for (auto& w : wanted)
            if (w.ref.name == samples[i]["name"].toString())
            {
                if (w.id != 0) lastSampleId = w.id; else awaitedActive = w.ref;
            }
    if (restoring && ! keepSounds)                             // the state has the whole library: what is not in it had been deleted
    {
        std::vector<int> gone;
        for (auto& s : library) if (std::none_of (wanted.begin(), wanted.end(), [&s] (auto& w) { return w.ref.name == s->name; })) gone.push_back (s->id);
        for (const int id : gone) dropSample (id);
    }
    outcome.loading = toLoad.size();
    LoadFor what;
    if (! keepSounds || sessionLoads == 0) ++sessionLoads;     // the ones that the session before was loading are not wanted any more. A preset: they are, its pads wait for them
    what.session = sessionLoads;
    if (! toLoad.isEmpty()) loadFiles (toLoad, what);
}

bool Model::applySessionJson (const var& d, const File& sessionFile)
{
    outcome = {};
    if (! d.isObject()) return false;
    if (! restoring) applySettings (d);
    const auto colour = d["backgroundColor"].toString();
    background = colour.length() == 7 && colour[0] == '#' && colour.substring (1).containsOnly ("0123456789abcdefABCDEF")
                     ? Colour::fromString ("ff" + colour.substring (1)) : Colours::white;
    if (d.hasProperty ("samples") || isImage (d["image"])) setImage (d["image"], sessionFile);
    solo = false;
    if (d["pads"].isArray()) readPads (d, sessionFile);
    else outcome.noPads = true;                                // the web's first version, granular: only its settings
    listeners.call ([] (Listener& l) { l.libraryChanged(); });
    notifyPads();
    notifySettings();
    return true;
}

String Model::selectSession (int index)
{
    bool preset = false;
    {
        const ScopedLock sl (store.lock);
        if (index >= 0 && index < (int) store.sessions.size()) preset = std::next (store.sessions.begin(), index)->second.preset;
    }
    auto text = store.select (index);
    notifySessions();
    if (store.messageIsError || text.isEmpty()) return text;   // nothing was applied
    if (preset) text = "Preset " + text.fromFirstOccurrenceOf (" ", false, false);
    const String dot = String::fromUTF8 (" \xc2\xb7 ");
    text = text.dropLastCharacters (1) + dot;
    if (outcome.noPads) return text + "it is from the granular version: only its settings were applied.";
    text << (int) pads.size() << (pads.size() == 1 ? " pad" : " pads");
    if (outcome.loading > 0) text << dot << "loading " << outcome.loading << (outcome.loading == 1 ? " sample" : " samples");
    if (! outcome.missing.isEmpty()) text << dot << "missing: " << outcome.missing.joinIntoString (", ") << LINK_LATER;
    if (outcome.image.isNotEmpty()) text << dot << "background image not found: " << outcome.image;
    store.messageIsError = ! outcome.missing.isEmpty() || outcome.image.isNotEmpty();
    return text + ".";
}

void Model::newSession()
{
    std::map<String, float> to;
    for (auto& def : PARAMS) if (String (def.id) != "masterVolume") to[def.id] = def.def;
    setParams (to);
    background = Colours::white;
    clearImage();
    solo = false;
    clearPads();
    startPads (false);
    lastSource = Source::Lines;
    lastSynth = {};
    {
        const ScopedLock sl (store.lock);
        store.selected = {};
    }
    notifyPads();
    notifySettings();
    notifySessions();
    notifyToast ("New session: every pad plays Lines");
}

String Model::sessionSound() const
{
    if (const auto* p = primary(); p != nullptr && p->src != Source::Sample) return sourceName (p->src);
    else if (p != nullptr && getSample (p->sampleId) != nullptr) return getSample (p->sampleId)->name;
    return library.empty() ? String ("none") : library.front()->name;
}

// ---------------------------------------------------------------- the plugin's state
ValueTree Model::toValueTree() const
{
    ValueTree v ("MODEL"), cards ("CARDS");
    v.setProperty ("panel", panelShown, nullptr);
    v.setProperty ("guides", guides, nullptr);
    v.setProperty ("sand", sand, nullptr);
    v.setProperty ("padAnimation", padAnimation, nullptr);
    v.setProperty ("padOutline", padOutline, nullptr);
    v.setProperty ("recSource", REC_SOURCE_IDS[(int) recSource()], nullptr);
    v.setProperty ("recStartAt", recorder.startAtDb.load(), nullptr);
    v.setProperty ("recInto", recIntoSelected, nullptr);
    for (int i = 0; i < NUM_REC_SOURCES; ++i) v.setProperty (String ("recGain_") + REC_SOURCE_IDS[i], recorder.gainDb[i].load(), nullptr);
    if (! cardOrder.isEmpty()) cards.setProperty ("order", cardOrder.joinIntoString (","), nullptr);
    for (auto& [name, open] : cardOpen) cards.setProperty (name, open, nullptr);
    v.appendChild (cards, nullptr);
    auto session = toSessionJson();
    if (hasImage())                                            // its Amount and Fit move often; the rest may be big, and goes with the list
    {
        auto o = std::make_unique<DynamicObject>();
        for (const auto* key : { "amount", "fit" }) o->setProperty (key, session["image"][key]);
        session.getDynamicObject()->setProperty ("image", var (o.release()));
    }
    v.setProperty ("session", JSON::toString (session, true), nullptr);
    return v;
}

const String& Model::getListXml() const
{
    std::vector<std::pair<String, var>> now { { store.selected, image.link } };
    {
        const ScopedLock sl (store.lock);
        for (auto& [key, e] : store.sessions) now.push_back ({ key + "\n" + e.file.getFullPathName(), e.data });
    }
    if (! std::equal (now.begin(), now.end(), listSeen.begin(), listSeen.end(), [] (auto& a, auto& b) { return a.first == b.first && a.second.getObject() == b.second.getObject(); }))
    {
        ValueTree v ("LIST");
        store.toState (v);
        if (hasImage()) v.setProperty ("image", JSON::toString (image.link, true), nullptr);
        listXml = v.toXmlString (XmlElement::TextFormat().singleLine().withoutHeader());
        listSeen = std::move (now);
    }
    return listXml;
}

void Model::fromValueTree (const ValueTree& v, const ValueTree& list)
{
    panelShown = v.getProperty ("panel", panelShown);
    guides = v.getProperty ("guides", guides);
    sand = v.getProperty ("sand", sand);
    padAnimation = v.getProperty ("padAnimation", padAnimation);
    padOutline = v.getProperty ("padOutline", padOutline);
    // the numbers come back as text
    const auto db = [&v] (const String& key, float lo, float hi, float fallback)
    {
        const float x = v.hasProperty (key) ? v[key].toString().getFloatValue() : fallback;
        return std::isfinite (x) ? jlimit (lo, hi, x) : fallback;
    };
    if (const int i = indexIn (REC_SOURCE_IDS, v["recSource"]); i >= 0 && ! recorder.isActive()) recorder.source = i;
    recorder.startAtDb = db ("recStartAt", REC_START_OFF, 0, REC_START_OFF);
    recIntoSelected = v.getProperty ("recInto", false);
    for (int i = 0; i < NUM_REC_SOURCES; ++i) recorder.gainDb[i] = db (String ("recGain_") + REC_SOURCE_IDS[i], REC_GAIN_MIN, REC_GAIN_MAX, REC_GAIN_DEFAULTS[i]);
    if (const auto cards = v.getChildWithName ("CARDS"); cards.isValid())
    {
        cardOrder = StringArray::fromTokens (cards.getProperty ("order").toString(), ",", {});
        cardOpen.clear();
        for (int i = 0; i < cards.getNumProperties(); ++i)
            if (const auto name = cards.getPropertyName (i).toString(); name != "order") cardOpen[name] = (bool) cards.getProperty (name);
    }
    store.fromState (list);
    const var session = JSON::parse (v.getProperty ("session").toString());
    if (session["pads"].isArray())
    {
        if (var whole = JSON::parse (list["image"].toString()); whole.isObject())
        {
            if (const auto* look = session["image"].getDynamicObject()) for (auto& [key, value] : look->getProperties()) whole.getDynamicObject()->setProperty (key, value);
            session.getDynamicObject()->setProperty ("image", whole);
        }
        const ScopedValueSetter<bool> svs (restoring, true);
        applySessionJson (session, {});
        StringArray said;
        if (! outcome.missing.isEmpty()) said.add ("Missing: " + outcome.missing.joinIntoString (", ") + LINK_LATER);
        if (outcome.image.isNotEmpty()) said.add ("Background image not found: " + outcome.image);
        if (! said.isEmpty()) notifyToast (said.joinIntoString (String::fromUTF8 (" \xc2\xb7 ")), true);
    }
    else                                                       // from before the sessions
    {
        if (v.hasProperty ("background")) background = Colour::fromString (v["background"].toString()).withAlpha (1.0f);
        notifySettings();
    }
    notifySessions();
}

} // namespace clinamen
