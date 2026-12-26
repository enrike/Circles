// Clinamen — the sounds that the app makes by itself (`builtInSounds` in web/index.html): no file in the binary. No JUCE.
// For now only the first one, for the skeleton. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Engine.h"

#include <algorithm>
#include <cmath>

namespace clinamen
{

/** drone.wav: 4 s, whole numbers of cycles, so that it loops without a click. */
inline SampleData makeDrone()
{
    constexpr double sr = 48000.0, TAU = 2 * 3.14159265358979323846;
    constexpr double freqs[] = { 110, 165, 220, 275.5, 330 };
    SampleData s;
    s.sr = sr;
    s.data.assign (4 * 48000, 0.0f);
    for (int k = 0; k < 5; ++k)
        for (size_t i = 0; i < s.data.size(); ++i)
        {
            const double t = (double) i / sr;
            s.data[i] = (float) (s.data[i] + std::sin (TAU * freqs[k] * t + k) * (0.6 + 0.4 * std::sin (TAU * 0.25 * t + k * 1.3)) / (k + 1.5));
        }
    float peak = 0;
    for (const float v : s.data) peak = std::max (peak, std::abs (v));
    for (auto& v : s.data) v = (float) (v * (0.8 / peak));
    return s;
}

} // namespace clinamen
