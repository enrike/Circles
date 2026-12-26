// Clinamen — Pluck: strings (Karplus-Strong), shared by all the pads (web/index.html, `Synth.pluck` and `Synth.strings`). No JUCE.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../Random.h"
#include "Tables.h"

#include <cstdint>
#include <vector>

namespace clinamen
{

class Pluck
{
public:
    static constexpr int NUM_STRINGS = 32;
    static constexpr double LEVEL = 1.6;

    void prepare (double sampleRate) noexcept
    {
        sr = sampleRate;
        for (auto& s : strings) s.owner = -1;
    }
    /** The strings of a pad stop at once. */
    void free (int owner) noexcept { for (auto& s : strings) if (s.owner == owner) s.owner = -1; }

    /** Another string for the pad, the oldest one when they all sound. strength, ringTime, bright: 0..1. */
    void strike (int owner, double note, double st, double strength, double ringTime, double bright) noexcept
    {
        auto* s = &strings.front();
        for (auto& x : strings)
        {
            if (x.owner < 0) { s = &x; break; }
            if (x.age > s->age) s = &x;
        }
        const double f = noteFrequency (note, st, sr);
        s->owner = owner;
        s->bright = std::min (1.0, bright * 0.8);
        s->damp = 0.45 + 0.53 * s->bright;
        s->length = std::max (2.0, std::min (4000.0, sr / f - (1 - s->damp) / s->damp));      // the filter delays too
        s->decay = std::pow (0.001, 1 / (f * (0.25 + ringTime * ringTime * 7)));
        std::fill (s->line.begin(), s->line.end(), 0.0f);
        s->burst = (int) std::ceil (s->length);
        s->strength = strength * 0.9;
        s->last = s->noise = 0;
        s->level = 1;
        s->age = 0;
    }

    /** One piece of all the strings of the pad. Returns the level of the loudest one. */
    double render (int owner, float* out, int n, Random& random) noexcept
    {
        std::fill (out, out + n, 0.0f);
        double top = 0;
        for (auto& s : strings)
        {
            if (s.owner != owner) continue;
            const double soft = 0.15 + 0.85 * s.bright;
            for (int i = 0; i < n; ++i)
            {
                const double at = s.write - s.length, whole = std::floor (at), u = at - whole;
                const int i0 = (int) whole & MASK;
                const double a = s.line[(size_t) i0], b = s.line[(size_t) ((i0 + 1) & MASK)];
                s.last = s.damp * (a + (b - a) * u) + (1 - s.damp) * s.last;
                double in = 0;
                if (s.burst > 0)                                         // one length of noise
                {
                    s.noise += (random.next() - s.noise) * soft;
                    in = s.noise * s.strength;
                    --s.burst;
                }
                s.line[(size_t) s.write] = (float) (s.last * s.decay + in);
                s.write = (s.write + 1) & MASK;
                out[i] = (float) (out[i] + s.last * LEVEL);
                const double now = std::abs (s.last);
                s.level = now > s.level ? now : s.level * 0.9996;
            }
            s.age += n;
            if (s.level < 1.5e-4 && s.burst <= 0) s.owner = -1;
            else top = std::max (top, s.level);
        }
        return top;
    }

private:
    static constexpr int LENGTH = 4096, MASK = LENGTH - 1;
    struct String
    {
        std::array<float, LENGTH> line {};
        int owner = -1;                                                  // the pad; -1 = free
        int write = 0, burst = 0;
        int64_t age = 0;                                                 // samples since it was struck
        double length = 100, damp = 0.7, decay = 0.99, bright = 0.5, strength = 0;
        double last = 0, noise = 0, level = 0;
    };
    std::vector<String> strings = std::vector<String> (NUM_STRINGS);     // allocated once, on construction: half a megabyte
    double sr = 48000.0;
};

} // namespace clinamen
