// Clinamen — Lines: one oscillator, from pure to reedy, that glides to its pitch (web/index.html, `Synth.lines`). No JUCE.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Tables.h"

namespace clinamen
{

class Lines
{
public:
    static constexpr double LEVEL = 0.36;                    // about as loud as the built-in samples

    void prepare (double sampleRate) noexcept { sr = sampleRate; }

    /** One piece (glide is per piece: always of the same length). fresh: it was silent, so it starts on its note. tone, glide: 0..1. */
    void render (float* out, int n, double note, double st, double tone, double glide, bool fresh) noexcept
    {
        const double to = noteFrequency (note, st, sr);
        if (fresh || ! (freq > 0)) freq = (float) to;
        else freq = (float) (freq + (to - freq) * (0.0015 + 0.96 * std::pow (1 - glide, 3.0)));
        const double f = freq, mix = tone * std::min (1.0, 2500 / f), inc = f / sr;       // the high notes, purer: the reed would alias
        for (int i = 0; i < n; ++i)
        {
            phase += inc;
            if (phase >= 1) phase -= 1;
            const double a = tables.sine (phase), b = tables.reed (phase);
            out[i] = (float) ((a + (b - a) * mix) * LEVEL);
        }
    }

private:
    const Tables& tables = Tables::get();
    double sr = 48000.0, phase = 0.0;
    float freq = 0.0f;
};

} // namespace clinamen
