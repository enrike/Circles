// Clinamen — Spectral: the bands as pure tones (web/index.html, `Synth.spec`). No JUCE. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Bands.h"

namespace clinamen
{

struct Spectral
{
    static void render (Bands& bands, float* out, int n, const BandSettings& s) noexcept
    {
        bands.render (out, n, s, [] (int, double, double inc) { return inc; });
    }
};

} // namespace clinamen
