// Clinamen — Klang: a struck object, partials that die away each on its own, the high ones first (web/index.html, `Synth.strike` and
// `Synth.klang`; from FishTank). No JUCE. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Tables.h"

#include <cstddef>

namespace clinamen
{

class Klang
{
public:
    static constexpr int MAX_PARTIALS = 12;
    static constexpr double LEVEL = 0.5;

    void prepare (double sampleRate) noexcept { sr = sampleRate; reset(); }
    /** It stops at once. */
    void reset() noexcept { for (auto& p : partials) { p.level = 0; p.rising = 0; } }

    /** strength, harmonic (0 = a bell, 1 = the series 1, 2, 3...), decay, attack: 0..1. Struck again while it rings it goes on from where it is,
        up to 1.5 times one blow: the phase never jumps. */
    void strike (double note, double st, double strength, double count, double harmonic, double decay, double attack) noexcept
    {
        const int n = std::max (2, std::min (MAX_PARTIALS, (int) std::floor (count + 0.5)));
        const double f0 = noteFrequency (note, st, sr);
        const double tilt = 1.6 - 0.8 * strength + 0.6 * attack, ring = 0.3 + decay * decay * 9.7;       // a softer blow is darker
        const double rise = std::max (1.0, std::floor (0.002 * std::pow (750.0, attack) * sr + 0.5));
        double power = 0;
        for (int i = 0; i < n; ++i) power += std::pow (1.0 + i, -2 * tilt);
        const double all = strength * LEVEL / std::sqrt (power);
        for (int i = 0; i < n; ++i)
        {
            auto& p = partials[(size_t) i];
            const double x = ratio (i, harmonic), f = f0 * x;
            if (f > sr * TOP) { p.rising = 0; continue; }
            const double blow = all * std::pow (1.0 + i, -tilt), a = p.level;
            const double d = 6.9078 * std::pow (x, 0.8) / (ring * sr);
            p.decay = (float) d;
            if (a < 1e-5) { p.phase = 0; p.freq = (float) f; }
            const double goal = std::min (std::sqrt (a * a + blow * blow), 1.5 * blow), left = std::exp (-d * rise);
            p.rise = (float) std::max (0.0, (goal - a * left) * d / (1 - left));
            p.rising = (int) rise;
        }
    }

    /** All the partials to this pitch at once; else they slide to it (Detune: a blow takes its new pitch at once). */
    void tune (double note, double st, double harmonic) noexcept
    {
        const double f0 = noteFrequency (note, st, sr);
        for (int i = 0; i < MAX_PARTIALS; ++i) partials[(size_t) i].freq = (float) std::min (f0 * ratio (i, harmonic), sr * TOP);
    }

    /** One piece: it follows the pitch while it rings. Returns the level of the loudest partial, 1 = a full blow. */
    double render (float* out, int n, double note, double st, double harmonic) noexcept
    {
        const double f0 = noteFrequency (note, st, sr), follow = 1 - std::exp (-n / (0.035 * sr));
        std::fill (out, out + n, 0.0f);
        double top = 0;
        for (int i = 0; i < MAX_PARTIALS; ++i)
        {
            auto& p = partials[(size_t) i];
            double a = p.level;
            if (a < 1e-5 && p.rising <= 0) { p.level = 0; continue; }
            const double f = f0 * ratio (i, harmonic);
            const bool over = f > sr * TOP;                              // too high to sound: out, softly
            const int up = std::min (n, p.rising);
            p.freq = (float) (p.freq + (std::min (f, sr * TOP) - p.freq) * follow);
            const double to = over ? 0 : a * std::exp (-(double) p.decay * n) + (double) p.rise * up, da = (to - a) / n, inc = p.freq / sr;
            p.rising = over ? 0 : p.rising - up;
            for (int j = 0; j < n; ++j)
            {
                p.phase += inc;
                if (p.phase >= 1) p.phase -= 1;
                out[j] = (float) (out[j] + tables.sine (p.phase) * a);
                a += da;
            }
            p.level = (float) to;
            top = std::max (top, to);
        }
        return std::min (1.0, top / LEVEL);
    }

private:
    static constexpr double TOP = 0.44;                                  // of the sample rate
    static double ratio (int i, double harmonic) noexcept
    {
        constexpr double BELL[MAX_PARTIALS] = { 1, 1.43, 2.14, 2.76, 3.69, 4.51, 5.83, 6.97, 8.16, 9.42, 11.07, 12.84 };
        return i == 0 ? 1 : BELL[i] * (1 - harmonic) + (i + 1) * harmonic;
    }
    struct Partial
    {
        double phase = 0.0;
        float freq = 0.0f, level = 0.0f, decay = 0.0f;                   // decay and rise: per sample
        float rise = 0.0f;
        int rising = 0;                                                  // samples left of the attack
    };
    const Tables& tables = Tables::get();
    double sr = 48000.0;
    std::array<Partial, MAX_PARTIALS> partials {};
};

} // namespace clinamen
