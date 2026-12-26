// Clinamen — sand on the plate (Chladni): it gathers where the plate stands still, for the modes that are ringing now. In silence it stays.
// Its colour is what the plate does at that place: which modes a square put there wakes, low (red) to high (violet).
// From `sand` in web/index.html. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>
#include "../dsp/PlateShapes.h"

namespace clinamen
{

class Sand
{
public:
    /** How much each mode rings now, and the seconds since the last time. True when the figure has to change. */
    bool hear (const std::array<float, PLATE_MODES>& level, double dt);
    /** The grains over `back` (RGB, in physical pixels), each one a square of `size` pixels, never smoothed. Made again when the figure or `back` change.
        `front`: what `back` already has and the grains must stay under (ARGB, the same size), or none. */
    const juce::Image& over (const juce::Image& back, const juce::Image& front, int size);
    static constexpr float GRAIN = 2;                          // px

private:
    void prepare();

    static constexpr int W = 160, H = 120, N = W * H;          // the coarse grid
    std::array<float, PLATE_MODES> energy {};
    std::vector<float> shape, field;                           // each mode at each place, squared; how many grains there are
    std::vector<uint8_t> tone;                                 // the colour of each place
    std::vector<float> grain;                                  // each pixel's own number, 0..1
    std::vector<uint16_t> cell;                                // the place of the coarse grid under each pixel
    int columns = 0, rows = 0;
    juce::Image picture, shownBack;
    bool changed = false;
};

} // namespace clinamen
