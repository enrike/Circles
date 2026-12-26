// Clinamen — model. SPDX-License-Identifier: GPL-3.0-or-later
#include "Model.h"
#include "BinaryData.h"

namespace clinamen
{
using namespace juce;

// ---------------------------------------------------------------- texts
String formatPitch (double st, bool cents)
{
    const int c = roundToInt (st * 100);
    return (st > 0 ? "+" : "") + String (st, cents && c % 10 != 0 ? 2 : 1) + " st (" + (c > 0 ? "+" : "") + String (c) + " ct)";
}

String formatPan (double pan)
{
    if (std::abs (pan) < 0.02) return "C (0.00)";
    const String percent (roundToInt (std::abs (pan) * 100));
    return pan < 0 ? "L " + percent + "% (" + String (pan, 2) + ")" : "R " + percent + "% (+" + String (pan, 2) + ")";
}

String noteName (int midi)
{
    static const char* const names[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    return names[((midi % 12) + 12) % 12] + String ((int) std::floor (midi / 12.0) - 1);
}

String sourceName (Source src)
{
    static const char* const names[NUM_SOURCES] = { "Sample", "Lines", "Spectral", "Breath", "Pluck", "Klang" };
    return names[(size_t) src];
}

String formatSpeed (double v)   { return String (v, 2) + String::fromUTF8 ("\xc3\x97"); }
String formatPercent (double v) { return String (roundToInt (v * 100)) + "%"; }
String formatRing (double v)
{
    const double t = 0.08 * std::pow (100.0, v);
    return String (t, t < 1 ? 2 : 1) + " s";
}

AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& d : PARAMS)
    {
        const ParameterID pid (d.id, 1);
        const String id (d.id);
        switch (d.kind)
        {
            case ParamDef::Float:
            {
                NormalisableRange<float> range (d.min, d.max);          // no steps: the sliders move pixel by pixel (guide §3)
                if (id == "reach")                                     // even in ratio: over about 300 nearly every circle sounds already, and that was half of the slider
                    range = { d.min, d.max, [] (float lo, float hi, float t) { return lo * std::pow (hi / lo, t); },
                              [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); } };
                layout.add (std::make_unique<AudioParameterFloat> (pid, d.name, range, d.def,
                    AudioParameterFloatAttributes().withLabel (d.unit).withStringFromValueFunction ([id] (float v, int) -> String
                    {
                        if (id == "masterVolume") return String (v, 1);
                        if (id == "speed") return String (v, 2);
                        if (id == "reach") return String (roundToInt (v));
                        if (id == "plateRing") return formatRing (v);
                        if (id == "plateSize") return formatPercent ((v - PLATE_SIZE_MIN) / (PLATE_SIZE_MAX - PLATE_SIZE_MIN));
                        return formatPercent (v);
                    })));
                break;
            }
            case ParamDef::Int:
                layout.add (std::make_unique<AudioParameterInt> (pid, d.name, (int) d.min, (int) d.max, (int) d.def, AudioParameterIntAttributes().withLabel (d.unit)));
                break;
            case ParamDef::Bool:
                layout.add (std::make_unique<AudioParameterBool> (pid, d.name, d.def > 0.5f));
                break;
            case ParamDef::Choice:
            {
                StringArray names;
                if (id == "scale") for (auto& s : ixi::kScales) names.add (s.name);
                else               for (auto* g : ixi::kPitchGridNames) names.add (g);
                layout.add (std::make_unique<AudioParameterChoice> (pid, d.name, names, (int) d.def));
                break;
            }
        }
    }
    return layout;
}

// ---------------------------------------------------------------- to the engine
static double gainOf (float db) { return db <= -60.0f ? 0.0 : std::pow (10.0, db / 20.0); }

/** What the engine knows of a pad, but its circle and whether it is heard (tellMutes). */
static PadChange orders (const PadItem& p)
{
    PadChange f;
    f.hx = p.hx; f.hy = p.hy; f.ha = p.ha; f.hm = p.hm;
    f.sample = p.sampleId; f.t0 = p.t0; f.t1 = p.t1;
    f.reverse = p.reverse; f.loopXfade = p.loopXfade;
    f.vol = gainOf (p.volDb);
    f.src = p.src;
    const auto& s = p.synth;
    f.note = s.note; f.tone = s.tone; f.glide = s.glide; f.bands = s.bands; f.shimmer = s.shimmer;
    f.ringTime = s.ringTime; f.bright = s.bright; f.rate = s.rate;
    f.partials = s.partials; f.harmonic = s.harmonic; f.decay = s.decay; f.attack = s.attack; f.blows = s.blows;
    f.sync = s.sync; f.detune = s.detune;
    return f;
}

Model::Model (Engine& e, AudioProcessorValueTreeState& a) : control (e), status (e.status), apvts (a)
{
    for (size_t i = 0; i < raw.size(); ++i) raw[i] = apvts.getRawParameterValue (PARAMS[i].id);
    takeParams();
    formats.registerBasicFormats();
    store.snapshot = [this] { return toSessionJson(); };
    store.apply = [this] (const var& data, const File& file) { return applySessionJson (data, file); };
    store.looksValid = [] (const var& v) { return v["pads"].isArray() || v["settings"].isObject(); };       // without pads: the web's first version, granular
    store.olderNames = { "Circles" };
    // the presets (guide §5): their file names are their ids in the saved states, never rename them
    store.addPreset ("1 Calm.json",    BinaryData::_1_Calm_json,    BinaryData::_1_Calm_jsonSize);
    store.addPreset ("2 Rhythm.json",  BinaryData::_2_Rhythm_json,  BinaryData::_2_Rhythm_jsonSize);
    store.addPreset ("3 Melody.json",  BinaryData::_3_Melody_json,  BinaryData::_3_Melody_jsonSize);
    store.addPreset ("4 Extreme.json", BinaryData::_4_Extreme_json, BinaryData::_4_Extreme_jsonSize);
    for (auto& s : makeBuiltInSounds()) addToLibrary ({ s.name, {}, std::move (s.sample), {} });
    lastSampleId = library.front()->id;
    startPads (true);
}

Model::~Model()
{
    recorder.stop();
    loader.removeAllJobs (true, 5000);
}

/** As the web's: eight pads with Lines, together in the middle, and their circles still until somebody pulls a handle. The notes: A minor pentatonic.
    withSamples: each one has already a sound of the library for when Sample is chosen. */
void Model::startPads (bool withSamples)
{
    constexpr double NOTES[] = { 45, 52, 57, 60, 64, 67, 69, 72 };
    for (int k = 0; k < 8; ++k)
    {
        PadItem p;
        placePad (p, k);
        p.x = p.hx;
        p.y = p.hy;
        p.src = Source::Lines;
        p.synth.note = NOTES[k];
        if (withSamples) p.sampleId = library[(size_t) k % library.size()]->id;
        createPad (p);
    }
}

EngineParams Model::engineParams() const noexcept
{
    constexpr auto relaxed = std::memory_order_relaxed;
    const auto get = [this] (std::string_view id) -> double
    {
        size_t i = 0;
        while (id != PARAMS[i].id) ++i;                        // a dozen of them, once per block
        return raw[i]->load (std::memory_order_relaxed);
    };
    EngineParams p;
    p.playing = playing.load (relaxed);
    p.aspect = aspect.load (relaxed);
    p.centsStep = centsStep.load (relaxed);
    p.speed = get ("speed");
    p.reach = get ("reach");
    p.freeze = get ("freeze") >= 0.5;
    p.bounce = get ("bounce") >= 0.5;
    p.plate = { get ("plate"), get ("plateSize"), get ("plateRing"), get ("plateDamp") };
    p.pitchMin = get ("pitchMin");
    p.pitchMax = std::max (get ("pitchMax"), p.pitchMin + 1);  // a host can cross them
    p.grid = ixi::pitchGridFromIndex ((int) std::lround (get ("pitchGrid")));
    p.scale = ixi::clampScale ((int) std::lround (get ("scale")));
    return p;
}

void Model::togglePlay()
{
    playing = ! playing.load();
    if (playing)
        for (auto& p : pads)
            if (p.hasSound() && ! p.isStruck()) ++p.given;
    notifySettings();
}

void Model::setParam (const char* id, float value)
{
    beginParam (id);
    moveParam (id, value);
    endParam (id);
}

void Model::moveParam (const char* id, float value)
{
    auto* p = apvts.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 (value));
    notifySettings();
}

void Model::takeParams() { for (size_t i = 0; i < raw.size(); ++i) seenParams[i] = raw[i]->load (std::memory_order_relaxed); }

void Model::setGuides (bool on)
{
    guides = on;
    notifySettings();
    notifyToast (on ? "Pitch grid, ruler and labels shown" : "Pitch grid, ruler and labels hidden");
}

bool Model::readEngine()
{
    for (size_t i = 0; i < raw.size(); ++i)                    // the host, or a slider of the panel
        if (! exactlyEqual (seenParams[i], raw[i]->load (std::memory_order_relaxed))) { notifySettings(); break; }
    const auto blocks = status.blocks.load (std::memory_order_acquire);
    const double now = Time::getMillisecondCounterHiRes();
    const bool worked = blocks != seenBlocks;
    if (worked) { seenBlocks = blocks; seenAt = now; }
    engineRuns = now - seenAt < 500;
    bool changed = false;
    const auto take = [&changed] (auto& to, auto value)
    {
        if (juce::exactlyEqual (to, (std::remove_reference_t<decltype (to)>) value)) return;
        to = (std::remove_reference_t<decltype (to)>) value;
        changed = true;
    };
    if (worked && control.isMarkReached())                     // before, they are still where they were
        for (auto& p : pads)
        {
            const auto& s = status.pads[(size_t) p.slot];
            if (! s.active) continue;                          // it has not got there yet
            take (p.x, s.x.load()); take (p.y, s.y.load());
            take (p.sx, s.sx.load()); take (p.sy, s.sy.load());
            take (p.d, s.d.load());
            take (p.level, s.level.load()); take (p.phase, s.phase.load());
            take (p.starts, s.starts.load());
            p.line = s.line.load();
        }
    else if (! engineRuns) measureDistances();
    return changed;
}

/** With no audio running nobody moves the circles, but they can be: their sizes are worked out here. */
void Model::measureDistances()
{
    const double w = UNITS_H * aspect.load(), reach = engineParams().reach;
    for (auto& p : pads)
    {
        double nearest = reach;
        for (const auto& o : pads)
            if (o.id != p.id) nearest = std::min (nearest, std::hypot ((p.x - o.x) * w, (p.y - o.y) * UNITS_H));
        p.d = reach - nearest;
    }
}

// ---------------------------------------------------------------- pads
PadItem* Model::getPad (int id)
{
    for (auto& p : pads) if (p.id == id) return &p;
    return nullptr;
}
const PadItem* Model::getPad (int id) const { return const_cast<Model*> (this)->getPad (id); }

int Model::padNumber (int id) const
{
    for (size_t i = 0; i < pads.size(); ++i) if (pads[i].id == id) return (int) i + 1;
    return 0;
}

std::vector<int> Model::selectedIds() const
{
    std::vector<int> ids;
    for (auto& p : pads) if (p.selected) ids.push_back (p.id);
    return ids;
}

int Model::createPad (PadItem p)
{
    p.sx = p.sy = 1;
    const int id = addPad (p);
    if (id != 0) notifyPads();
    return id;
}

int Model::addPad (PadItem p)
{
    if ((int) pads.size() >= MAX_PADS) { notifyToast ("Up to " + String (MAX_PADS) + " pads"); return 0; }
    p.slot = 0;
    while (std::any_of (pads.begin(), pads.end(), [&] (const PadItem& o) { return o.slot == p.slot; })) ++p.slot;
    p.id = nextPadId++;
    p.d = 0; p.level = p.phase = 0; p.line.reset(); p.starts = 0; p.given = 0;
    auto f = orders (p);
    f.active = true;
    f.held = 0;
    f.muted = p.off = p.muted;
    f.x = p.x; f.y = p.y; f.sx = p.sx; f.sy = p.sy;
    pads.push_back (p);
    control.setPad (p.slot, f);
    control.mark();
    return p.id;
}

void Model::removePads (const std::vector<int>& ids)
{
    const auto goes = [&ids] (const PadItem& p) { return std::find (ids.begin(), ids.end(), p.id) != ids.end(); };
    int n = 0;
    for (const auto& p : pads)
        if (goes (p))
        {
            PadChange f;
            f.active = false;
            control.setPad (p.slot, f);
            ++n;
        }
    if (n == 0) return;
    pads.erase (std::remove_if (pads.begin(), pads.end(), goes), pads.end());
    if (getPad (primaryId) == nullptr)
    {
        const auto left = selectedIds();
        primaryId = left.empty() ? -1 : left.front();
    }
    notifyPads();
    notifyToast (n == 1 ? String ("Pad removed") : String (n) + " pads removed");
}

void Model::clonePads (const std::vector<int>& ids, double dx)
{
    std::vector<int> made;
    for (const int id : ids)
    {
        const auto* from = getPad (id);
        if (from == nullptr) continue;
        PadItem c = *from;                                     // a copy: createPad may move the pads in memory
        c.hx = c.x = std::min (1.0, c.hx + dx);
        c.y = c.hy;
        c.locked = c.selected = false;
        const int made1 = createPad (c);
        if (made1 == 0) break;
        made.push_back (made1);
    }
    if (made.empty()) return;
    primaryId = made.back();
    select ([&made] (const PadItem& p) { return std::find (made.begin(), made.end(), p.id) != made.end(); });
}

void Model::editPads (const std::vector<int>& ids, const std::function<void (PadItem&)>& fn)
{
    for (const int id : ids)
        if (auto* p = getPad (id))
        {
            const auto was = orders (*p);
            fn (*p);
            auto f = orders (*p);
            bool any = false;                                  // only what has changed
            PadChange::forEachField (f, was, [&any] (auto& now, const auto& before) { if (now == before) now.reset(); else any = true; });
            if (any) control.setPad (p->slot, f);
        }
    notifyPads();
}

void Model::select (const std::function<bool (const PadItem&)>& which)
{
    for (auto& p : pads) p.selected = which (p);
    const auto* first = getPad (primaryId);
    if (const auto ids = selectedIds(); ! ids.empty() && (first == nullptr || ! first->selected)) primaryId = ids.front();
    notifyPads();
}

void Model::toggleSelected (int id)
{
    auto* p = getPad (id);
    if (p == nullptr) return;
    p->selected = ! p->selected;
    if (p->selected) primaryId = id;
    notifyPads();
}

void Model::holdCircle (int id, double x, double y)
{
    auto* p = getPad (id);
    if (p == nullptr) return;
    constexpr double EDGE = 0.9999;                            // 1 would come back on the other side
    PadChange f;
    f.held = 1;
    f.tx = jlimit (0.0, EDGE, x);
    f.ty = jlimit (0.0, EDGE, y);
    if (! engineRuns) { p->x = *f.tx; p->y = *f.ty; f.x = p->x; f.y = p->y; }      // nothing else moves it
    control.setPad (p->slot, f);
    if (! engineRuns) control.mark();
    notifyPads();
}

void Model::dropCircle (int id)
{
    if (auto* p = getPad (id))
    {
        PadChange f;
        f.held = 2;
        control.setPad (p->slot, f);
    }
}

std::vector<int> Model::soundTargets (int id) const
{
    const auto* p = getPad (id);
    if (p == nullptr) return {};
    return p->selected ? selectedIds() : std::vector<int> { id };
}

/** Its circle goes the way of its handle, also after a bounce. */
void Model::straighten (int id)
{
    auto* p = getPad (id);
    PadChange f;
    f.sx = p->sx = 1;
    f.sy = p->sy = 1;
    control.setPad (p->slot, f);
    control.mark();
}

void Model::copyPad (int fromId, const std::vector<int>& to, bool all)
{
    const auto* found = getPad (fromId);
    if (found == nullptr) return;
    const PadItem from = *found;
    std::vector<int> ids;
    for (const int id : to) if (id != fromId && getPad (id) != nullptr) ids.push_back (id);
    if (ids.empty()) return;
    all = all || ! hasSample (from);
    editPads (ids, [&] (PadItem& p)
    {
        p.src = from.src;
        p.sampleId = from.sampleId;
        p.pending = from.pending;
        p.t0 = from.t0; p.t1 = from.t1;
        p.loopXfade = from.loopXfade;
        p.reverse = from.reverse;
        if (all) { p.synth = from.synth; p.volDb = from.volDb; p.ha = from.ha; p.hm = from.hm; }
        if (from.hasSound()) ++p.given;
    });
    if (all)                                                   // the circle goes the way of the handle, also after a bounce
        for (const int id : ids) straighten (id);
    notifyToast ((all ? "Pad " + String (padNumber (fromId)) : "Sound of pad " + String (padNumber (fromId)) + " (" + soundName (from) + ")")
                 + " copied to " + padsText (ids) + ".");
}

void Model::setPadSample (const std::vector<int>& ids, int sampleId)
{
    if (getSample (sampleId) == nullptr) return;
    lastSource = Source::Sample;
    editPads (ids, [sampleId] (PadItem& p)
    {
        const bool other = p.sampleId != sampleId;
        if (other || p.src != Source::Sample) ++p.given;
        p.src = Source::Sample;
        p.sampleId = sampleId;
        p.pending.reset();
        if (other) { p.t0 = 0; p.t1 = 1; }
    });
}

// ---------------------------------------------------------------- what the panel does
std::vector<int> Model::cardIds() const
{
    auto ids = selectedIds();
    if (ids.empty()) for (auto& p : pads) ids.push_back (p.id);
    return ids;
}

String Model::cardText() const
{
    const auto ids = cardIds();
    return ids.empty() ? String ("NO PADS") : cardIsAll() ? String ("ALL PADS") : ids.size() > 1 ? String (ids.size()) + " PADS" : "PAD #" + String (padNumber (ids.front()));
}

const PadItem* Model::primary() const
{
    if (const auto* p = getPad (primaryId); p != nullptr && p->selected) return p;
    for (auto& p : pads) if (p.selected) return &p;
    return nullptr;
}

void Model::setSolo (bool on)
{
    if (on && ! solo) notifyToast (primary() != nullptr ? "Solo: only the selected pads are heard" : "Solo: select a pad to hear it alone");
    solo = on;
    notifyPads();
}

/** Solo: the engine knows nothing of it, the others are muted there. Their circles go on and count for the size of the ones that are heard. */
void Model::tellMutes()
{
    const bool some = solo && primary() != nullptr;
    for (auto& p : pads)
        if (const bool off = p.muted || (some && ! p.selected); off != p.off)
        {
            PadChange f;
            f.muted = p.off = off;
            control.setPad (p.slot, f);
        }
}

void Model::setSource (Source src)
{
    const auto ids = cardIds();
    lastSource = src;
    if (ids.empty()) return;
    const int sample = getSample (lastSampleId) != nullptr ? lastSampleId : 0;
    editPads (ids, [&] (PadItem& p)
    {
        if (p.src == src) return;
        p.src = src;
        if (src == Source::Sample && p.sampleId == 0 && ! p.pending) { p.sampleId = sample; p.t0 = 0; p.t1 = 1; }
        if (p.hasSound()) ++p.given;
    });
    notifyToast (sourceName (src) + " on " + (cardIsAll() ? String ("every pad") : padsText (ids)) + ".");
}

void Model::setSynth (const std::function<void (Synth&)>& fn)
{
    fn (lastSynth);
    editPads (cardIds(), [&fn] (PadItem& p) { fn (p.synth); });
}

float Model::loudest() const
{
    const auto ids = cardIds();
    float db = ids.empty() ? DEFAULT_PAD_DB : -1000.0f;
    for (const int id : ids) db = std::max (db, getPad (id)->volDb);
    return db;
}

void Model::setVolumes (float db)
{
    const auto ids = cardIds();
    bool same = mix.size() == ids.size();                      // the differences are remembered while nothing else touches these volumes
    for (size_t i = 0; same && i < ids.size(); ++i) same = mix[i].id == ids[i] && exactlyEqual (mix[i].now, getPad (ids[i])->volDb);
    if (! same)
    {
        const float top = loudest();
        mix.clear();
        for (const int id : ids) mix.push_back ({ id, getPad (id)->volDb - top, 0.0f });
    }
    for (auto& m : mix) m.now = std::max (-60.0f, db + m.difference);
    editPads (ids, [this] (PadItem& p) { for (auto& m : mix) if (m.id == p.id) p.volDb = m.now; });
}

constexpr double PAD_GAP = 32.0;                               // units between the pads at the start

/** The original's start: four in a row, around the centre. */
Point<double> Model::clusterPlace (int k) const
{
    return { 0.5 + (k % 4 - 1.5) * PAD_GAP / (UNITS_H * aspect.load()), 0.5 + (k / 4 - 0.5) * PAD_GAP / UNITS_H };
}

/** Together in the middle, with its circle still: its handle already points away from the centre. */
void Model::placePad (PadItem& p, int k)
{
    const auto at = clusterPlace (k);
    p.hx = at.x;
    p.hy = at.y;
    p.ha = std::atan2 ((at.y - 0.5) * UNITS_H, (at.x - 0.5) * UNITS_H * aspect.load());
    p.hm = 0;
}

void Model::sendCircle (int id, double x, double y)
{
    auto* p = getPad (id);
    PadChange f;
    f.x = p->x = x;
    f.y = p->y = y;
    control.setPad (p->slot, f);
    control.mark();
}

void Model::newPad()
{
    auto& random = juce::Random::getSystemRandom();
    const double angle = random.nextDouble() * MathConstants<double>::twoPi, r = PAD_GAP * (1 + random.nextDouble());
    PadItem p;
    p.hx = p.x = 0.5 + std::cos (angle) * r / (UNITS_H * aspect.load());
    p.hy = p.y = 0.5 + std::sin (angle) * r / UNITS_H;
    p.ha = angle;
    p.src = lastSource;
    p.synth = lastSynth;
    p.sampleId = getSample (lastSampleId) != nullptr ? lastSampleId : library.empty() ? 0 : library.front()->id;
    if (const int id = createPad (p); id != 0)
    {
        ++getPad (id)->given;
        selectOnly (id);
    }
}

void Model::resetPositions()
{
    const auto ids = cardIds();
    if (ids.empty()) return;
    for (const int id : ids)
        if (! getPad (id)->locked)
        {
            const auto at = clusterPlace (padNumber (id) - 1);
            editPads ({ id }, [at] (PadItem& p) { p.hx = at.x; p.hy = at.y; });
            sendCircle (id, at.x, at.y);
            straighten (id);
        }
    notifyPads();
    notifyToast ("Pads back together in the middle");
}

std::vector<int> Model::movable()
{
    std::vector<int> ids;
    for (const int id : cardIds()) if (! getPad (id)->locked) ids.push_back (id);
    if (ids.empty()) notifyToast (pads.empty() ? "No pads" : "All those pads are locked");
    return ids;
}

/** Always over the whole field: inside the area of the selection, that area shrank every time. */
void Model::scramble (bool squares, bool circles)
{
    const auto ids = movable();
    if (ids.empty()) return;
    const auto at = [] { return 0.08 + juce::Random::getSystemRandom().nextDouble() * 0.84; };
    if (squares) editPads (ids, [&at] (PadItem& p) { p.hx = at(); p.hy = at(); });
    if (circles) for (const int id : ids) sendCircle (id, at(), at());
    notifyPads();
    notifyToast ((squares && circles ? "Pads and circles" : squares ? "Pads" : "Circles") + String (" scrambled") + String::fromUTF8 (" \xc2\xb7 ")
                 + (primary() != nullptr ? padsText (ids) : "every pad"));
}

/** From slow to three quarters of the longest handle: with all of it, the circles only flash by. */
void Model::scrambleVectors()
{
    const auto ids = movable();
    if (ids.empty()) return;
    auto& random = juce::Random::getSystemRandom();
    editPads (ids, [&random] (PadItem& p)
    {
        p.ha = (random.nextDouble() * 2 - 1) * MathConstants<double>::pi;
        p.hm = HANDLE_MAX * (0.08 + 0.67 * random.nextDouble());
    });
    for (const int id : ids) straighten (id);
    const auto e = engineParams();
    notifyToast ("Vectors scrambled" + String::fromUTF8 (" \xc2\xb7 ") + (primary() != nullptr ? padsText (ids) : "every pad")
                 + (e.freeze ? " (Freeze is on)" : e.speed <= 0 ? " (Speed is 0)" : ""));
}

void Model::resetToDefault()
{
    for (const auto& d : PARAMS) if (String (d.id) != "masterVolume") setParam (d.id, d.def);
    background = Colours::white;
    clearImage();
    solo = false;
    cardOrder.clear();
    for (auto& [name, open] : cardOpen) open = open || isCardOpenAtFirst (name);      // it opens cards, and closes none
    std::vector<int> ids;
    for (auto& p : pads) ids.push_back (p.id);
    editPads (ids, [this] (PadItem& p)
    {
        placePad (p, padNumber (p.id) - 1);
        p.volDb = DEFAULT_PAD_DB;
        p.reverse = p.loopXfade = p.muted = p.locked = false;
    });
    for (const int id : ids)
    {
        sendCircle (id, getPad (id)->hx, getPad (id)->hy);
        straighten (id);
    }
    notifyPads();
    notifySettings();
    notifyToast ("Settings and pad layout back to default");
}

String Model::soundName (const PadItem& p) const
{
    if (p.src != Source::Sample) return sourceName (p.src);
    const auto* s = getSample (p.sampleId);
    return s != nullptr ? s->name : p.pending ? p.pending->name : String();
}

String Model::padsText (const std::vector<int>& ids) const
{
    return ids.size() == 1 ? "pad " + String (padNumber (ids.front())) : String (ids.size()) + " pads";
}

double Model::pitchOf (const PadItem& p) const
{
    const auto e = engineParams();
    const double lo = e.pitchMin, hi = std::max (e.pitchMax, lo + 1);
    return travelPitch (e.grid, e.scale, lo + (1 - p.y) * (hi - lo), lo, hi, e.centsStep, p.line);
}

String Model::describe (const PadItem& p) const
{
    const double st = pitchOf (p);
    const String dot = String::fromUTF8 (" \xc2\xb7 ");
    String note;
    if (p.src != Source::Sample)
    {
        const double m = p.synth.note + st;
        const int n = roundToInt (m), c = roundToInt ((m - n) * 100);
        note = noteName (n) + (c != 0 ? (c > 0 ? " +" : " ") + String (c) + " ct" : String()) + dot;
    }
    return note + formatPitch (st, engineParams().grid == ixi::PitchGrid::Scale) + dot + formatPan (panOf (p));
}

// ---------------------------------------------------------------- the image behind the field
bool Model::isFieldDark() const
{
    const float seen = image.picture.ok() ? image.amount * image.picture.cover : 0.0f;
    return background.getPerceivedBrightness() * (1 - seen) + image.picture.brightness * seen < 0.5f;
}

/** To decode and to scale take a while: in the loader's thread. */
void Model::readImage (std::function<ixi::BackImage::Picture()> read, std::function<void (ixi::BackImage::Picture)> done)
{
    WeakReference<Model> weak (this);
    loader.addJob ([weak, request = ++imageRequest, read = std::move (read), done = std::move (done)]
    {
        MessageManager::callAsync ([weak, request, done, picture = read()]
        {
            if (auto* m = weak.get(); m != nullptr && request == m->imageRequest) done (picture);
        });
    });
}

void Model::setPicture (ixi::BackImage::Picture p)
{
    image.picture = std::move (p);
    ++image.serial;
}

/** Another one when the file changes: a corrected score is read again. */
String Model::imageKeyOf (const File& f)
{
    return f.getFullPathName() + "|" + String (f.getLastModificationTime().toMilliseconds());
}

void Model::loadImage (const File& file)
{
    readImage ([file] { return ixi::BackImage::load (file); }, [this, file, key = imageKeyOf (file)] (ixi::BackImage::Picture p)
    {
        if (! p.ok()) { notifyToast ("Could not read the image " + file.getFileName() + " (PNG or JPG)", true); return; }
        auto o = std::make_unique<DynamicObject>();
        o->setProperty ("name", file.getFileName());
        o->setProperty ("path", file.getFullPathName());
        image.link = var (o.release());                        // Amount and Fit stay
        imageKey = key;
        setPicture (std::move (p));
        notifySettings();
        notifyToast ("Background image: " + file.getFileName());
    });
}

void Model::clearImage()
{
    ++imageRequest;                                            // one that is being read does not come back
    const auto serial = image.serial;
    image = {};
    image.serial = serial + 1;
    imageKey = {};
}

void Model::removeImage()
{
    clearImage();
    notifySettings();
    notifyToast ("Background image removed");
}

// ---------------------------------------------------------------- library
const SampleItem* Model::getSample (int id) const
{
    for (auto& s : library) if (s->id == id) return s.get();
    return nullptr;
}

static std::vector<float> peaksOf (const std::vector<float>& data)
{
    const size_t n = std::min<size_t> (4096, data.size());
    std::vector<float> out (n);
    const double step = n > 0 ? (double) data.size() / (double) n : 0;
    for (size_t b = 0; b < n; ++b)
        for (size_t i = (size_t) ((double) b * step), e = std::min (data.size(), (size_t) ((double) (b + 1) * step)); i < e; ++i)
            out[b] = std::max (out[b], std::abs (data[i]));
    return out;
}

/** A file of the same name takes the place of the one that was there. Its id, or 0 with the library full. */
int Model::addToLibrary (Loaded l)
{
    auto item = std::make_unique<SampleItem>();
    item->name = l.name;
    item->path = l.path;
    item->seconds = (double) l.data.data.size() / l.data.sr;
    item->peaks = l.peaks.empty() ? peaksOf (l.data.data) : std::move (l.peaks);
    const int id = item->id = control.addSample (std::move (l.data));
    if (id == 0) return 0;
    for (auto& s : library)
        if (s->name == item->name)
        {
            const int old = s->id;
            s = std::move (item);
            std::vector<int> users;
            for (auto& p : pads) if (p.sampleId == old) users.push_back (p.id);
            editPads (users, [id] (PadItem& p) { p.sampleId = id; });
            if (lastSampleId == old) lastSampleId = id;
            control.removeSample (old);
            return id;
        }
    library.push_back (std::move (item));
    return id;
}

void Model::linkPending()
{
    std::vector<int> linked;
    for (auto& p : pads) if (p.pending && findSample (*p.pending) != 0) linked.push_back (p.id);
    editPads (linked, [this] (PadItem& p)
    {
        p.sampleId = findSample (*p.pending);
        p.pending.reset();
        if (p.src == Source::Sample) ++p.given;
    });
    awaited.erase (std::remove_if (awaited.begin(), awaited.end(), [this] (auto& a) { return findSample (a) != 0; }), awaited.end());
}

void Model::chooseSample (int id)
{
    const auto* s = getSample (id);
    if (s == nullptr) return;
    lastSampleId = id;
    lastSource = Source::Sample;
    armedSampleId = 0;
    awaitedActive.reset();
    setPadSample (cardIds(), id);
    if (primary() == nullptr) notifyToast (s->name + (pads.empty() ? " goes to the next new pad." : " on every pad."));
}

void Model::dropSample (int id)
{
    const auto it = std::find_if (library.begin(), library.end(), [id] (auto& s) { return s->id == id; });
    if (it == library.end()) return;
    library.erase (it);
    std::vector<int> users;
    for (auto& p : pads) if (p.sampleId == id) users.push_back (p.id);
    editPads (users, [] (PadItem& p) { p.sampleId = 0; });
    control.removeSample (id);
    if (lastSampleId == id) lastSampleId = library.empty() ? 0 : library.front()->id;
    if (armedSampleId == id) armedSampleId = 0;
    listeners.call ([] (Listener& l) { l.libraryChanged(); });
}

void Model::deleteSample (int id)
{
    const auto* s = getSample (id);
    if (s == nullptr) return;
    const String name = s->name;
    dropSample (id);
    notifyToast ("Deleted " + name + " from the library");
}

void Model::deleteAllSamples()
{
    while (! library.empty()) deleteSample (library.back()->id);
    awaited.clear();
    notifyToast ("Library emptied");
}

bool Model::isAudioFile (const File& f) { return f.hasFileExtension ("wav;aif;aiff;flac;ogg;mp3;m4a;aac"); }

void Model::importAudioFiles (const Array<File>& files, std::optional<std::vector<int>> onto)
{
    Array<File> audio;
    for (auto& f : files) if (isAudioFile (f)) audio.add (f);
    if (audio.isEmpty()) return;
    // the pads are fixed now: a selection that changes while the files load does not move the sound
    loadFiles (audio, { std::move (onto), selectedIds(), padsSerial, 0 });
}

void Model::loadFiles (const Array<File>& audio, LoadFor what)
{
    ++loading;
    WeakReference<Model> weak (this);
    loader.addJob ([weak, audio, what, fmt = &formats, wantedNow = &sessionLoads]
    {
        auto loaded = std::make_shared<std::vector<Loaded>>();
        auto problems = std::make_shared<Problems>();
        auto* job = ThreadPoolJob::getCurrentThreadPoolJob();
        const auto stopping = [job] { return job != nullptr && job->shouldExit(); };       // the model is being destroyed
        for (auto& f : audio)
        {
            if (stopping()) return;
            if (what.session != 0 && what.session != wantedNow->load()) break;               // another session has been opened meanwhile
            const std::unique_ptr<AudioFormatReader> reader (fmt->createReaderFor (f));
            if (reader == nullptr || reader->lengthInSamples < 2 || reader->sampleRate <= 0 || reader->numChannels == 0) { problems->unread.add (f.getFileName()); continue; }
            if ((double) reader->lengthInSamples > MAX_SAMPLE_MINUTES * 60.0 * reader->sampleRate) { problems->tooLong.add (f.getFileName()); continue; }
            Loaded l;
            l.name = f.getFileName();
            l.path = f.getFullPathName();
            l.data.sr = reader->sampleRate;
            const int length = (int) reader->lengthInSamples, channels = (int) reader->numChannels;
            bool ok = true;
            try                                                // an exception here would end the app, or the host
            {
                l.data.data.assign ((size_t) length, 0.0f);
                constexpr int PIECE = 1 << 18;                 // in pieces, so that closing does not wait
                AudioBuffer<float> piece (channels, std::min (PIECE, length));
                for (int pos = 0; ok && pos < length; pos += PIECE)
                {
                    if (stopping()) return;
                    const int n = std::min (PIECE, length - pos);
                    ok = reader->read (piece.getArrayOfWritePointers(), channels, pos, n);
                    for (int c = 0; c < channels; ++c)         // mono, as the web
                        FloatVectorOperations::addWithMultiply (l.data.data.data() + pos, piece.getReadPointer (c), 1.0f / (float) channels, n);
                }
                // a file with samples that are not numbers would silence everything
                for (auto& v : l.data.data) if (! std::isfinite (v)) v = 0;
                l.peaks = peaksOf (l.data.data);
            }
            catch (const std::bad_alloc&) { problems->noMemory.add (f.getFileName()); continue; }
            if (ok) loaded->push_back (std::move (l)); else problems->unread.add (f.getFileName());
        }
        MessageManager::callAsync ([weak, loaded, problems, what]
        {
            auto* m = weak.get();
            if (m == nullptr) return;
            --m->loading;
            if (what.session == 0) m->onFilesLoaded (std::move (*loaded), *problems, what);
            else if (what.session == m->sessionLoads.load()) m->onSessionLoaded (std::move (*loaded), *problems);
        });
    });
}

void Model::onFilesLoaded (std::vector<Loaded> files, const Problems& problems, const LoadFor& what)
{
    const auto& onto = what.onto;
    std::vector<int> added;
    for (auto& f : files)
        if (const int id = addToLibrary (std::move (f)); id != 0) added.push_back (id);
        else { notifyToast ("The library is full", true); break; }
    linkPending();
    std::vector<int> ids;                                      // the ones that are still there
    if (what.pads == padsSerial)
        for (const int id : onto ? *onto : what.selected) if (getPad (id) != nullptr) ids.push_back (id);
    if (! added.empty())                                       // the menu of the panel needs them before they are given
        listeners.call ([] (Listener& l) { l.libraryChanged(); });
    const String dot = String::fromUTF8 (" \xc2\xb7 ");
    if (what.recorded) { if (! added.empty()) giveRecording (added.front(), ids, what.limit); }
    else if (added.size() == 1 && ! onto)
    {
        const auto& s = *getSample (added.front());
        lastSampleId = armedSampleId = s.id;
        setPadSample (ids, s.id);
        notifyToast ("Loaded " + s.name + (ids.empty() ? String() : dot + "on " + padsText (ids)) + dot + "the next pad you click takes it too");
    }
    else if (added.size() > 1 && ! onto)
    {
        lastSampleId = added.back();
        size_t k = 0;
        std::vector<int> empty;
        for (auto& p : pads) if (! p.hasSound() && ! (p.pending && p.pending->loading)) empty.push_back (p.id);
        for (const int id : empty) if (k < added.size()) setPadSample ({ id }, added[k++]);
        notifyToast ("Loaded " + String (added.size()) + " samples" + (k > 0 ? dot + String (k) + " given to empty pads" : String()));
    }
    else if (! added.empty())
    {
        const auto& s = *getSample (added.front());
        lastSampleId = s.id;
        setPadSample (ids, s.id);
        String text = "Loaded \"" + s.name + "\" (" + String (s.seconds, 2) + " s)";
        if (! ids.empty()) text << String::fromUTF8 (" \xc2\xb7 on ") << padsText (ids);
        text << ".";
        if (added.size() > 1) text << " " << String (added.size() - 1) << " more in the library.";
        notifyToast (text);
    }
    tellProblems (problems);
}

// ---------------------------------------------------------------- SAMPLING
/** rec-001.wav, rec-002.wav...: after all that are in the folder, in the library, or in a session that misses them (a new one with that name would take their place). */
File Model::nextRecording() const
{
    const auto folder = recordingsDir != File() ? recordingsDir : File::getSpecialLocation (File::userMusicDirectory).getChildFile ("Clinamen").getChildFile ("recordings");
    int last = 0;
    const auto seen = [&last] (const String& name) { if (name.startsWith ("rec-")) last = std::max (last, name.substring (4).getIntValue()); };
    for (const auto& f : folder.findChildFiles (File::findFiles, false, "rec-*")) seen (f.getFileName());
    for (auto& s : library) seen (s->name);
    for (auto& a : awaited) seen (a.name);
    for (auto& p : pads) if (p.pending) seen (p.pending->name);
    return folder.getChildFile ("rec-" + String (last + 1).paddedLeft ('0', 3) + ".wav");
}

void Model::setRecSource (RecSource s)
{
    if (recorder.isActive()) return;
    recorder.source = (int) s;
    notifySettings();
}

void Model::toggleSampling()
{
    if (recorder.isActive()) { stopSampling (false); return; }
    if (recSource() != RecSource::Output && recorder.numInputs() == 0)
    {
        const String none ("No audio input: choose one in Options > Audio/MIDI Settings (in a plugin, give Clinamen an input in the host)");
        if (recSource() != RecSource::InputPlusOutput) { notifyToast (none, true); return; }
        notifyToast (none + ". Only the output is recorded", true);
    }
    String error;
    if (! recorder.start (nextRecording(), error)) notifyToast ("Cannot record: " + error, true);
    notifySettings();
}

void Model::checkSampling() { if (recorder.isActive() && recorder.hasReachedLimit()) stopSampling (true); }

void Model::stopSampling (bool limit)
{
    const bool waiting = recorder.getState() == SampleRecorder::State::Waiting;
    const auto file = recorder.stop();
    if (file != File())
    {
        LoadFor what;
        what.selected = recIntoSelected ? selectedIds() : std::vector<int>();
        what.pads = padsSerial;
        what.recorded = true;
        what.limit = limit;
        loadFiles ({ file }, what);
    }
    else notifyToast (waiting ? "Sampling stopped: nothing reached the Start at level" : "Nothing recorded");
    notifySettings();
}

/** To the selected pads, or to the next one that is clicked. */
void Model::giveRecording (int id, const std::vector<int>& selected, bool limit)
{
    const auto& s = *getSample (id);
    const String dot = String::fromUTF8 (" \xc2\xb7 "), what = s.name + " (" + String (s.seconds, 1) + " s)", end = limit ? dot + "1-minute limit" : String();
    lastSampleId = id;
    if (! selected.empty())
    {
        setPadSample (selected, id);
        notifyToast (what + " on " + padsText (selected) + end);
        return;
    }
    armedSampleId = id;
    notifyToast (what + " added" + dot + "click a pad to give it this sound" + end);
}

/** The samples of a session: nothing is given to anybody but the pads that waited for them. What could not be read stays missing. */
void Model::onSessionLoaded (std::vector<Loaded> files, const Problems& problems)
{
    for (auto& f : files)
        if (addToLibrary (std::move (f)) == 0) { notifyToast ("The library is full", true); break; }
    linkPending();
    for (auto& p : pads) if (p.pending) p.pending->loading = false;
    if (awaitedActive)
        if (const int id = findSample (*awaitedActive); id != 0) { lastSampleId = id; awaitedActive.reset(); }
    listeners.call ([] (Listener& l) { l.libraryChanged(); });
    notifyPads();
    tellProblems (problems);
}

void Model::tellProblems (const Problems& problems)
{
    StringArray bad;
    if (! problems.tooLong.isEmpty())  bad.add ("Too long (over " + String (MAX_SAMPLE_MINUTES) + " minutes): " + problems.tooLong.joinIntoString (", "));
    if (! problems.noMemory.isEmpty()) bad.add ("Not enough memory for: " + problems.noMemory.joinIntoString (", "));
    if (! problems.unread.isEmpty())   bad.add ("Could not read: " + problems.unread.joinIntoString (", "));
    if (! bad.isEmpty()) notifyToast (bad.joinIntoString (String::fromUTF8 (" \xc2\xb7 ")), true);
}

} // namespace clinamen
