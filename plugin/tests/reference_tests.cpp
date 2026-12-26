// Clinamen — engine tests: the C++ engine against the web's, from what plugin/tests/web/make-reference.js saved.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Checks.h"
#include "dsp/Grid.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>

using namespace clinamen;

template <typename T>
static std::vector<T> readRef (const std::string& name)
{
    std::ifstream f (std::string (CLINAMEN_REFERENCE_DIR) + "/" + name, std::ios::binary | std::ios::ate);
    const auto bytes = f ? (size_t) f.tellg() : 0;
    std::vector<T> v (bytes / sizeof (T));
    f.seekg (0);
    f.read (reinterpret_cast<char*> (v.data()), (std::streamsize) (v.size() * sizeof (T)));
    check (! v.empty(), name + ": " + std::to_string (v.size()) + " numbers");
    return v;
}

static std::string sci (double v)
{
    char s[32];
    std::snprintf (s, sizeof (s), "%.1e", v);
    return s;
}

/** Rows of grid, scale, cents, lo, hi, st, held (NaN: no note yet), the note. */
static void gridTest()
{
    const auto v = readRef<double> ("grid.ref");
    double worst = 0;
    for (size_t i = 0; i + 8 <= v.size(); i += 8)
    {
        const double* r = &v[i];
        const auto held = std::isnan (r[6]) ? std::nullopt : std::optional<double> (r[6]);
        worst = std::max (worst, std::abs (travelPitch ((ixi::PitchGrid) (int) r[0], (int) r[1], r[5], r[3], r[4], r[2], held) - r[7]));
    }
    check (worst < 1e-9, "the note of a circle that travels, as the web's: at most " + sci (worst) + " st away in " + std::to_string (v.size() / 8) + " notes");
}

void referenceTests (double)
{
    gridTest();
}
