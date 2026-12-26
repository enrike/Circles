// Clinamen — what the synthesis sources share: two tables of one cycle, and the pitch of a note (web/index.html, `Synth`). No JUCE.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The sources started as SonicPen's SonicEngine. Each one is one voice, of one pad, and knows nothing of pads: it gets numbers and fills a buffer.
// JavaScript counts in double, except what it keeps in a Float32Array: here, double and float in the same places, so that both can be compared.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace clinamen
{

class Tables
{
public:
    static constexpr int SIZE = 4096;

    /** Built the first time: ask for it before the audio starts. */
    static const Tables& get()
    {
        static const Tables t;
        return t;
    }

    /** One cycle, phase in [0, 1). */
    double sine (double phase) const noexcept { return read (sin, phase); }
    double reed (double phase) const noexcept { return read (rich, phase); }

private:
    Tables()
    {
        double top = 0;
        for (int i = 0; i <= SIZE; ++i)
        {
            const double x = (double) i / SIZE * 2 * 3.14159265358979323846;
            double v = 0;
            for (int h = 1; h <= 9; ++h) v += std::sin (x * h) / std::pow ((double) h, 1.15) * (h % 2 != 0 ? 1 : 0.55);
            sin[(size_t) i] = (float) std::sin (x);
            rich[(size_t) i] = (float) v;
            top = std::max (top, std::abs (v));
        }
        for (auto& v : rich) v = (float) (v / top);
    }

    using Table = std::array<float, SIZE + 1>;
    static double read (const Table& t, double phase) noexcept
    {
        const double x = phase * SIZE;
        const auto i = (size_t) x;
        const double a = t[i], b = t[i + 1];
        return a + (b - a) * (x - (double) i);
    }
    Table sin {}, rich {};
};

/** Hz of a MIDI note plus some semitones, within what can sound. */
inline double noteFrequency (double note, double st, double sampleRate) noexcept
{
    return std::max (20.0, std::min (sampleRate * 0.4, 440 * std::pow (2.0, (note - 69 + st) / 12)));
}

} // namespace clinamen
