// Clinamen — engine tests: the C++ engine against the web's, from what plugin/tests/web/make-reference.js saved.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Checks.h"
#include "dsp/BuiltInSounds.h"
#include "dsp/Engine.h"
#include "dsp/PlateShapes.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>

using namespace clinamen;

template <typename T>
static std::vector<T> readRef (const std::string& name)
{
    std::ifstream f (std::string (CLINAMEN_REFERENCE_DIR) + "/" + name, std::ios::binary | std::ios::ate);
    const auto bytes = f ? (size_t) f.tellg() : 0;
    std::vector<T> v (bytes / sizeof (T));
    f.seekg (0);
    f.read (reinterpret_cast<char*> (v.data()), (std::streamsize) (v.size() * sizeof (T)));
    if (v.empty()) check (false, name + " is there");
    return v;
}

static std::string sci (double v)
{
    char s[32];
    std::snprintf (s, sizeof (s), "%.1e", v);
    return s;
}

static const std::vector<BuiltInSound>& sounds()
{
    static const auto s = makeBuiltInSounds();
    return s;
}

/** For each sound its length, and one stretch of 128 in every 32. */
static void soundsTest()
{
    const auto v = readRef<float> ("sounds.ref");
    size_t at = 0;
    double worst = 0;
    bool lengths = true;
    for (const auto& s : sounds())
    {
        const auto& d = s.sample.data;
        lengths = lengths && at < v.size() && (size_t) v[at] == d.size();
        ++at;
        for (size_t i = 0; lengths && i + 128 <= d.size(); i += 128 * 32)
            for (size_t j = 0; j < 128; ++j) worst = std::max (worst, (double) std::abs (d[i + j] - v[at++]));
    }
    check (lengths && at == v.size(), "the six built-in sounds are as long as the web's");
    check (worst < 1e-6, "and the same: at most " + sci (worst) + " away");
}

/** Rows of grid, scale, cents, lo, hi, st, held (NaN: no note yet), the note. */
static void gridTest()
{
    const auto v = readRef<double> ("grid.ref");
    double worst = 0;
    for (size_t i = 0; i + 8 <= v.size(); i += 8)
    {
        const double* r = &v[i];
        const auto held = std::isnan (r[6]) ? std::nullopt : std::optional<double> (r[6]);
        worst = std::max (worst, std::abs (travelPitch ((ixi::PitchGrid) (int) r[0], (int) r[1], r[5], r[3], r[4], r[2], held) - r[7]));
    }
    check (worst < 1e-9, "the note of a circle that travels, as the web's: at most " + sci (worst) + " st away in " + std::to_string (v.size() / 8) + " notes");
}

/** The modes of the plate (m, n, sign, pitch), and then rows of x, y and the 40 of them there. */
static void shapesTest()
{
    const auto v = readRef<double> ("shapes.ref");
    if (v.size() != 4 * PLATE_MODES + 60 * (2 + PLATE_MODES)) { check (false, "shapes.ref is whole"); return; }
    double worst = 0;
    const double* r = v.data();
    for (const auto& mode : plateModes())
    {
        worst = std::max ({ worst, std::abs (mode.m - r[0]), std::abs (mode.n - r[1]), std::abs (mode.sign - r[2]), std::abs (mode.pitch - r[3]) });
        r += 4;
    }
    for (int i = 0; i < 60; ++i, r += 2 + PLATE_MODES)
    {
        const auto here = plateShapes (r[0], r[1]);
        for (int j = 0; j < PLATE_MODES; ++j) worst = std::max (worst, std::abs (here[(size_t) j] - r[2 + j]));
    }
    check (worst < 1e-9, "the 40 modes of the plate and their shapes, as the web's: at most " + sci (worst) + " away");
}

// ---------------------------------------------------------------- scenes
/** The orders of a .scene file (see make-reference.js), sent to an engine at their block. */
struct Scene
{
    double rate = 0;
    int blocks = 0, keep = 1, pads = 0;
    bool plate = false;                                          // and PLATE_STATE
    bool synth = false;                                          // the state has the web's SYNTH_STATE too
    struct Order { int block; std::string text; };
    std::vector<Order> orders;
    size_t next = 0;
    EngineParams params;

    explicit Scene (const std::string& name)
    {
        std::ifstream f (std::string (CLINAMEN_REFERENCE_DIR) + "/" + name + ".scene");
        for (std::string line; std::getline (f, line);)
        {
            std::istringstream in (line);
            std::string word;
            in >> word;
            if (word == "rate") in >> rate;
            else if (word == "blocks") in >> blocks;
            else if (word == "keep") in >> keep;
            else if (word == "pads") in >> pads;
            else if (word == "synth") in >> synth;
            else if (word == "plate") in >> plate;
            else if (! word.empty())
            {
                std::string rest;
                std::getline (in, rest);
                orders.push_back ({ std::stoi (word), rest });
            }
        }
        if (rate <= 0 || blocks <= 0 || orders.empty()) check (false, name + ".scene is there");
    }

    void send (Engine& e, int block)
    {
        for (; next < orders.size() && orders[next].block == block; ++next)
        {
            std::istringstream in (orders[next].text);
            std::string what, key;
            in >> what;
            Command c;
            if (what == "sample")
            {
                size_t number = 0;
                in >> c.index >> number;
                c.type = Command::Type::AddSample;
                c.data = &sounds()[number].sample;
                known (e.push (c), what);
            }
            else if (what == "unsample")
            {
                in >> c.index;
                c.type = Command::Type::RemoveSample;
                known (e.push (c), what);
            }
            else if (what == "pad")
            {
                in >> c.index;
                for (double v; in >> key >> v;) known (field (c.pad, key, v), key);
                known (e.push (c), what);
            }
            else for (double v; in >> key >> v;) known ((what == "set" || what == "params") && setting (key, v), key);
        }
    }

    bool setting (const std::string& k, double v)
    {
        auto& p = params;
        if (k == "playing") p.playing = v > 0;
        else if (k == "bounce") p.bounce = v > 0;
        else if (k == "freeze") p.freeze = v > 0;
        else if (k == "aspect") p.aspect = v;
        else if (k == "speed") p.speed = v;
        else if (k == "reach") p.reach = v;
        else if (k == "vol") p.vol = v;
        else if (k == "grid") p.grid = ixi::pitchGridFromIndex ((int) v);
        else if (k == "scale") p.scale = (int) v;
        else if (k == "centsStep") p.centsStep = v;
        else if (k == "pitchMin") p.pitchMin = v;
        else if (k == "pitchMax") p.pitchMax = v;
        else if (k == "plate") p.plate.amount = v;
        else if (k == "plateSize") p.plate.size = v;
        else if (k == "plateRing") p.plate.ring = v;
        else if (k == "plateDamp") p.plate.damp = v;
        else return false;
        return true;
    }

    static bool field (PadChange& f, const std::string& k, double v)
    {
        if (k == "active") f.active = v > 0;
        else if (k == "held") f.held = (int) v;
        else if (k == "sample") f.sample = (int) v;
        else if (k == "reverse") f.reverse = v > 0;
        else if (k == "loopXfade") f.loopXfade = v > 0;
        else if (k == "muted") f.muted = v > 0;
        else if (k == "src") f.src = (Source) (int) v;
        else if (k == "bands") f.bands = (int) v;
        else if (k == "sync") f.sync = v > 0;
        else
        {
            const std::map<std::string, std::optional<double> PadChange::*> doubles {
                { "x", &PadChange::x }, { "y", &PadChange::y }, { "hx", &PadChange::hx }, { "hy", &PadChange::hy }, { "ha", &PadChange::ha }, { "hm", &PadChange::hm }, { "sx", &PadChange::sx }, { "sy", &PadChange::sy },
                { "tx", &PadChange::tx }, { "ty", &PadChange::ty }, { "t0", &PadChange::t0 }, { "t1", &PadChange::t1 }, { "vol", &PadChange::vol }, { "detune", &PadChange::detune },
                { "note", &PadChange::note }, { "tone", &PadChange::tone }, { "glide", &PadChange::glide }, { "shimmer", &PadChange::shimmer },
                { "ringTime", &PadChange::ringTime }, { "bright", &PadChange::bright }, { "rate", &PadChange::rate }, { "partials", &PadChange::partials },
                { "harmonic", &PadChange::harmonic }, { "decay", &PadChange::decay }, { "attack", &PadChange::attack }, { "blows", &PadChange::blows } };
            const auto it = doubles.find (k);
            if (it == doubles.end()) return false;
            f.*(it->second) = v;
        }
        return true;
    }

    static void known (bool ok, const std::string& what) { if (! ok) check (false, "the scene's \"" + what + "\" reaches the engine"); }
};

/** The same scene in the C++ engine: what comes out and the state of every pad, against what the web gave. */
static void sceneTest (const std::string& name, double rate)
{
    Scene s (name);
    if (std::abs (s.rate - rate) > 0) return;                    // each one was made at its rate
    const auto ref = readRef<float> (name + ".ref");
    const size_t STATE = s.plate ? 20 : s.synth ? 17 : 14;       // the web's STATE, SYNTH_STATE and PLATE_STATE
    const size_t frame = 256 + STATE * (size_t) s.pads + (s.plate ? PLATE_MODES : 0);
    if (ref.size() != frame * (size_t) ((s.blocks + s.keep - 1) / s.keep)) { check (false, name + ".ref is whole"); return; }

    Engine e;
    e.prepare (rate);
    std::array<float, 128> L {}, R {};
    bool finite = true;
    double heard = 0, audio = 0, plate = 0, place = 0, note = 0, level = 0, head = 0;
    int firstBad = -1;
    size_t at = 0;
    for (int b = 0; b < s.blocks; ++b)
    {
        s.send (e, b);
        e.process (L.data(), R.data(), 128, s.params);
        if (b % s.keep != 0) continue;
        const float* r = &ref[at];
        at += frame;
        for (size_t i = 0; i < 128; ++i)
        {
            finite = finite && std::isfinite (L[i]) && std::isfinite (R[i]);          // std::max would let a NaN by
            heard = std::max ({ heard, (double) std::abs (r[i]), (double) std::abs (r[128 + i]) });
            audio = std::max ({ audio, (double) std::abs (L[i] - r[i]), (double) std::abs (R[i] - r[128 + i]) });
        }
        for (int k = 0; k < s.pads; ++k)
        {
            const float* w = r + 256 + STATE * (size_t) k;       // active dying x y sx sy line d prox pg env pos dr starts
            const auto& pd = e.pad (k);
            const auto off = [] (double a, float b2) { return std::abs (a - (double) b2); };
            if (w[0] > 0 || pd.active || w[1] > 0 || pd.dying)
            {
                place = std::max ({ place, off (pd.active ? 1 : 0, w[0]), off (pd.dying ? 1 : 0, w[1]), off (pd.x, w[2]), off (pd.y, w[3]), off (pd.sx, w[4]), off (pd.sy, w[5]) });
                note = std::max (note, off (pd.line, w[6]));
                level = std::max (level, off (pd.prox, w[8]));
            }
            if (s.synth)                                         // src level beat
            {
                place = std::max (place, off ((int) pd.src, w[14]));
                level = std::max (level, off (pd.level, w[15]));
                if (pd.src >= Source::Pluck) level = std::max (level, off (e.beat (k), w[16]));
            }
            if (s.plate)                                         // rings gain rough: relative, they go up to 60
            {
                const auto& pl = e.getPlate();
                plate = std::max ({ plate, off (pl.rings (k) ? 1 : 0, w[17]), off (pl.gain (k), w[18]), off (pl.rub (k), w[19]) / std::max (1.0, (double) w[19]) });
            }
            finite = finite && std::isfinite (pd.level + pd.x + pd.y + pd.line + pd.prox + pd.pg + pd.env + pd.pos);
            level = std::max ({ level, off (pd.pg, w[9]), off (pd.env, w[10]) });
            head = std::max ({ head, off (pd.pos, w[11]), off (pd.dr, w[12]), off (pd.starts, w[13]) });
        }
        if (s.plate)
            for (size_t j = 0; j < (size_t) PLATE_MODES; ++j)
                plate = std::max (plate, (double) std::abs (e.getPlate().levels()[j] - r[256 + STATE * (size_t) s.pads + j]));
        if (firstBad < 0 && (plate > 1e-4 || place > 1e-6 || note > 1e-5 || level > 1e-6 || audio > 1e-6 || head > 0.02)) firstBad = b;
    }
    const std::string where = firstBad < 0 ? "" : "; first at block " + std::to_string (firstBad);
    check (place < 1e-6 && note < 1e-5 && level < 1e-6, name + ": the circles as in the web: at most " + sci (place) + " of the field, " + sci (note) + " st, " + sci (level) + " of level away" + where);
    if (s.plate) check (plate < 1e-4, name + ": the plate rings as the web's: at most " + sci (plate) + " away" + where);
    check (finite && heard > 0.01 && audio < 1e-6 && head < 0.02, name + ": it sounds as the web: at most " + sci (audio) + " away, peak " + sci (heard) + where);
}

void referenceTests (double sampleRate)
{
    soundsTest();
    gridTest();
    shapesTest();
    for (const char* name : { "still", "motion-wrap", "motion-bounce", "held", "grids", "sample", "detune", "loud", "soft", "lines", "spectral", "breath", "pluck", "klang", "changes",
                              "everything-44100", "everything-48000", "everything-96000",
                              "edges-44100", "edges-96000", "sources-44100", "sources-48000", "sources-96000",
                              "plate", "plate-controls", "plate-tails", "plates-44100", "plates-48000", "plates-96000" }) sceneTest (name, sampleRate);
}
