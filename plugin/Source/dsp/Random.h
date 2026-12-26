// Clinamen — the engine's own random numbers, the same as the web's (`Synth.rnd`). SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace clinamen
{

/** xorshift: always the same series. */
class Random
{
public:
    /** -1..1 */
    double next() noexcept
    {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return seed / 4294967295.0 * 2 - 1;
    }

private:
    uint32_t seed = 0x9e3779b9u;
};

} // namespace clinamen
