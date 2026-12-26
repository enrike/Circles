// Clinamen — the bank of bands of Spectral and Breath: rows of frequency, read through a soft window centred on the pitch
// (web/index.html, `Synth.spec`). No JUCE.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The pad keeps one bank for both, as in the web: from one source to the other the bands go on from where they are.
#pragma once

#include "../Random.h"
#include "Tables.h"

namespace clinamen
{

enum class BandKind { Continuous, Scale, Harmonic };

/** What Spectral and Breath are told. */
struct BandSettings
{
    BandKind kind = BandKind::Continuous;
    double note = 57.0;                          // MIDI, at 0 st
    double shimmer = 0.2;                        // 0..1: how much each band comes and goes by itself
    double st = 0.0;                             // the centre of the window
    double detune = 0.0;                         // semitones. The bands are at fixed pitches, so it moves them all
    double lowest = -12.0;                       // Harmonic: the series is of this pitch
    const double* scale = nullptr;               // Scale: its notes within the octave, ascending, and how many
    int scaleNotes = 0;
};

class Bands
{
public:
    static constexpr int MAX = 16;
    static constexpr double LEVEL = 0.36;        // as loud as Lines

    /** Where each band starts and how fast it shimmers: once, before prepare(). */
    void seed (Random& random) noexcept
    {
        for (auto& b : bands)
        {
            b.phase = random.next() * 0.5 + 0.5;
            b.shimmerPhase = (float) ((random.next() * 0.5 + 0.5) * 6.283);
            b.shimmerRate = (0.12 + (random.next() * 0.5 + 0.5) * 0.8) * 6.283;
        }
    }
    void prepare (double sampleRate) noexcept
    {
        sr = sampleRate;
        for (auto& b : bands)
        {
            b.shimmerStep = (float) (b.shimmerRate / sr);
            b.level = 0;
        }
    }

    /** One piece. step (band, its relative width, cycles per sample) -> cycles per sample, under 1; only asked for the bands that sound. */
    template <typename Step>
    void render (float* out, int n, const BandSettings& s, Step&& step) noexcept
    {
        target.fill (0);
        place (s);
        double power = 0;
        for (size_t j = 0; j < (size_t) MAX; ++j)
        {
            auto& b = bands[j];
            b.shimmerPhase = (float) (b.shimmerPhase + (double) b.shimmerStep * n);
            if (b.shimmerPhase > 6.2831853) b.shimmerPhase = (float) (b.shimmerPhase - 6.2831853);
            target[j] = (float) (target[j] * (1 - s.shimmer * 0.5 * (1 + std::sin ((double) b.shimmerPhase))));
            power += (double) target[j] * target[j];
        }
        const double norm = LEVEL / std::sqrt (std::max (1.0, power));
        std::fill (out, out + n, 0.0f);
        for (size_t j = 0; j < (size_t) MAX; ++j)
        {
            auto& b = bands[j];
            const double to = target[j] * norm;
            double a = b.level;
            b.level = (float) to;
            if (a < 1e-5 && to < 1e-5) continue;
            const double inc = step ((int) j, (double) b.width, b.freq / sr), da = (to - a) / n;
            for (int i = 0; i < n; ++i)
            {
                b.phase += inc;
                if (b.phase >= 1) b.phase -= 1;
                out[i] = (float) (out[i] + tables.sine (b.phase) * a);
                a += da;
            }
        }
    }

private:
    /** The rows inside the window. A row keeps its band while the window moves, and enters and leaves it at zero level. */
    void place (const BandSettings& s) noexcept
    {
        const auto row = [&] (int r, double st, double window, double width)
        {
            const double d = std::abs (st - s.st) / window;
            if (d >= 1) return;
            const auto j = (size_t) (r & (MAX - 1));
            const double c = std::cos (d * 3.14159265358979323846 / 2);
            target[j] = (float) (c * c);
            bands[j].freq = (float) noteFrequency (s.note, st + s.detune, sr);
            bands[j].width = (float) width;
        };
        if (s.kind == BandKind::Harmonic)
        {
            const double h0 = std::pow (2.0, (s.st - s.lowest) / 12), w = std::min (12.0, 12 / 0.6931471805599453 * std::asinh (7.5 / h0));
            const double last = h0 * std::pow (2.0, w / 12);
            for (int h = std::max (1, (int) std::floor (h0 * std::pow (2.0, -w / 12))); h <= last; ++h)
                row (h, s.lowest + 12 * std::log2 ((double) h), w, 1.0 / h);
        }
        else if (s.kind == BandKind::Scale)
        {
            const int notes = s.scaleNotes;
            const double w = std::min (12.0, 96.0 / notes);
            const int end = ((int) std::floor ((s.st + w) / 12) + 1) * notes;
            for (int octave = (int) std::floor ((s.st - w) / 12), r = octave * notes; r < end; ++octave)
                for (int k = 0; k < notes; ++k, ++r) row (r, 12 * octave + s.scale[k], w, 0.12);
        }
        else
        {
            const double last = (s.st + 3) / 0.375;
            for (int r = (int) std::floor ((s.st - 3) / 0.375); r <= last; ++r) row (r, r * 0.375, 3, 0.022);
        }
    }

    struct Band
    {
        double phase = 0.0, shimmerRate = 0.0;                       // radians per second
        float freq = 220.0f, width = 0.0f, level = 0.0f;
        float shimmerPhase = 0.0f, shimmerStep = 0.0f;
    };
    const Tables& tables = Tables::get();
    double sr = 48000.0;
    std::array<Band, MAX> bands {};
    std::array<float, MAX> target {};
};

} // namespace clinamen
