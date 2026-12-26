// Clinamen — model. SPDX-License-Identifier: GPL-3.0-or-later
#include "Model.h"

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

AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "masterVolume", 1 }, "Master Volume",
                                                       NormalisableRange<float> (MASTER_MIN_DB, 6.0f), MASTER_DEFAULT_DB,
                                                       AudioParameterFloatAttributes().withLabel ("dB")
                                                           .withStringFromValueFunction ([] (float v, int) { return String (v, 1); })));
    return layout;
}

// ---------------------------------------------------------------- to the engine
static double gainOf (float db) { return db <= -60.0f ? 0.0 : std::pow (10.0, db / 20.0); }

/** What the engine knows of a pad, but its circle. */
static PadChange orders (const PadItem& p)
{
    PadChange f;
    f.hx = p.hx; f.hy = p.hy; f.ha = p.ha; f.hm = p.hm;
    f.sample = p.sampleId; f.t0 = p.t0; f.t1 = p.t1;
    f.reverse = p.reverse; f.loopXfade = p.loopXfade; f.muted = p.muted;
    f.vol = gainOf (p.volDb);
    f.src = p.src;
    const auto& s = p.synth;
    f.note = s.note; f.tone = s.tone; f.glide = s.glide; f.bands = s.bands; f.shimmer = s.shimmer;
    f.ringTime = s.ringTime; f.bright = s.bright; f.rate = s.rate;
    f.partials = s.partials; f.harmonic = s.harmonic; f.decay = s.decay; f.attack = s.attack; f.blows = s.blows;
    f.sync = s.sync; f.detune = s.detune;
    return f;
}

Model::Model (Engine& e) : control (e), status (e.status)
{
    formats.registerBasicFormats();
    startScene();
}

Model::~Model() { loader.removeAllJobs (true, 5000); }

/** Until there is a panel (stage 3b): eight pads on their way across the field, with the six sources, to hear them, and their squares spread
    over the plate. The notes, the web's: A minor pentatonic. */
void Model::startScene()
{
    for (auto& s : makeBuiltInSounds()) addToLibrary ({ s.name, {}, std::move (s.sample), {} });
    lastSampleId = library.front()->id;
    for (int k = 0; k < 8; ++k)
    {
        PadItem p;
        p.x = 0.5 + (k % 4 - 1.5) * 0.12;
        p.y = 0.5 + (k / 4 - 0.5) * 0.2;
        p.hx = 0.1 + 0.8 * ((k * 3) % 8) / 7.0;
        p.hy = 0.1 + 0.8 * ((k * 5) % 8) / 7.0;
        p.ha = 0.6 + 2.4 * k;
        p.hm = 12.0 + 5.0 * k;
        p.sampleId = library[(size_t) k % library.size()]->id;
        p.src = (Source) (k % NUM_SOURCES);
        constexpr double NOTES[] = { 45, 52, 57, 60, 64, 67, 69, 72 };
        p.synth.note = NOTES[k];
        createPad (p);
    }
}

EngineParams Model::engineParams() const noexcept
{
    constexpr auto relaxed = std::memory_order_relaxed;
    EngineParams p;
    p.playing = playing.load (relaxed);
    p.aspect = aspect.load (relaxed);
    p.centsStep = centsStep.load (relaxed);
    p.freeze = freeze.load (relaxed);
    p.bounce = bounce.load (relaxed);
    p.plate = DEFAULT_PLATE;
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

void Model::setFreeze (bool on) { freeze = on; notifySettings(); }
void Model::setBounce (bool on) { bounce = on; notifySettings(); }

void Model::setGuides (bool on)
{
    guides = on;
    notifySettings();
    notifyToast (on ? "Pitch grid, ruler and labels shown" : "Pitch grid, ruler and labels hidden");
}

bool Model::readEngine()
{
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
    if (worked)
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
    if ((int) pads.size() >= MAX_PADS) { notifyToast ("Up to " + String (MAX_PADS) + " pads"); return 0; }
    p.slot = 0;
    while (std::any_of (pads.begin(), pads.end(), [&] (const PadItem& o) { return o.slot == p.slot; })) ++p.slot;
    p.id = nextPadId++;
    p.sx = p.sy = 1;
    p.d = 0; p.level = p.phase = 0; p.line.reset(); p.starts = 0; p.given = 0;
    auto f = orders (p);
    f.active = true;
    f.held = 0;
    f.x = p.x; f.y = p.y; f.sx = p.sx; f.sy = p.sy;
    pads.push_back (p);
    control.setPad (p.slot, f);
    notifyPads();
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
            bool any = false;                                  // only what has changed: a sound that is sent again would start again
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
        p.t0 = from.t0; p.t1 = from.t1;
        p.loopXfade = from.loopXfade;
        p.reverse = from.reverse;
        if (all) { p.synth = from.synth; p.volDb = from.volDb; p.ha = from.ha; p.hm = from.hm; }
        if (from.hasSound()) ++p.given;
    });
    if (all)                                                   // the circle goes the way of the handle, also after a bounce
        for (const int id : ids)
        {
            auto* p = getPad (id);
            PadChange f;
            f.sx = p->sx = 1;
            f.sy = p->sy = 1;
            control.setPad (p->slot, f);
        }
    notifyToast ((all ? "Pad " + String (padNumber (fromId)) : "Sound of pad " + String (padNumber (fromId)) + " (" + soundName (from) + ")")
                 + " copied to " + padsText (ids) + ".");
}

void Model::setPadSample (const std::vector<int>& ids, int sampleId)
{
    if (getSample (sampleId) == nullptr) return;
    editPads (ids, [sampleId] (PadItem& p)
    {
        const bool other = p.sampleId != sampleId;
        if (other || p.src != Source::Sample) ++p.given;
        p.src = Source::Sample;
        p.sampleId = sampleId;
        if (other) { p.t0 = 0; p.t1 = 1; }
    });
}

String Model::soundName (const PadItem& p) const
{
    if (p.src != Source::Sample) return sourceName (p.src);
    const auto* s = getSample (p.sampleId);
    return s != nullptr ? s->name : String();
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

bool Model::isAudioFile (const File& f) { return f.hasFileExtension ("wav;aif;aiff;flac;ogg;mp3;m4a;aac"); }

void Model::importAudioFiles (const Array<File>& files, std::vector<int> toPads)
{
    Array<File> audio;
    for (auto& f : files) if (isAudioFile (f)) audio.add (f);
    if (audio.isEmpty()) return;
    ++loading;
    WeakReference<Model> weak (this);
    loader.addJob ([weak, audio, toPads, fmt = &formats]
    {
        auto loaded = std::make_shared<std::vector<Loaded>>();
        auto problems = std::make_shared<Problems>();
        auto* job = ThreadPoolJob::getCurrentThreadPoolJob();
        const auto stopping = [job] { return job != nullptr && job->shouldExit(); };       // the model is being destroyed
        for (auto& f : audio)
        {
            if (stopping()) return;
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
        MessageManager::callAsync ([weak, loaded, problems, toPads]
        {
            if (auto* m = weak.get()) m->onFilesLoaded (std::move (*loaded), *problems, toPads);
        });
    });
}

void Model::onFilesLoaded (std::vector<Loaded> files, const Problems& problems, const std::vector<int>& toPads)
{
    --loading;
    std::vector<int> added;
    for (auto& f : files)
        if (const int id = addToLibrary (std::move (f)); id != 0) added.push_back (id);
        else { notifyToast ("The library is full", true); break; }
    std::vector<int> ids;                                      // the ones that are still there
    for (const int id : toPads) if (getPad (id) != nullptr) ids.push_back (id);
    if (! added.empty())
    {
        const auto& s = *getSample (added.front());
        lastSampleId = s.id;
        setPadSample (ids, s.id);
        String text = "Loaded \"" + s.name + "\" (" + String (s.seconds, 2) + " s)";
        if (! ids.empty()) text << String::fromUTF8 (" \xc2\xb7 on ") << padsText (ids);
        text << ".";
        if (added.size() > 1) text << " " << String (added.size() - 1) << " more in the library.";
        listeners.call ([] (Listener& l) { l.libraryChanged(); });
        notifyToast (text);
    }
    StringArray bad;
    if (! problems.tooLong.isEmpty())  bad.add ("Too long (over " + String (MAX_SAMPLE_MINUTES) + " minutes): " + problems.tooLong.joinIntoString (", "));
    if (! problems.noMemory.isEmpty()) bad.add ("Not enough memory for: " + problems.noMemory.joinIntoString (", "));
    if (! problems.unread.isEmpty())   bad.add ("Could not read: " + problems.unread.joinIntoString (", "));
    if (! bad.isEmpty()) notifyToast (bad.joinIntoString (String::fromUTF8 (" \xc2\xb7 ")), true);
}

} // namespace clinamen
