// Clinamen — Breath: the bands as air, each one shaken around its pitch (web/index.html, `Synth.spec`). No JUCE.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Bands.h"

namespace clinamen
{

class Breath
{
public:
    /** One piece: in each one, every band has another frequency. random: the bands that sound take one number each. */
    void render (Bands& bands, float* out, int n, const BandSettings& s, Random& random) noexcept
    {
        bands.render (out, n, s, [&] (int band, double width, double inc)
        {
            auto& z = noise[(size_t) band];
            z = (float) (z * 0.4 + random.next());
            return std::min (0.999, inc * std::max (0.0, 1 + width * z * 1.4));       // the phase takes one cycle back per sample, no more
        });
    }

private:
    std::array<float, Bands::MAX> noise {};
};

} // namespace clinamen
