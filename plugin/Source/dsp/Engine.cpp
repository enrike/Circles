// Clinamen — the engine. SPDX-License-Identifier: GPL-3.0-or-later
#include "Engine.h"

#include <algorithm>
#include <cmath>

namespace clinamen
{

static constexpr double PI = 3.14159265358979323846;
static bool same (double a, double b) { return ! (a < b || a > b); }   // exactly: what has settled is a copy of its target

void Engine::prepare (double sampleRate)
{
    sr = sampleRate;
    fadeStep = 1.0 / (0.03 * sr);
    envStep = 1.0 / (0.008 * sr);                       // 8 ms in when a pad's sound (re)starts
    smooth = 1.0 - std::exp (-1.0 / (0.02 * sr));       // circle -> volume and pan, ~20 ms
    volSmooth = 1.0 - std::exp (-1.0 / (0.015 * sr));   // master, 15 ms (guide §6)
    gain = 0.0;
    vol = -1.0;
    limiter.prepare (sr);
    used = QUANTUM;
    pad.pos = -1.0;
    pad.env = pad.pg = pad.gl = pad.gr = 0.0;
}

void Engine::process (float* outL, float* outR, int n, const EngineParams& p) noexcept
{
    for (int done = 0; done < n;)
    {
        if (used == QUANTUM) { quantum (p); used = 0; }
        const int m = std::min (n - done, QUANTUM - used);
        std::copy_n (L.data() + used, m, outL + done);
        std::copy_n (R.data() + used, m, outR + done);
        used += m;
        done += m;
    }
}

void Engine::quantum (const EngineParams& p) noexcept
{
    L.fill (0.0f);
    R.fill (0.0f);
    samplePad (pad, p.playing);
    master (p);
    if (p.playing || gain > 0 || ! limiter.empty()) limiter.process (L.data(), R.data(), QUANTUM);   // stopped: until its 3 ms are out
}

void Engine::samplePad (Pad& pd, bool playing) noexcept
{
    if (pd.sample == nullptr || pd.sample->data.size() < 2) { pd.pg = 0; return; }
    const double target = playing ? pd.prox : 0.0;
    const float* src = pd.sample->data.data();
    const int len = (int) pd.sample->data.size();
    const int a = std::max (0, std::min (len - 2, (int) std::floor (pd.t0 * len)));
    const int b = std::max (a + 2, std::min (len, (int) std::floor (pd.t1 * len)));
    const int span = b - a;
    // Lauki's crossfade: 5 ms, at most 10 % of the region
    const int X = pd.loopXfade ? (int) std::min (std::floor (0.005 * pd.sample->sr), std::floor (span * 0.1)) : 0;
    if (pd.pos < a || pd.pos >= b) { pd.pos = pd.reverse ? b - 1 : a; pd.env = 0; }   // never outside its region
    const double inc = std::pow (2.0, pd.pitch / 12.0) * pd.sample->sr / sr;
    const double first = X > 0 ? a + X : a, last = X > 0 ? b - 1 - X : b - 1, turn = std::max (1, span - 1 - X);

    if (same (target, 0.0) && pd.pg < 1e-5)                  // silent: only the playhead goes on, at the same speed
    {
        pd.pg = 0;
        if (playing)
        {
            pd.pos += pd.reverse ? -inc * QUANTUM : inc * QUANTUM;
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

    for (int i = 0; i < QUANTUM; ++i)
    {
        pd.pg += (target - pd.pg) * smooth;
        pd.gl += (tl - pd.gl) * smooth;
        pd.gr += (tr - pd.gr) * smooth;
        pd.env = std::max (0.0, std::min (1.0, pd.env + envStep));
        double v = lerp (pd.pos);
        if (! pd.reverse)
        {
            if (X > 0 && pd.pos >= b - X)
            {
                const double t = (pd.pos - (b - X)) / X;
                v = std::cos (t * PI / 2) * v + std::sin (t * PI / 2) * lerp (a + (pd.pos - (b - X)));
            }
            pd.pos += inc;
            if (pd.pos >= b - 1) pd.pos = first + std::fmod (pd.pos - (b - 1), turn);
        }
        else
        {
            if (X > 0 && pd.pos < a + X)
            {
                const double t = (a + X - pd.pos) / X;
                v = std::cos (t * PI / 2) * v + std::sin (t * PI / 2) * lerp (b - 1 - (a + X - pd.pos));
            }
            pd.pos -= inc;
            if (pd.pos < a) pd.pos = last - std::fmod (a - pd.pos, turn);
        }
        const double g = v * pd.pg * pd.env * pd.env * (3 - 2 * pd.env);   // rounded: a straight ramp has audible corners
        L[(size_t) i] = (float) (L[(size_t) i] + g * pd.gl);
        R[(size_t) i] = (float) (R[(size_t) i] + g * pd.gr);
    }
}

void Engine::master (const EngineParams& p) noexcept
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
