// Clinamen — the note of a circle that travels (web/index.html, <script id="pitchgrid">: `quantisePitch`, `gridLine`, `travelPitch`).
// The grid and its scales are the guide's (ixi/snippets/PitchGrid.h); here, what it does not have. No JUCE, no allocation.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../ixi/snippets/PitchGrid.h"

#include <optional>

namespace clinamen
{

/** The pitch that sounds at a height. In Clinamen nothing is dropped on the pitch axis (the circles travel), so Cents acts on the sounding
    pitch too, unlike in the guide's quantisePitch: it goes to the tick of the ruler (10 or 50 cents). */
inline double pitchAt (ixi::PitchGrid grid, int scale, double st, double lo, double hi, double centsStep) noexcept
{
    if (grid == ixi::PitchGrid::Cents)
        return std::max (lo, std::min (hi, std::floor (st * 100 / centsStep + 0.5) * centsStep / 100));
    return ixi::quantisePitch (grid, scale, st, lo, hi);
}

/** The line of the grid (Scale or Harmonic) next to st: the highest one not above it (dir -1) or the lowest one not below it (dir 1), if there is one. */
inline std::optional<double> gridLine (ixi::PitchGrid grid, int scale, double st, double lo, double hi, int dir) noexcept
{
    if (grid == ixi::PitchGrid::Harmonic)
    {
        const double f = std::pow (2.0, (st - lo) / 12);
        const int n = ixi::harmonicCount (lo, hi), h = (int) (dir < 0 ? std::floor (f + 1e-9) : std::ceil (f - 1e-9));
        if (h < 1 || h > n) return {};
        return ixi::harmonicSemitones (lo, h);
    }
    std::optional<double> best;
    ixi::forEachScaleNote (scale, lo, hi, [&] (double note, bool)
    {
        if ((note - st) * dir >= -1e-9 && (! best || (note - *best) * dir < 0)) best = note;
    });
    return best;
}

/** The pitch of a circle that travels: in Scale and Harmonic it takes a note when it touches its line, and keeps it (held) until it touches another
    one, so what is seen and what is heard agree. Without a note yet, or after a jump (more than half the field, as when it wraps), the nearest one. */
inline double travelPitch (ixi::PitchGrid grid, int scale, double st, double lo, double hi, double centsStep, std::optional<double> held) noexcept
{
    const double near = pitchAt (grid, scale, st, lo, hi, centsStep);
    if ((grid != ixi::PitchGrid::Scale && grid != ixi::PitchGrid::Harmonic) || ! held) return near;
    const auto down = gridLine (grid, scale, st, lo, hi, -1), up = gridLine (grid, scale, st, lo, hi, 1);
    if (down && std::abs (*held - *down) < 1e-4) return *down;           // 1e-4: the UI has it as a float
    if (up && std::abs (*held - *up) < 1e-4) return *up;
    const auto next = *held < st ? down : up;                            // it has gone past its neighbours: the last line it crossed
    return std::abs (*held - st) > (hi - lo) / 2 || ! next ? near : *next;
}

} // namespace clinamen
