// Clinamen — the output limiter (web/index.html, `Limiter`). No JUCE, no allocation after prepare().
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace clinamen
{

/** Both channels alike: over CEILING it lowers the volume, never bends the wave. The sound goes out 3 ms late, so that the gain is already down
    when a peak comes; it recovers in ~400 ms. */
class Limiter
{
public:
    static constexpr double CEILING = 0.89;                       // -1 dBFS

    /** How many samples there are in the 3 ms. The sound comes out one less than this late: latency(). */
    static int window (double sampleRate) { return std::max (8, (int) std::floor (0.003 * sampleRate + 0.5)); }
    static int latency (double sampleRate) { return window (sampleRate) - 1; }

    void prepare (double sampleRate)
    {
        N = window (sampleRate);
        up = 1 - std::exp (-1 / (0.4 * sampleRate));
        const auto n = (size_t) N;
        l.assign (n, 0.0f);
        r.assign (n, 0.0f);
        g.assign (n, 1.0f);
        v.assign (n, 0.0f);
        at.assign (n, 0);
        sum = N;
        gain = 1;
        t = 0;
        head = size = 0;
        quiet = N;
    }

    /** Nothing is left inside: with silence coming in, silence goes out. */
    bool empty() const noexcept { return quiet >= N; }

    void process (float* L, float* R, int n) noexcept
    {
        for (int i = 0; i < n; ++i, ++t)
        {
            const auto k = (size_t) (t % N), o = (size_t) ((t + 1) % N);     // o: the oldest sample, N - 1 back
            const double x = std::max (std::abs (L[i]), std::abs (R[i])), need = x > CEILING ? CEILING / x : 1.0;
            quiet = x > 0 ? 0 : std::min (N, quiet + 1);
            // the lowest gain needed in the last N samples: a queue in which each one is higher than the one before
            if (size > 0 && at[(size_t) head] <= t - N) { head = (head + 1) % N; --size; }
            while (size > 0 && v[(size_t) ((head + size - 1) % N)] >= need) --size;
            const auto e = (size_t) ((head + size++) % N);
            v[e] = (float) need;
            at[e] = t;
            const double m = v[(size_t) head];
            gain = m < gain ? m : gain + (m - gain) * up;
            sum -= g[k];                                                     // the mean of the last N gains is the ramp
            g[k] = (float) gain;
            sum += g[k];
            const double a = sum / N;
            l[k] = L[i];
            r[k] = R[i];
            L[i] = (float) (l[o] * a);
            R[i] = (float) (r[o] * a);
        }
    }

private:
    int N = 8, head = 0, size = 0, quiet = 8;
    long long t = 0;
    double gain = 1, sum = 8, up = 0;
    std::vector<float> l, r, g, v;      // the 3 ms; the last gains; the queue of the lowest one needed, with when (at)
    std::vector<long long> at;
};

} // namespace clinamen
