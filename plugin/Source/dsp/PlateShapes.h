// Clinamen — the field as a vibrating plate: its modes and their shapes, for the engine (what each place excites) and for the interface
// (the figures). From web/index.html, <script id="pitchgrid">. No JUCE, no allocation. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace clinamen
{

constexpr int PLATE_MODES = 40, PLATE_ORDER = 8;
constexpr double PLATE_SIZE_MIN = 0.35, PLATE_SIZE_MAX = 0.85;             // the ends of Size, as stored: a small plate .. a large one

/** A mode of a square plate with free edges: cos (m pi x) cos (n pi y) +- cos (n pi x) cos (m pi y), with its pitch as m^2 + n^2. */
struct PlateMode { int m = 0, n = 0, sign = 1; double pitch = 0.0; };         // pitch: over the lowest one

/** From the lowest up. Made the first time: ask for it before the audio starts. */
inline const std::array<PlateMode, PLATE_MODES>& plateModes()
{
    static const auto modes = []
    {
        std::vector<PlateMode> all;
        for (int m = 1; m < PLATE_ORDER; ++m)
            for (int n = 0; n <= m; ++n)
                for (const int sign : { 1, -1 })
                    if (m != n || sign > 0) all.push_back ({ m, n, sign, (m * m + n * n) * (sign < 0 ? 1.035 : 1.0) });     // the pair, slightly apart
        std::stable_sort (all.begin(), all.end(), [] (const PlateMode& a, const PlateMode& b) { return a.pitch < b.pitch; });
        std::array<PlateMode, PLATE_MODES> first;
        std::copy_n (all.begin(), PLATE_MODES, first.begin());
        return first;
    }();
    return modes;
}

/** How much each mode moves at x, y (0..1), -1..1. The plate is not even (thicker towards one side): with a perfect square, eight places would sound the same. */
inline std::array<double, PLATE_MODES> plateShapes (double x, double y) noexcept
{
    constexpr double PI = 3.14159265358979323846;
    const double u = (x + 0.11 * std::sin (PI * x)) * PI, v = (y - 0.07 * std::sin (PI * y)) * PI;
    std::array<double, PLATE_ORDER> cu {}, cv {};
    for (size_t i = 0; i < (size_t) PLATE_ORDER; ++i) { cu[i] = std::cos ((double) i * u); cv[i] = std::cos ((double) i * v); }
    std::array<double, PLATE_MODES> out {};
    const auto& modes = plateModes();
    for (size_t j = 0; j < (size_t) PLATE_MODES; ++j)
    {
        const auto m = (size_t) modes[j].m, n = (size_t) modes[j].n;
        out[j] = (cu[m] * cv[n] + modes[j].sign * cu[n] * cv[m]) / 2;
    }
    return out;
}

} // namespace clinamen
