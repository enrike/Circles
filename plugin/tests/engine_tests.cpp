// Clinamen — engine tests: the pure DSP, without JUCE. Usage: clinamen_engine_tests <sample rate>
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Checks.h"
#include "dsp/BuiltInSounds.h"
#include "dsp/Engine.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace clinamen;

static int failures = 0;
void check (bool ok, const std::string& what)
{
    std::printf ("  %s %s\n", ok ? "[ok]  " : "[FAIL]", what.c_str());
    if (! ok) ++failures;
}

struct Out { std::vector<float> l, r; };

static void render (Engine& e, Out& o, int n, const std::vector<int>& sizes, const EngineParams& p)
{
    std::vector<float> l (8192), r (8192);
    for (size_t k = 0; n > 0; ++k)
    {
        const int m = std::min (n, sizes[k % sizes.size()]);
        e.process (l.data(), r.data(), m, p);
        o.l.insert (o.l.end(), l.begin(), l.begin() + m);
        o.r.insert (o.r.end(), r.begin(), r.begin() + m);
        n -= m;
    }
}

static double rms (const std::vector<float>& v, size_t from, size_t to)
{
    double s = 0;
    for (size_t i = from; i < to; ++i) s += (double) v[i] * v[i];
    return std::sqrt (s / (double) (to - from));
}

static double maxStep (const std::vector<float>& v, size_t from, size_t to)
{
    double m = 0;
    for (size_t i = from + 1; i < to; ++i) m = std::max (m, (double) std::abs (v[i] - v[i - 1]));
    return m;
}

static SampleData sine (double sr, double freq, int n)
{
    SampleData s;
    s.sr = sr;
    for (int i = 0; i < n; ++i) s.data.push_back ((float) (0.8 * std::sin (2 * 3.14159265358979323846 * freq * i / sr)));
    return s;
}

int main (int argc, char** argv)
{
    const double sr = argc > 1 ? std::atof (argv[1]) : 48000.0;
    std::printf ("Clinamen engine tests at %.0f Hz\n", sr);
    const int sec = (int) sr;
    const auto drone = makeDrone();
    EngineParams on, off;
    on.playing = true;

    {
        float peak = 0;
        for (const float v : drone.data) peak = std::max (peak, std::abs (v));
        check (std::abs (peak - 0.8f) < 1e-6f, "the built-in sound peaks at 0.8");
        check (std::abs (drone.data.front() - drone.data.back()) < 0.05f, "and loops without a jump");
    }
    {
        // any block size gives the same samples: also across Stop and Play, when they come at the same quantum
        auto run = [&] (const std::vector<int>& sizes)
        {
            Engine e;
            e.pad.sample = &drone;
            e.prepare (sr);
            Out o;
            render (e, o, 128 * 200, sizes, on);
            render (e, o, 128 * 40, sizes, off);
            render (e, o, 128 * 100, sizes, on);
            return o;
        };
        const auto ref = run ({ 128 });
        for (const std::vector<int>& sizes : std::vector<std::vector<int>> { { 1 }, { 32 }, { 100, 7, 333 }, { 1023 }, { 4096 } })
        {
            const auto o = run (sizes);
            check (o.l == ref.l && o.r == ref.r, "blocks of " + std::to_string (sizes[0]) + (sizes.size() > 1 ? ", ..." : "") + ": the same samples as with 128");
        }
        bool finite = true;
        for (const float v : ref.l) finite = finite && std::isfinite (v);
        check (finite, "no NaN");
        check (rms (ref.l, (size_t) sec / 4, (size_t) sec / 2) > 0.02, "the pad sounds");
    }
    {
        // the pitch does not depend on the sample rates: 441 Hz, by zero crossings
        for (const double fileRate : { 44100.0, 48000.0, 96000.0 })
        {
            const auto tone = sine (fileRate, 441, (int) fileRate);
            Engine e;
            e.pad.sample = &tone;
            e.prepare (sr);
            Out o;
            render (e, o, sec, { 512 }, on);
            int up = 0;
            for (int i = sec / 4 + 1; i < sec * 3 / 4; ++i) if (o.l[(size_t) i - 1] < 0 && o.l[(size_t) i] >= 0) ++up;
            check (std::abs (up * 2 - 441) <= 2, "441 Hz in a file at " + std::to_string ((int) fileRate) + ": heard at " + std::to_string (up * 2));
        }
    }
    {
        // Play and Stop fade; a tone of 100 Hz has a known steepest step. Long enough not to loop: as in the web, a loop leaves
        // out the last sample of its region, a step twice as big
        const auto tone = sine (48000, 100, 48000 * 6);
        Engine e;
        e.pad.sample = &tone;
        e.prepare (sr);
        Out o;
        render (e, o, sec / 2, { 512 }, on);
        const size_t stop = o.l.size();
        render (e, o, sec / 2, { 512 }, off);
        const size_t again = o.l.size();
        render (e, o, sec / 2, { 512 }, on);
        const double steady = maxStep (o.l, (size_t) sec / 4, stop);
        check (maxStep (o.l, 0, o.l.size()) < steady * 1.15, "no click at Play, Stop and Play again");
        check (rms (o.l, stop + (size_t) (0.05 * sr), again) == 0.0, "after Stop, silence within 50 ms");
        check (rms (o.l, again + (size_t) sec / 4, o.l.size()) > 0.05, "it plays again");

        // the master moves softly and gets there
        EngineParams quiet = on;
        quiet.vol = 0.0;
        const size_t down = o.l.size();
        render (e, o, sec, { 512 }, quiet);
        check (maxStep (o.l, down - 1, o.l.size()) < steady * 1.15, "no click when the master volume jumps");
        check (rms (o.l, down + (size_t) sec / 2, o.l.size()) == 0.0, "master at 0: silence");
    }
    {
        // pan: left, centre, right with the same power
        double power[3];
        bool sides = true;
        for (int k = 0; k < 3; ++k)
        {
            Engine e;
            e.pad.sample = &drone;
            e.pad.x = k / 2.0;
            e.prepare (sr);
            Out o;
            render (e, o, sec, { 512 }, on);
            const double l = rms (o.l, (size_t) sec / 2, (size_t) sec), r = rms (o.r, (size_t) sec / 2, (size_t) sec);
            power[k] = l * l + r * r;
            sides = sides && (k == 0 ? r < l * 1e-6 : k == 2 ? l < r * 1e-6 : std::abs (l - r) < l * 1e-6);
        }
        check (sides, "x is the pan");
        check (std::abs (power[0] / power[1] - 1) < 1e-3 && std::abs (power[2] / power[1] - 1) < 1e-3, "with the same power all over");
    }
    {
        // a small region, forwards, backwards and with the crossfade, at extreme pitches: always finite and inside
        bool ok = true;
        for (const bool rev : { false, true })
            for (const bool fade : { false, true })
                for (const double st : { -36.0, 0.0, 36.0 })
                {
                    Engine e;
                    e.pad.sample = &drone;
                    e.pad.reverse = rev;
                    e.pad.loopXfade = fade;
                    e.pad.pitch = st;
                    e.pad.t0 = 0.99;
                    e.pad.t1 = 1.0;
                    e.prepare (sr);
                    Out o;
                    render (e, o, sec / 2, { 512 }, on);
                    for (const float v : o.l) ok = ok && std::isfinite (v) && std::abs (v) < 1.0f;
                    ok = ok && e.pad.pos >= 0.99 * (double) drone.data.size() - 1 && e.pad.pos < (double) drone.data.size();
                }
        check (ok, "short regions, Reverse, crossfade and +-36 st: finite, and the playhead stays inside");
    }
    {
        // the limiter: what is under the ceiling goes out as it came in, only late; over it, never above, and with its shape
        const int late = Limiter::latency (sr);
        const auto through = [&] (double level)
        {
            Limiter limiter;
            limiter.prepare (sr);
            std::vector<float> in, l, r;
            for (int i = 0; i < sec; ++i) in.push_back ((float) (level * std::sin (2 * 3.14159265358979323846 * 200 * i / sr) * (i < sec / 4 ? 0.2 : 1.0)));
            l = r = in;
            for (int done = 0; done < sec; done += 100) limiter.process (l.data() + done, r.data() + done, std::min (100, sec - done));
            return std::make_pair (in, l);
        };
        const auto [low, lowOut] = through (0.85);
        double worst = 0;
        for (int i = late; i < sec; ++i) worst = std::max (worst, (double) std::abs (lowOut[(size_t) i] - low[(size_t) (i - late)]));
        check (worst < 1e-6, "the limiter leaves alone what is under -1 dBFS, " + std::to_string (late) + " samples late");
        const auto [high, highOut] = through (4.0);
        float peak = 0;
        for (const float v : highOut) peak = std::max (peak, std::abs (v));
        check (peak <= 0.8901f && peak > 0.85f, "13 dB over: it comes out at -1 dBFS (" + std::to_string (peak) + ")");
        double sin1 = 0, cos1 = 0, all = 0;
        for (int i = sec * 3 / 4; i < sec; ++i)
        {
            const double a = 2 * 3.14159265358979323846 * 200 * i / sr, v = highOut[(size_t) i];
            sin1 += v * std::sin (a); cos1 += v * std::cos (a); all += v * v;
        }
        const double tone = 2 * (sin1 * sin1 + cos1 * cos1) / (sec - sec * 3 / 4);
        check (1 - tone / all < 1e-3, "and it is still a sine: " + std::to_string (100 * (1 - tone / all)) + " % of something else");
        Limiter quiet;
        quiet.prepare (sr);
        check (quiet.empty(), "the limiter starts empty");
    }
    referenceTests (sr);
    std::printf (failures == 0 ? "ALL OK\n" : "%d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
