// Clinamen — the field as a plate: each mode is a resonator (port of `Plate` in web/index.html). No JUCE. SPDX-License-Identifier: GPL-3.0-or-later
//
// The sound of a pad goes in at its square and comes out at its circle. The place of the square decides how strongly each mode is driven, the
// place of the circle how much of each is heard. Every pad rings its own copy of the plate, so that its volume can be kept: a pad sounds as loud
// with the plate as without it, and only the distance between circles sets its volume; the pan is the circle's too. And so that the square is
// heard whatever the note, a pad also rubs the plate where it is, with a noise as loud as the pad.
#pragma once

#include "PlateShapes.h"

#include <cstdint>

namespace clinamen
{

class Plate
{
public:
    static constexpr int PADS = 32, BLOCK = 128;                           // always blocks of 128: the gains move once per block

    struct Settings { double amount = 0.0, size = 0.5, ring = 0.5, damp = 0.5; };       // 0..1; size: PLATE_SIZE_MIN..MAX

    Plate();
    void prepare (double sampleRate) noexcept;                             // silent, and dry until it has come in again

    /** Off, nothing of it has to run: not even begin() and end(). */
    bool isOn (const Settings& s) const noexcept { return s.amount > 0 || mix > 0; }
    bool isRinging() const noexcept { return alive; }
    /** Everything that rings stops at once. */
    void clear() noexcept;

    /** What a pad gives in a block. left, right: with its pan, whose gains end at gainL, gainR; mono: the same without it. */
    struct Input
    {
        double squareX = 0.5, squareY = 0.5, circleX = 0.5, circleY = 0.5;
        const float *mono = nullptr, *left = nullptr, *right = nullptr;
        double gainL = 1.0, gainR = 1.0;
        bool struck = false;                                               // it comes in blows: its volume is compared over a longer time
    };
    /** In every block: begin, the pads that sound, end (what still rings of the others). The sound is added to L, R, with and without the plate. */
    void begin (const Settings&) noexcept;
    void pad (int slot, const Input& in, float* L, float* R) noexcept { run (slot, &in, L, R); }
    void end (float* L, float* R) noexcept;

    /** How much each mode rings after end(), of all the pads together: for the sand. */
    const std::array<float, PLATE_MODES>& levels() const noexcept { return level; }

    // for the tests
    bool rings (int slot) const noexcept { return own[(size_t) slot].rings; }
    double gain (int slot) const noexcept { return own[(size_t) slot].gain; }
    double rub (int slot) const noexcept { return own[(size_t) slot].rough; }

private:
    using Modes = std::array<float, PLATE_MODES>;
    using Block = std::array<float, BLOCK>;

    /** The copy of the plate that a pad rings. */
    struct Own
    {
        Modes in {}, inTo {};                                              // how strongly the square drives each mode, and where that goes
        Modes out {}, outTo {};                                            // how much of each the circle hears
        Modes a {}, b {};                                                  // the resonators: a turning vector each
        double squareX = -1.0, squareY = -1.0, circleX = -1.0, circleY = -1.0;      // -1: not taken yet
        float panL = 0.0f, panR = 0.0f;
        float gain = 1.0f, dry = 0.0f, wet = 0.0f;                         // the gain that keeps the volume: power without and with the plate
        float power = 0.0f, envelope = 0.0f, rough = 0.0f;                 // of the rub: its input's power, what it follows, its level
        uint32_t seed = 0;                                                 // each pad has its own noise
        bool rings = false, done = false;

        void stop() noexcept;
        void placeSquare (double x, double y) noexcept;
        void placeCircle (double x, double y) noexcept;
    };
    void run (int slot, const Input*, float* L, float* R) noexcept;
    double resonate (Own&, bool sounding, const float* mono, const float* noise, Block& out) noexcept;

    double sr = 48000.0;
    std::array<Own, PADS> own {};
    Modes cosine {}, sine {}, drive {}, rubDrive {}, rubPower {}, level {};        // of each mode: its turn, what goes in, how much it rings
    double size = -1.0, ring = -1.0, damp = -1.0;
    double from = 0.0, mix = 0.0;                                          // Amount at the start and at the end of the block
    bool alive = false;
};

} // namespace clinamen
