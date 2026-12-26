// Clinamen — when a struck source, Pluck or Klang, is struck (web/index.html, `Synth.trigger` and `Engine.beat`). No JUCE.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>

namespace clinamen
{

/** Of one pad. It is struck while its circle meets another one, `rate` times per second; with rate 0 once per meeting, when the circles are closest. */
class Blows
{
public:
    void prepare (double sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept { met = false; }

    /** Once per piece of n samples: is it struck now? near: 0..1, how close the nearest circle is.
        clock: samples since Play, or -1 when it does not follow it. With it, the blows fall on the multiples of the period: the same for every pad. */
    bool next (double rate, double near, int n, double clock) noexcept
    {
        if (near < 0.001) { met = false; return false; }
        const double period = rate > 0 ? sr / rate : 0;
        if (clock >= 0 && rate > 0)
        {
            const double blow = std::ceil (clock / period) * period;
            met = true;
            armed = false;
            low = (float) near;
            wait = blow - clock > 0 ? blow - clock : period;             // for when Sync goes off
            return blow < clock + n;
        }
        if (! met)                                                       // they meet
        {
            met = true;
            wait = period;
            high = low = (float) near;
            still = 0;
            armed = ! (rate > 0 || near > 0.05);
            return ! armed;
        }
        if (rate > 0)
        {
            wait = std::min (wait, period) - n;
            if (wait > 0) return false;
            wait += period;
            return true;
        }
        if (armed)
        {
            if (near > high + 1e-5) { high = (float) near; still = 0; }
            else if (near < high - 0.002 || (still += n) > sr * 0.15)    // they part, or stay there
            {
                armed = false;
                low = (float) near;
                return true;
            }
        }
        else if (near < low) low = (float) near;
        else if (near > low + 0.02) { armed = true; high = (float) near; still = 0; }
        return false;
    }

    /** How far the next blow of `rate` is, 0..1; -1 when none is coming. */
    double beat (double rate) const noexcept { return rate > 0 && met ? std::max (0.0, std::min (1.0, 1 - wait * rate / sr)) : -1.0; }

private:
    double sr = 48000.0, wait = 0.0;                                     // samples to the next blow
    float high = 0.0f, low = 0.0f;                                       // the closest and the farthest they have been
    int still = 0;                                                       // samples without coming closer
    bool met = false, armed = false;
};

} // namespace clinamen
