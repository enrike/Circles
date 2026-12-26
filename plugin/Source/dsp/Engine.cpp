// Clinamen — the engine. SPDX-License-Identifier: GPL-3.0-or-later
#include "Engine.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace clinamen
{

static constexpr double PI = 3.14159265358979323846;
static constexpr double HELD_GLIDE = 0.015;     // seconds: a circle held by hand follows it without steps
static constexpr double DEAD = 1e-3;            // -60 dB: a removed pad is silent
static constexpr int SUB_BLOCK = 32;            // the other sources work in pieces of 32 inside the 128: their pitch and their blows are that fine
static constexpr double BIRTH = 0.8;            // seconds that a new circle takes to grow
static bool same (double a, double b) { return ! (a < b || a > b); }   // exactly: what has settled is a copy of its target

/** The first sample of its region and the one after the last. */
static std::pair<int, int> region (const Pad& pd, int len) noexcept
{
    const int a = std::max (0, std::min (len - 2, (int) std::floor (pd.t0 * len)));
    return { a, std::max (a + 2, std::min (len, (int) std::floor (pd.t1 * len))) };
}

Engine::Engine()
{
    for (auto& b : bands) b.seed (random);              // before anyone else asks for a number, as in the web
}

void Engine::prepare (double sampleRate)
{
    sr = sampleRate;
    fadeStep = 1.0 / (0.03 * sr);
    envStep = 1.0 / (0.008 * sr);                       // 8 ms in when a pad's sound (re)starts
    cutStep = 1.0 / (0.01 * sr);                        // 10 ms out, before a change that would cut it
    smooth = 1.0 - std::exp (-1.0 / (0.02 * sr));       // circle -> volume and pan, ~20 ms
    volSmooth = 1.0 - std::exp (-1.0 / (0.015 * sr));   // master, 15 ms (guide §6)
    gain = 0.0;
    vol = -1.0;
    limiter.prepare (sr);
    pluck.prepare (sr);
    plate.prepare (sr);
    plateOn = false;
    used = QUANTUM;
    clock = -1.0;
    for (int k = 0; k < MAX_PADS; ++k)
    {
        auto& pd = pads[(size_t) k];
        pd.env = pd.pg = pd.gl = pd.gr = pd.level = 0.0;
        lines[(size_t) k].prepare (sr);
        bands[(size_t) k].prepare (sr);
        blows[(size_t) k].prepare (sr);
        klang[(size_t) k].prepare (sr);
        freeSynth (k);
        settle (k, true);                               // nothing sounds: what waited comes now
    }
}

void Engine::process (float* outL, float* outR, int n, const EngineParams& params) noexcept
{
    p = params;
    for (int done = 0; done < n;)
    {
        if (used == QUANTUM) { quantum(); used = 0; }
        const int m = std::min (n - done, QUANTUM - used);
        std::copy_n (L.data() + used, m, outL + done);
        std::copy_n (R.data() + used, m, outR + done);
        used += m;
        done += m;
    }
    publish();
}

void Engine::publish() noexcept
{
    constexpr auto relaxed = std::memory_order_relaxed;
    for (size_t j = 0; j < (size_t) PLATE_MODES; ++j) status.plate[j].store (plateOn ? plate.levels()[j] : 0.0f, relaxed);
    for (int k = 0; k < MAX_PADS; ++k)
    {
        const auto& pd = pads[(size_t) k];
        auto& s = status.pads[(size_t) k];
        s.active.store (pd.active || pd.next, relaxed);
        if (pd.next)                                    // a new pad that waits for its slot: already where it will be, silent
        {
            s.x.store ((float) pd.next->x.value_or (pd.x), relaxed);
            s.y.store ((float) pd.next->y.value_or (pd.y), relaxed);
            s.sx.store ((float) pd.next->sx.value_or (1), relaxed);
            s.sy.store ((float) pd.next->sy.value_or (1), relaxed);
            s.d.store (0.0f, relaxed);
            s.level.store (0.0f, relaxed);
            continue;
        }
        if (! pd.active) continue;
        s.x.store ((float) pd.x, relaxed);
        s.y.store ((float) pd.y, relaxed);
        s.d.store ((float) pd.d, relaxed);
        s.level.store ((float) (pd.src == Source::Sample ? pd.pg : pd.level), relaxed);
        s.line.store ((float) pd.line, relaxed);
        s.sx.store ((float) pd.sx, relaxed);
        s.sy.store ((float) pd.sy, relaxed);
        s.starts.store (pd.starts, relaxed);
        double phase = 0;
        if (const auto* sample = findSample (pd.sample); pd.src == Source::Sample && sample != nullptr && sample->data.size() >= 2 && pd.pos >= 0)
        {
            const auto [a, b] = region (pd, (int) sample->data.size());
            phase = (pd.pos - a) / std::max (1, b - a);
        }
        if (pd.src >= Source::Pluck) phase = beat (k);
        s.phase.store ((float) phase, relaxed);
    }
    status.taken.store (commands.taken(), std::memory_order_release);
    status.blocks.fetch_add (1, std::memory_order_release);
}

double Engine::beat (int slot) const noexcept
{
    const auto& pd = pads[(size_t) slot];
    return p.playing ? blows[(size_t) slot].beat (pd.src == Source::Klang ? pd.blows : pd.rate) : -1.0;
}

void Engine::quantum() noexcept
{
    for (Command c; commands.pop (c);) handle (c);
    move (QUANTUM / sr);
    plateOn = plate.isOn (p.plate);
    if (plate.isRinging() && (! plateOn || (! p.playing && same (gain, 0.0)))) plate.clear();
    if (plateOn) plate.begin (p.plate);
    if (numRemoved > 0) sweep();
    L.fill (0.0f);
    R.fill (0.0f);
    clock = ! p.playing ? -1.0 : std::max (0.0, clock);
    for (int k = 0; k < MAX_PADS; ++k)
    {
        settle (k, false);
        auto& pd = pads[(size_t) k];
        if (! pd.active && ! pd.dying) continue;
        if (pd.src == Source::Sample) samplePad (k);
        else synthPad (k);
    }
    if (p.playing) clock += QUANTUM;
    if (plateOn) plate.end (L.data(), R.data());
    master();
    if (p.playing || gain > 0 || ! limiter.empty()) limiter.process (L.data(), R.data(), QUANTUM);   // stopped: until its 3 ms are out
}

// ---------------------------------------------------------------- commands
void Engine::handle (const Command& c) noexcept
{
    switch (c.type)
    {
        case Command::Type::SetPad:
            if (c.index >= 0 && c.index < MAX_PADS) setPad (c.index, c.pad);
            break;
        case Command::Type::AddSample:
            if (numSamples < MAX_SAMPLES) samples[(size_t) numSamples++] = { c.index, c.data, false };
            break;
        case Command::Type::RemoveSample:
            for (int i = 0; i < numSamples; ++i)
                if (auto& s = samples[(size_t) i]; s.id == c.index && ! s.removed) { s.removed = true; ++numRemoved; }
            break;
    }
}

/** A removed sample leaves when no pad sounds with it any more. */
void Engine::sweep() noexcept
{
    for (int i = numSamples; --i >= 0 && numRemoved > 0;)
    {
        auto& s = samples[(size_t) i];
        if (! s.removed) continue;
        bool wanted = false;
        for (const auto& pd : pads) wanted = wanted || ((pd.active || pd.dying) && pd.sample == s.id);
        if (wanted || ! released.push (s.id)) continue;
        s = samples[(size_t) --numSamples];
        --numRemoved;
    }
}

const SampleData* Engine::findSample (int id) const noexcept
{
    for (int i = 0; i < numSamples; ++i) if (samples[(size_t) i].id == id) return samples[(size_t) i].data;
    return nullptr;
}

void Engine::setPad (int slot, const PadChange& f) noexcept
{
    auto& pd = pads[(size_t) slot];
    const auto merge = [] (std::optional<PadChange>& to, const PadChange& c) { if (to) to->merge (c); else to = c; };
    const auto apply = [&pd] (const PadChange& c)
    {
        PadChange::forEachField (pd, c, [] (auto& to, const auto& from) { if (from) to = *from; });
        if ((c.ha || c.hm) && ! c.sx) pd.sx = pd.sy = 1;                         // a new heading
    };
    const bool removes = f.active == false;
    if (pd.dying)                                                               // still fading out: a new pad in its slot waits for the end (< 0.1 s)
    {
        if (removes) pd.next.reset();
        else if (pd.next || f.active) merge (pd.next, f);
        return;
    }
    if (removes && pd.active && pd.pg > DEAD) { pd.active = false; pd.dying = true; return; }
    if (pd.active && ! removes && (pd.hold || (pd.pg > DEAD && pd.env > 0 && cuts (pd, f))))
    {
        PadChange now = f, later;                                               // what would cut the sound waits until it has faded out
        std::swap (now.src, later.src);
        std::swap (now.sample, later.sample);
        std::swap (now.reverse, later.reverse);
        std::swap (now.t0, later.t0);
        std::swap (now.t1, later.t1);
        merge (pd.hold, later);
        apply (now);
        return;
    }
    if (removes) pd.hold.reset();
    const bool wasActive = pd.active;
    const int oldSample = pd.sample;
    const auto oldSource = pd.src;
    apply (f);
    const bool added = pd.active && ! wasActive;
    if (pd.sample != oldSample || added) restart (pd);
    if (added)
    {
        takeLine (pd, {});                                                      // its first note, the nearest
        pd.born = p.playing ? 0 : 1;                                            // added while it plays: its circle grows from nothing
    }
    if (pd.src != oldSource || pd.active != wasActive) { freeSynth (slot); pd.env = 0; }
    if (f.reverse) pd.env = 0;                                                  // softly again after a turn
}

/** Another source or sample, the other way round, or a region that leaves the playhead out: the wave would jump. */
bool Engine::cuts (const Pad& pd, const PadChange& f) const noexcept
{
    if (f.src && *f.src != pd.src) return true;
    if (pd.src != Source::Sample) return false;
    if ((f.sample && *f.sample != pd.sample) || (f.reverse && *f.reverse != pd.reverse)) return true;
    const auto* s = findSample (pd.sample);
    if (s == nullptr || (! f.t0 && ! f.t1)) return false;
    const double n = (double) s->data.size(), a = f.t0.value_or (pd.t0) * n, b = f.t1.value_or (pd.t1) * n;
    return pd.pos < std::floor (a) || pd.pos >= std::floor (b) - 1;
}

bool Engine::audible (const Pad& pd) const noexcept { return pd.pg > DEAD && (pd.src != Source::Sample || findSample (pd.sample) != nullptr); }

/** Faded out, or nothing to hear: a removed pad leaves its slot, and what waited comes in. */
void Engine::settle (int slot, bool now) noexcept
{
    auto& pd = pads[(size_t) slot];
    if (pd.dying)
    {
        if (! now && audible (pd)) return;
        const auto next = pd.next;
        pd.dying = false;
        pd.next.reset();
        pd.hold.reset();
        pd.pg = pd.level = pd.env = 0;
        freeSynth (slot);
        if (next) setPad (slot, *next);
    }
    else if (pd.hold)
    {
        if (! now && pd.env > 0 && audible (pd)) return;
        const auto change = *pd.hold;
        pd.hold.reset();
        pd.env = 0;
        setPad (slot, change);
    }
}

void Engine::restart (Pad& pd) const noexcept
{
    pd.pos = -1;
    pd.env = 0;
    ++pd.starts;
}

// ---------------------------------------------------------------- motion
void Engine::takeLine (Pad& pd, std::optional<double> held) const noexcept
{
    const double lo = p.pitchMin, hi = std::max (p.pitchMax, lo + 1);
    pd.line = travelPitch (p.grid, p.scale, lo + (1 - pd.y) * (hi - lo), lo, hi, p.centsStep, held);
}

void Engine::move (double dt) noexcept
{
    const double W = UNITS_H * p.aspect, H = UNITS_H;
    // by hand the circle follows without steps, until it gets there once let go
    const double follow = 1 - std::exp (-dt / HELD_GLIDE);
    for (auto& h : pads)
    {
        if (! h.active || h.held == 0) continue;
        h.x += (h.tx - h.x) * follow;
        h.y += (h.ty - h.y) * follow;
        if (h.held == 2 && std::abs (h.tx - h.x) + std::abs (h.ty - h.y) < 1e-3) h.held = 0;
    }
    // the handle of each square is the velocity of its circle: direction ha, length hm (units)
    const double k = HANDLE_K * p.speed * dt;
    if (! p.freeze)
        for (auto& h : pads)
        {
            if (! h.active || h.held != 0) continue;
            double x = h.x + std::cos (h.ha) * h.hm * k * h.sx / W, y = h.y + std::sin (h.ha) * h.hm * k * h.sy / H;
            if (p.bounce)
            {
                if (x <= 0 || x >= 1) { x = std::min (1.0, std::max (0.0, x)); h.sx = -h.sx; }
                if (y <= 0 || y >= 1) { y = std::min (1.0, std::max (0.0, y)); h.sy = -h.sy; }
            }
            else
            {
                x = x < 0 ? x + 1 : x >= 1 ? x - 1 : x;
                y = y < 0 ? y + 1 : y >= 1 ? y - 1 : y;
            }
            h.x = x;
            h.y = y;
        }
    for (auto& h : pads) if (h.active) takeLine (h, h.line);
    // the nearest circle is the volume: the original's diameter = 200 - distance
    const double reach = std::max (1.0, p.reach);
    for (auto& h : pads) if (h.born < 1) h.born = std::min (1.0, h.born + dt / BIRTH);
    const auto grown = [] (double b) { return b * b * (3 - 2 * b); };
    for (auto& h : pads)
    {
        if (! h.active) continue;
        double d = 0;
        for (const auto& o : pads)                           // a new circle comes in little by little, for itself and for the ones it meets
            if (&o != &h && o.active)
                d = std::max (d, (reach - std::hypot ((h.x - o.x) * W, (h.y - o.y) * H)) * grown (std::min (h.born, o.born)));
        h.d = d;
        h.prox = h.muted ? 0 : d / reach;                    // no circle, no sound
    }
}

// ---------------------------------------------------------------- sound
void Engine::beginPad() noexcept
{
    if (! plateOn) return;
    padL.fill (0.0f);
    padR.fill (0.0f);
}

/** The pad has written its block: through the plate, in at its square and out at its circle. */
void Engine::endPad (int slot, bool struck) noexcept
{
    if (! plateOn) return;
    const auto& pd = pads[(size_t) slot];
    Plate::Input in;
    in.squareX = pd.hx;
    in.squareY = pd.hy;
    in.circleX = pd.x;
    in.circleY = pd.y;
    in.mono = mono.data();
    in.left = padL.data();
    in.right = padR.data();
    in.gainL = pd.gl;
    in.gainR = pd.gr;
    in.struck = struck;
    plate.pad (slot, in, L.data(), R.data());
}

/** Detune of the sources without blows nor loops: a new target every 0.3 to 1.2 s, reached slowly. */
void Engine::wander (Pad& pd) noexcept
{
    pd.drWait -= QUANTUM;
    if (pd.drWait <= 0)
    {
        pd.drTo = random.next();
        pd.drWait = (0.75 + 0.45 * random.next()) * sr;
    }
    pd.dr += (pd.drTo - pd.dr) * (1 - std::exp (-QUANTUM / (0.15 * sr)));
}

/** What rings in a pad stops at once: only when it is not heard. */
void Engine::freeSynth (int slot) noexcept
{
    pluck.free (slot);
    klang[(size_t) slot].reset();
    blows[(size_t) slot].reset();
}

/** A pad with another source than Sample. Its circle is the level, as with samples; a struck one takes it when it is struck, and then rings by itself. */
void Engine::synthPad (int slot) noexcept
{
    auto& pd = pads[(size_t) slot];
    const bool struck = pd.src >= Source::Pluck, on = p.playing && pd.active;
    const double prox = on ? pd.prox : 0.0, target = ! struck ? prox : on && ! pd.muted ? 1.0 : 0.0;
    if (same (target, 0.0) && pd.pg < 1e-5)
    {
        pd.pg = pd.level = 0;
        if (struck) freeSynth (slot);
        return;
    }
    if (pd.detune > 0 && ! struck) wander (pd);
    const double th = std::max (0.0, std::min (1.0, pd.x)) * PI / 2;
    const double tl = std::cos (th) * pd.vol * 0.5, tr = std::sin (th) * pd.vol * 0.5;
    if (same (pd.pg, 0.0)) { pd.gl = tl; pd.gr = tr; }       // silent until now: nothing to smooth
    const double de = pd.hold ? -cutStep : envStep, mv = pd.vol * 0.5;
    beginPad();
    auto *A = outL(), *B = outR();
    BandSettings rows;                                       // Spectral, Breath: around the pitch of the circle, and Detune moves them all
    rows.kind = (BandKind) pd.bands;
    rows.note = pd.note;
    rows.shimmer = pd.shimmer;
    rows.detune = pd.dr * pd.detune / 100;
    rows.st = pitch (pd) - rows.detune;                      // not pd.line: the web's sum and subtraction, to the last bit
    rows.lowest = p.pitchMin;
    const auto& scale = ixi::kScales[ixi::clampScale (p.scale)];
    rows.scale = scale.steps;
    rows.scaleNotes = scale.count;
    double level = 0;                                        // of what rings in a struck one
    std::array<float, SUB_BLOCK> voice {};
    for (int o = 0; o < QUANTUM; o += SUB_BLOCK)
    {
        if (pd.src == Source::Lines) lines[(size_t) slot].render (voice.data(), SUB_BLOCK, pd.note, pitch (pd), pd.tone, pd.glide, pd.pg < 1e-5);
        else if (pd.src == Source::Spectral) Spectral::render (bands[(size_t) slot], voice.data(), SUB_BLOCK, rows);
        else if (pd.src == Source::Breath) breath[(size_t) slot].render (bands[(size_t) slot], voice.data(), SUB_BLOCK, rows, random);
        else
        {
            const bool isKlang = pd.src == Source::Klang;
            auto& object = klang[(size_t) slot];
            if (blows[(size_t) slot].next (isKlang ? pd.blows : pd.rate, prox, SUB_BLOCK, pd.sync ? clock + o : -1.0))
            {
                if (pd.detune > 0) pd.dr = random.next();    // every blow, another pitch
                if (! isKlang) pluck.strike (slot, pd.note, pitch (pd), prox, pd.ringTime, pd.bright);
                else
                {
                    object.strike (pd.note, pitch (pd), prox, pd.partials, pd.harmonic, pd.decay, pd.attack);
                    if (pd.detune > 0) object.tune (pd.note, pitch (pd), pd.harmonic);
                }
                ++pd.starts;
            }
            level = std::max (level, isKlang ? object.render (voice.data(), SUB_BLOCK, pd.note, pitch (pd), pd.harmonic)
                                             : pluck.render (slot, voice.data(), SUB_BLOCK, random));
        }
        for (int i = 0; i < SUB_BLOCK; ++i)
        {
            pd.pg += (target - pd.pg) * smooth;
            pd.gl += (tl - pd.gl) * smooth;
            pd.gr += (tr - pd.gr) * smooth;
            pd.env = std::max (0.0, std::min (1.0, pd.env + de));
            const double g = voice[(size_t) i] * pd.pg * pd.env * pd.env * (3 - 2 * pd.env);
            const int at = o + i;
            A[at] = (float) (A[at] + g * pd.gl);
            B[at] = (float) (B[at] + g * pd.gr);
            mono[(size_t) at] = (float) (g * mv);
        }
    }
    pd.level = struck ? level * pd.pg : pd.pg;
    endPad (slot, struck);
}

void Engine::samplePad (int slot) noexcept
{
    auto& pd = pads[(size_t) slot];
    const auto* sample = findSample (pd.sample);
    if (sample == nullptr || sample->data.size() < 2) { pd.pg = 0; return; }
    const double target = p.playing && pd.active ? pd.prox : 0.0;
    const float* src = sample->data.data();
    const int len = (int) sample->data.size();
    const auto [a, b] = region (pd, len);
    const int span = b - a;
    // Lauki's crossfade: 5 ms, at most 10 % of the region
    const int X = pd.loopXfade ? (int) std::min (std::floor (0.005 * sample->sr), std::floor (span * 0.1)) : 0;
    if (pd.pos < a || pd.pos >= b) { pd.pos = pd.reverse ? b - 1 : a; pd.env = 0; }   // never outside its region
    // the height of the circle on the grid, and then its Detune, some cents that no grid takes back: at every loop, others
    const auto speed = [&] { return std::pow (2.0, pitch (pd) / 12.0) * sample->sr / sr; };
    double inc = speed();
    const auto again = [&] { if (pd.detune > 0) { pd.dr = random.next(); inc = speed(); } };
    const double first = X > 0 ? a + X : a, last = X > 0 ? b - 1 - X : b - 1, turn = std::max (1, span - 1 - X);

    if (same (target, 0.0) && pd.pg < 1e-5)                  // silent: only the playhead goes on, at the same speed
    {
        pd.pg = 0;
        if (p.playing && pd.active)
        {
            pd.pos += pd.reverse ? -inc * QUANTUM : inc * QUANTUM;
            if (pd.reverse ? pd.pos < a : pd.pos >= b - 1) again();
            if (! pd.reverse && pd.pos >= b - 1) pd.pos = first + std::fmod (pd.pos - (b - 1), turn);
            else if (pd.reverse && pd.pos < a)   pd.pos = last - std::fmod (a - pd.pos, turn);
        }
        return;
    }

    const double th = std::max (0.0, std::min (1.0, pd.x)) * PI / 2;
    const double tl = std::cos (th) * pd.vol * 0.5, tr = std::sin (th) * pd.vol * 0.5;
    if (same (pd.pg, 0.0)) { pd.gl = tl; pd.gr = tr; }       // silent until now: nothing to smooth

    const auto lerp = [src, len] (double q)
    {
        const int i = std::max (0, std::min (len - 1, (int) q));   // a wrap can land a hair outside; the web reads undefined there
        const double f = q - i, s0 = src[i], s1 = src[i + 1 < len ? i + 1 : i];
        return s0 + (s1 - s0) * f;
    };

    const double de = pd.hold ? -cutStep : envStep, mv = pd.vol * 0.5;
    beginPad();
    auto *A = outL(), *B = outR();
    for (int i = 0; i < QUANTUM; ++i)
    {
        pd.pg += (target - pd.pg) * smooth;
        pd.gl += (tl - pd.gl) * smooth;
        pd.gr += (tr - pd.gr) * smooth;
        pd.env = std::max (0.0, std::min (1.0, pd.env + de));
        double v = lerp (pd.pos);
        if (! pd.reverse)
        {
            if (X > 0 && pd.pos >= b - X)
            {
                const double t = (pd.pos - (b - X)) / X;
                v = std::cos (t * PI / 2) * v + std::sin (t * PI / 2) * lerp (a + (pd.pos - (b - X)));
            }
            pd.pos += inc;
            if (pd.pos >= b - 1) { pd.pos = first + std::fmod (pd.pos - (b - 1), turn); again(); }
        }
        else
        {
            if (X > 0 && pd.pos < a + X)
            {
                const double t = (a + X - pd.pos) / X;
                v = std::cos (t * PI / 2) * v + std::sin (t * PI / 2) * lerp (b - 1 - (a + X - pd.pos));
            }
            pd.pos -= inc;
            if (pd.pos < a) { pd.pos = last - std::fmod (a - pd.pos, turn); again(); }
        }
        const double g = v * pd.pg * pd.env * pd.env * (3 - 2 * pd.env);   // rounded: a straight ramp has audible corners
        A[i] = (float) (A[i] + g * pd.gl);
        B[i] = (float) (B[i] + g * pd.gr);
        mono[(size_t) i] = (float) (g * mv);
    }
    endPad (slot, true);
}

void Engine::master() noexcept
{
    const double target = p.playing ? 1.0 : 0.0;
    if (vol < 0.0) vol = p.vol;
    if (same (gain, target) && same (vol, p.vol))                 // settled: a plain multiply
    {
        const double g = target * vol;
        for (auto* c : { &L, &R }) for (auto& v : *c) v = (float) (v * g);
        return;
    }
    for (size_t i = 0; i < (size_t) QUANTUM; ++i)
    {
        if (gain < target) gain = std::min (target, gain + fadeStep);
        else if (gain > target) gain = std::max (target, gain - fadeStep);
        vol += (p.vol - vol) * volSmooth;               // the web jumps; a host can automate it (guide §6)
        const double g = gain * vol;
        L[i] = (float) (L[i] * g);
        R[i] = (float) (R[i] * g);
    }
    if (std::abs (p.vol - vol) < 1e-6) vol = p.vol;
}

} // namespace clinamen
