// Clinamen — engine tests: the pure DSP, without JUCE. Usage: clinamen_engine_tests <sample rate>
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Checks.h"
#include "dsp/BuiltInSounds.h"
#include "dsp/EngineControl.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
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

/** An engine with one pad that sounds at its full level: the circle of another one, which has no sound, is on top of it. */
struct OnePad
{
    Engine e;
    OnePad (double rate, const SampleData& s, PadChange f = {})
    {
        e.prepare (rate);
        Command c;
        c.type = Command::Type::AddSample;
        c.index = 1;
        c.data = &s;
        e.push (c);
        f.active = true;
        f.sample = 1;
        if (! f.vol) f.vol = 0.8511380382;                       // -1.4 dB, the web's default
        set (0, f);
        PadChange other;
        other.active = true;
        other.x = f.x.value_or (0.5);
        other.y = f.y.value_or (0.5);
        set (1, other);
        float l[128], r[128];
        EngineParams stopped;
        stopped.bounce = true;                                   // a circle on an edge stays there
        e.process (l, r, 128, stopped);                               // they come while it is stopped: whole from the start
    }
    void set (int slot, const PadChange& f)
    {
        Command c;
        c.index = slot;
        c.pad = f;
        e.push (c);
    }
};

/** Pads with the five sources that are not Sample, side by side, struck often. */
static void addSources (Engine& e, int pads)
{
    for (int k = 0; k < pads; ++k)
    {
        Command c;
        c.index = k;
        c.pad.active = true;
        c.pad.x = 0.3 + 0.4 * k / pads;
        c.pad.y = 0.3 + 0.4 * ((k * 7) % pads) / pads;
        c.pad.ha = 0.7 * k;
        c.pad.hm = 60.0;
        c.pad.vol = 0.5;
        c.pad.src = (Source) (1 + k % 5);
        c.pad.note = 40.0 + 3 * (k % 12);
        c.pad.bands = k % 3;
        c.pad.rate = c.pad.blows = 7.0;
        c.pad.sync = k % 2 == 0;
        c.pad.detune = k % 3 == 0 ? 50.0 : 0.0;
        e.push (c);
    }
}

int main (int argc, char** argv)
{
    const double sr = argc > 1 ? std::atof (argv[1]) : 48000.0;
    std::printf ("Clinamen engine tests at %.0f Hz\n", sr);
    const int sec = (int) sr;
    const auto sounds = makeBuiltInSounds();
    const auto& drone = sounds.front().sample;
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
            PadChange f;
            f.ha = 0.7;
            f.hm = 60.0;
            OnePad one (sr, drone, f);
            auto& e = one.e;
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
        // the same with the other sources, which work in pieces of 32
        const auto run = [&] (const std::vector<int>& sizes)
        {
            Engine e;
            e.prepare (sr);
            addSources (e, 10);
            Out o;
            render (e, o, 128 * 400, sizes, on);
            return o;
        };
        const auto ref = run ({ 128 });
        bool equal = true, finite = true;
        for (const std::vector<int>& sizes : std::vector<std::vector<int>> { { 1 }, { 33 }, { 100, 7, 333 }, { 4096 } })
        {
            const auto o = run (sizes);
            equal = equal && o.l == ref.l && o.r == ref.r;
        }
        for (const float v : ref.l) finite = finite && std::isfinite (v);
        check (equal && finite && rms (ref.l, ref.l.size() / 2, ref.l.size()) > 0.02, "the other sources: the same samples with blocks of 1, 33, 100 + 7 + 333 and 4096");
    }
    {
        // each of them alone: it sounds, at its note where it has one, and the start and the end do not click
        const char* names[] = { "Sample", "Lines", "Spectral", "Breath", "Pluck", "Klang" };
        const SampleData none;
        for (int s = 1; s < NUM_SOURCES; ++s)
        {
            PadChange f;
            f.src = (Source) s;
            f.note = 69.0;                                       // 440 Hz
            f.rate = f.blows = 4.0;
            f.tone = f.shimmer = 0.0;
            OnePad one (sr, none, f);
            Out o;
            render (one.e, o, sec, { 512 }, on);
            double all = 0, centre = 0;
            for (double hz = 366; hz <= 530; hz += 2)            // where the energy is, 3 semitones around: Spectral and Breath are a window of bands, not a tone
            {
                double c = 0, q = 0;
                for (int i = sec / 2; i < sec; ++i)
                {
                    const double a = 2 * 3.14159265358979323846 * hz * i / sr;
                    c += o.l[(size_t) i] * std::cos (a);
                    q += o.l[(size_t) i] * std::sin (a);
                }
                all += c * c + q * q;
                centre += (c * c + q * q) * hz;
            }
            centre /= all;
            const double level = rms (o.l, (size_t) sec / 2, (size_t) sec), steady = maxStep (o.l, (size_t) sec / 4, (size_t) sec);
            check (level > 0.005 && std::abs (centre - 440) < 13, std::string (names[s]) + " at A4: heard at " + std::to_string ((int) std::lround (centre)) + " Hz, " + std::to_string (20 * std::log10 (level)) + " dB");
            double worst = 0;
            for (int to = 0; to < NUM_SOURCES; ++to)             // to every other source and back, removed, muted, stopped
            {
                const size_t from = o.l.size();
                PadChange other;
                other.src = (Source) to;
                one.set (0, other);
                render (one.e, o, 128 * 12, { 128 }, on);        // the way out: 10 ms
                worst = std::max (worst, maxStep (o.l, from - 1, from + 128 * 4));
                other.src = (Source) s;
                one.set (0, other);
                render (one.e, o, sec / 4, { 512 }, on);
            }
            for (int way = 0; way < 3; ++way)
            {
                const size_t from = o.l.size();
                PadChange out, back;
                if (way == 0) { out.muted = true; back.muted = false; }
                if (way == 1) { out.active = false; back = f; back.active = true; back.vol = 0.8511380382; }
                one.set (0, out);
                render (one.e, o, sec / 4, { 512 }, way == 2 ? off : on);
                worst = std::max (worst, maxStep (o.l, from - 1, from + (size_t) sec / 8));
                const double after = rms (o.l, o.l.size() - (size_t) sec / 16, o.l.size());
                check (after < 1e-5, std::string (names[s]) + (way == 0 ? ", Mute" : way == 1 ? ", removed" : ", Stop") + ": silence");
                one.set (0, back);
                render (one.e, o, sec / 2, { 512 }, on);
            }
            check (worst < steady * 1.2, std::string (names[s]) + ": no click when it changes or goes (" + std::to_string (worst / steady) + " of its own steepest step)");
        }
    }
    {
        // the plate keeps the volume and the pan of each pad, wherever its square is and whatever its note; what changes is the timbre
        const auto level = [&] (Source src, double amount, double hx, double hy, double y, double x = 0.5)
        {
            PadChange f;
            f.src = src;
            f.x = x;
            f.y = y;
            f.hx = hx;
            f.hy = hy;
            f.rate = f.blows = 4.0;
            OnePad one (sr, drone, f);
            EngineParams with = on;
            with.plate.amount = amount;
            Out o;
            render (one.e, o, sec * 3, { 512 }, with);
            return std::make_pair (rms (o.l, (size_t) sec, o.l.size()), rms (o.r, (size_t) sec, o.r.size()));
        };
        const auto db = [] (double a, double b) { return 20 * std::log10 (a / b); };
        for (const auto src : { Source::Sample, Source::Lines, Source::Breath, Source::Pluck })
        {
            double worst = 0, sides = 0;
            for (const auto& [hx, hy, y] : std::vector<std::array<double, 3>> { { 0.1, 0.2, 0.5 }, { 0.8, 0.9, 0.5 }, { 0.5, 0.5, 0.25 }, { 0.3, 0.7, 0.75 } })
            {
                const auto dry = level (src, 0, hx, hy, y), wet = level (src, 0.5, hx, hy, y);
                worst = std::max (worst, std::abs (db (wet.first, dry.first)));
                const auto dryRight = level (src, 0, hx, hy, y, 0.8), wetRight = level (src, 0.5, hx, hy, y, 0.8);
                sides = std::max (sides, std::abs (db (wetRight.second, wetRight.first) - db (dryRight.second, dryRight.first)));
            }
            const char* names[] = { "Sample", "Lines", "Spectral", "Breath", "Pluck" };
            check (worst < 2.0 && sides < 0.5, std::string ("the plate keeps the volume and the pan of ") + names[(int) src] + ": at most " + std::to_string (worst) + " and " + std::to_string (sides) + " dB away");
        }
    }
    {
        // the plate comes in, goes out and stops without a click, and its squares can jump; any block size gives the same
        const auto tone = sine (48000, 100, 48000 * 6);
        PadChange f;
        f.hx = 0.2;
        f.hy = 0.3;
        OnePad one (sr, tone, f);
        EngineParams with = on;
        with.plate.amount = 0.7;
        with.plate.ring = 0.9;
        Out o;
        render (one.e, o, sec / 2, { 512 }, on);
        render (one.e, o, sec, { 512 }, with);
        const double steady = maxStep (o.l, o.l.size() - (size_t) sec / 2, o.l.size());       // with the rub, steeper than the tone
        double worst = maxStep (o.l, (size_t) sec / 2 - 1, (size_t) sec);
        const auto after = [&] (const EngineParams& how)
        {
            const size_t from = o.l.size();
            render (one.e, o, sec / 2, { 512 }, how);
            worst = std::max (worst, maxStep (o.l, from - 1, from + (size_t) sec / 10));
            return rms (o.l, o.l.size() - (size_t) sec / 20, o.l.size());
        };
        PadChange square, gone;
        square.hx = 0.9;
        square.hy = 0.8;
        gone.active = false;
        one.set (0, square);
        after (with);
        one.set (0, gone);
        const double tail = after (with), nothing = after (on);                      // Amount to 0 while it rings
        check (worst < steady * 1.1, "the plate: no click when it comes in, its square jumps, its pad goes or it goes out (" + std::to_string (worst / steady) + " of its own steepest step)");
        check (tail > 1e-4 && nothing == 0.0 && ! one.e.getPlate().isRinging(), "it rings on when its pad is gone, and with Amount at 0 nothing of it is left");

        const auto run = [&] (const std::vector<int>& sizes)
        {
            Engine e;
            e.prepare (sr);
            addSources (e, 10);
            Out out;
            render (e, out, 128 * 300, sizes, with);
            render (e, out, 128 * 60, sizes, off);
            return out;
        };
        const auto ref = run ({ 128 });
        bool equal = true;
        for (const std::vector<int>& sizes : std::vector<std::vector<int>> { { 1 }, { 33 }, { 100, 7, 333 }, { 4096 } })
        {
            const auto out = run (sizes);
            equal = equal && out.l == ref.l && out.r == ref.r;
        }
        check (equal, "the plate: the same samples with blocks of 1, 33, 100 + 7 + 333 and 4096");
        check (rms (ref.l, ref.l.size() - 128 * 20, ref.l.size()) == 0.0, "and Stop silences it");
    }
    {
        // the pitch does not depend on the sample rates: 441 Hz, by zero crossings
        for (const double fileRate : { 44100.0, 48000.0, 96000.0 })
        {
            const auto tone = sine (fileRate, 441, (int) fileRate);
            OnePad one (sr, tone);
            auto& e = one.e;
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
        OnePad one (sr, tone);
        auto& e = one.e;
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
            PadChange f;
            f.x = k / 2.0;
            OnePad one (sr, drone, f);
            auto& e = one.e;
            EngineParams edges = on;
            edges.bounce = true;                                // else a circle on the right edge goes round to the left one
            Out o;
            render (e, o, sec, { 512 }, edges);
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
                    PadChange f;
                    f.reverse = rev;
                    f.loopXfade = fade;
                    f.t0 = 0.99;
                    f.y = 0.5 - st / 72;
                    OnePad one (sr, drone, f);
                    auto& e = one.e;
                    EngineParams wide = on;
                    wide.pitchMin = -36;
                    wide.pitchMax = 36;
                    Out o;
                    render (e, o, sec / 2, { 512 }, wide);
                    for (const float v : o.l) ok = ok && std::isfinite (v) && std::abs (v) < 1.0f;
                    ok = ok && e.pad (0).pos >= 0.99 * (double) drone.data.size() - 1 && e.pad (0).pos < (double) drone.data.size();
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
    {
        // nothing clicks: each change of a pad that sounds, against the steepest step of its own tone
        const auto tone = sine (48000, 100, 48000 * 6), other = sine (48000, 80, 48000 * 6);
        const auto change = [&] (auto&& fill)
        {
            OnePad one (sr, tone);
            Command c;
            c.type = Command::Type::AddSample;
            c.index = 2;
            c.data = &other;
            one.e.push (c);
            Out o;
            render (one.e, o, sec / 2 + 777, { 512 }, on);
            const double steady = maxStep (o.l, (size_t) sec / 4, o.l.size());
            PadChange f;
            fill (f);
            const size_t from = o.l.size();
            one.set (0, f);
            render (one.e, o, sec / 2, { 512 }, on);
            const double after = rms (o.l, from + (size_t) sec / 4, o.l.size());
            return std::make_pair (maxStep (o.l, from - 1, o.l.size()) / steady, after);
        };
        const auto soft = [&] (const std::string& what, bool sounds, auto&& fill)
        {
            const auto [step, after] = change (fill);
            check (step < 1.1 && (after > 0.05) == sounds, what + ": no click (" + std::to_string (step) + " of its own steepest step)" + (sounds ? ", and it goes on" : ", and then silence"));
        };
        soft ("removed", false, [] (PadChange& f) { f.active = false; });
        soft ("Mute", false, [] (PadChange& f) { f.muted = true; });
        soft ("another sample", true, [] (PadChange& f) { f.sample = 2; });
        soft ("Reverse", true, [] (PadChange& f) { f.reverse = true; });
        soft ("a region that leaves the playhead out", true, [] (PadChange& f) { f.t0 = 0.5; });
        soft ("its volume", true, [] (PadChange& f) { f.vol = 0.8; f.x = 0.52; });
    }
    {
        // the host starts again (another rate, or only its transport) while a pad was on its way out and another one was changing
        OnePad one (sr, drone);
        Out o;
        render (one.e, o, sec / 2, { 512 }, on);
        PadChange gone, next, turned;
        gone.active = false;
        next.active = true;
        next.x = 0.5;
        next.sample = 1;
        turned.reverse = true;
        one.set (1, next);
        render (one.e, o, sec / 2, { 512 }, on);
        one.set (0, gone);
        one.set (0, next);
        one.set (1, turned);
        render (one.e, o, 128, { 128 }, on);
        const bool waited = one.e.pad (0).dying && one.e.pad (1).hold.has_value();
        one.e.prepare (sr);
        check (waited && one.e.pad (0).active && ! one.e.pad (0).dying && one.e.pad (1).reverse && ! one.e.pad (1).hold, "what waited for silence comes when the host starts again");
    }
    {
        // the message thread's side: with no audio running the queue fills up, and nothing is lost
        Engine e;
        EngineControl control (e);
        const int a = control.addSample (drone), b = control.addSample (sine (48000, 300, 48000));
        for (int i = 0; i < 3000; ++i)
            for (int k = 0; k < 2; ++k)
            {
                PadChange f;
                if (i == 0) f.active = true;
                f.x = 0.4 + i * 1e-5;
                f.sample = i % 2 == 0 ? a : b;
                control.setPad (k, f);
            }
        control.removeSample (a);
        const int late = control.addSample (drone);
        check (a != b && late != a && control.findSample (a) == nullptr && control.findSample (b) != nullptr && control.numKept() == 3, "each sample has its own id, and a removed one is not found");
        control.update();
        check (control.numKept() == 3, "without audio the engine may still have it: it is not freed");
        e.prepare (sr);
        Out o;
        for (int i = 0; i < 8; ++i) { render (e, o, 128, { 128 }, on); control.update(); }
        render (e, o, sec, { 512 }, on);
        check (std::abs (e.pad (1).x - (0.4 + 2999e-5)) < 1e-12 && e.pad (1).sample == b, "with a full queue the last change of each pad arrives");
        check (rms (o.l, (size_t) sec / 2, o.l.size()) > 0.02, "and they sound");
        control.update();
        check (control.numKept() == 2, "a removed sample is freed when no pad has it");
        control.removeSample (b);
        render (e, o, 1024, { 512 }, on);
        control.update();
        check (control.numKept() == 2, "but not while a pad sounds with it");
        const size_t from = o.l.size();
        render (e, o, sec / 4, { 512 }, on);
        check (rms (o.l, from, o.l.size()) > 0.02, "which goes on sounding");
    }
    {
        // the two threads of the app: orders, samples in and out and the state read, while the audio runs (for scripts/tsan-build.sh too)
        Engine e;
        EngineControl control (e);
        e.prepare (sr);
        std::atomic<bool> stop { false };
        std::atomic<int> blocks { 0 }, bad { 0 };
        std::thread audio ([&]
        {
            float l[512], r[512];
            EngineParams with = on;
            while (! stop)
            {
                with.plate.amount = blocks % 200 < 150 ? 0.6 : 0.0;             // the plate comes and goes
                e.process (l, r, 512, with);
                for (const float v : l) if (! (std::abs (v) < 0.9f)) ++bad;      // a NaN too
                ++blocks;
            }
        });
        const auto flat = [] { SampleData s; s.data.assign (20000, 0.3f); return s; };
        std::vector<int> ids;
        for (int i = 0; i < 4; ++i) ids.push_back (control.addSample (flat()));
        const auto end = std::chrono::steady_clock::now() + std::chrono::seconds (1);
        bool inside = true;
        for (int n = 1; std::chrono::steady_clock::now() < end; ++n)
        {
            PadChange f;
            f.active = n % 5 != 0;
            f.x = (n % 97) / 97.0;
            f.y = (n % 89) / 89.0;
            f.hm = 50.0;
            f.sample = ids[(size_t) n % 4];
            f.hx = (n % 83) / 83.0;
            f.hy = (n % 79) / 79.0;
            f.reverse = n % 3 == 0;
            f.src = (Source) (n % NUM_SOURCES);
            f.rate = f.blows = 9.0;
            control.setPad (n % MAX_PADS, f);
            if (n % 40 == 0)
                if (const int id = control.addSample (flat()); id != 0) { auto& old = ids[(size_t) (n / 40) % 4]; control.removeSample (old); old = id; }
            control.update();
            for (const auto& s : e.status.pads) inside = inside && s.x >= 0 && s.x <= 1 && s.level <= 1 && s.phase >= -1 && s.phase <= 1;
            for (const auto& m : e.status.plate) inside = inside && m >= 0;
            if (n % 50 == 0) std::this_thread::sleep_for (std::chrono::milliseconds (1));
        }
        stop = true;
        audio.join();
        check (bad == 0 && inside && blocks > 100, "a second of orders from one thread while the other one plays: finite and under the ceiling");
        // with no pad left, nothing of what was removed is kept
        for (int k = 0; k < MAX_PADS; ++k) { PadChange f; f.active = false; control.setPad (k, f); }
        for (const int id : ids) control.removeSample (id);
        Out o;
        for (int i = 0; i < 40; ++i) { control.update(); render (e, o, 512, { 512 }, on); }
        control.update();
        check (control.numKept() == 0, "and every removed sample is freed");
    }
    referenceTests (sr);
    std::printf (failures == 0 ? "ALL OK\n" : "%d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
