// Clinamen — the sounds that the app makes by itself (`builtInSounds` in web/index.html): no files in the binary. No JUCE.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Engine.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace clinamen
{

struct BuiltInSound { std::string name; SampleData sample; };

/** Six loops at 48 kHz: whole numbers of cycles, or soft at both ends, so that they loop without a click. */
inline std::vector<BuiltInSound> makeBuiltInSounds()
{
    constexpr double sr = 48000.0, PI = 3.14159265358979323846, TAU = 2 * PI;
    std::vector<BuiltInSound> out;
    // fn (d) fills it; then its peak goes to 0.8 and `edge` seconds at each end fade
    const auto make = [&] (const char* name, double secs, double edge, auto&& fn)
    {
        BuiltInSound s { name, {} };
        s.sample.sr = sr;
        auto& d = s.sample.data;
        const int n = (int) std::floor (secs * sr + 0.5), e = (int) std::floor (edge * sr);
        d.assign ((size_t) n, 0.0f);
        fn (d, n);
        double peak = 0;
        for (const float v : d) peak = std::max (peak, (double) std::abs (v));
        for (int i = 0; i < n; ++i)
        {
            double g = 0.8 / (peak > 0 ? peak : 1);
            if (i < e) g *= (double) i / e;
            if (i > n - e) g *= (double) (n - i) / e;
            d[(size_t) i] = (float) (d[(size_t) i] * g);
        }
        out.push_back (std::move (s));
    };
    const auto add = [] (float& to, double v) { to = (float) (to + v); };         // the web adds in double and keeps a float

    make ("drone.wav", 4, 0, [&] (std::vector<float>& d, int n)
    {
        const double freqs[] = { 110, 165, 220, 275.5, 330 };
        for (int k = 0; k < 5; ++k)
            for (int i = 0; i < n; ++i)
            {
                const double t = i / sr;
                add (d[(size_t) i], std::sin (TAU * freqs[k] * t + k) * (0.6 + 0.4 * std::sin (TAU * 0.25 * t + k * 1.3)) / (k + 1.5));
            }
    });
    make ("plucks.wav", 2, 0.004, [&] (std::vector<float>& d, int n)
    {
        const double notes[] = { 220, 261.63, 329.63, 392, 440, 523.25, 659.26, 783.99 };
        for (int k = 0; k < 16; ++k)
        {
            const int s0 = (int) (k * sr / 8);
            const double f = notes[(k * 3) % 8];
            for (int i = 0; s0 + i < n; ++i)
            {
                const double t = i / sr;
                add (d[(size_t) (s0 + i)], std::exp (-t * 9) * (std::sin (TAU * f * t) + 0.4 * std::exp (-t * 12) * std::sin (TAU * 2 * f * t)));
            }
        }
    });
    make ("wind.wav", 4, 0.03, [&] (std::vector<float>& d, int n)
    {
        double low = 0, band = 0;
        uint64_t seed = 7;
        for (int i = 0; i < n; ++i)
        {
            seed = (seed * 1664525 + 1013904223) & 0xffffffffu;
            const double x = (double) seed / 2147483648.0 - 1, fc = 300 * std::pow (8.0, 0.5 - 0.5 * std::cos (TAU * i / n)), f = 2 * std::sin (PI * fc / sr);
            low += f * band;
            const double high = x - low - 0.12 * band;
            band += f * high;
            d[(size_t) i] = (float) band;
        }
    });
    make ("bells.wav", 4, 0.02, [&] (std::vector<float>& d, int n)
    {
        const double strokes[][2] = { { 0, 440 }, { 1, 587.33 }, { 2, 349.23 }, { 3, 523.25 } };
        for (const auto& s : strokes)
            for (int s0 = (int) (s[0] * sr), i = 0; s0 + i < n; ++i)
            {
                const double t = i / sr;
                add (d[(size_t) (s0 + i)], std::exp (-t * 2.4) * std::sin (TAU * s[1] * t + 4 * std::exp (-t * 3) * std::sin (TAU * s[1] * 1.4 * t)));
            }
    });
    make ("pulse.wav", 2, 0, [&] (std::vector<float>& d, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const double t = i / sr, ph = std::fmod (t * 4, 1.0);
            d[(size_t) i] = (float) (std::sin (TAU * 55 * t) * std::exp (-ph * 6) + 0.3 * std::sin (TAU * 110 * t) * std::exp (-ph * 9));
        }
    });
    make ("glass.wav", 4, 0, [&] (std::vector<float>& d, int n)
    {
        const double freqs[] = { 880, 1320, 1760.5, 2200.25 };
        for (int k = 0; k < 4; ++k)
            for (int i = 0; i < n; ++i)
            {
                const double t = i / sr;
                add (d[(size_t) i], std::sin (TAU * freqs[k] * t) * (0.5 + 0.5 * std::sin (TAU * (k + 1) * 0.25 * t)) / (k + 2));
            }
    });
    return out;
}

} // namespace clinamen
