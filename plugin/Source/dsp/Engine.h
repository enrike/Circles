// Clinamen — the engine (port of `Engine` in web/index.html, <script id="worklet">, frozen at 213b879). No JUCE, no DOM.
// Runs on the audio thread: no locks and no allocations after prepare().
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Stage 1 of the port: one pad that plays a sample. Its circle does not move and nothing else is near, so its level is fixed
// (`Pad::prox`); motion, distance, the grid, the other sources, the plate and the limiter come in stage 2.
#pragma once

#include "Limiter.h"

#include <array>
#include <vector>

namespace clinamen
{

/** A sound of the library: mono, as the web mixes it on loading. Read-only while the engine has it. */
struct SampleData
{
    std::vector<float> data;
    double sr = 48000.0;
};

struct EngineParams
{
    bool playing = false;
    double vol = 0.8;            // master, linear (the web's `vol`)
};

/** JavaScript counts in double: so do these. Only the audio blocks and the samples are float (Float32Array). */
struct Pad
{
    const SampleData* sample = nullptr;
    double x = 0.5;              // the circle, 0..1: the pan
    double pitch = 0.0;          // semitones (stage 2: from the circle's height)
    double prox = 1.0;           // 0..1: the volume (stage 2: how close the nearest circle is)
    double t0 = 0.0, t1 = 1.0;   // region
    double vol = 0.8511380382;   // -1.4 dB, the web's default
    bool reverse = false, loopXfade = false;

    double pos = -1.0, env = 0.0, pg = 0.0, gl = 0.0, gr = 0.0;   // running state
};

class Engine
{
public:
    /** The engine always works in blocks of 128, as the web, whatever the host asks for: what is left over waits for the next
        call. So the output is the same with any block size, it can be compared with the web's, and nothing is delayed. */
    static constexpr int QUANTUM = 128;

    void prepare (double sampleRate);
    /** The limiter needs to see 3 ms ahead: the output is that late. To be told to the host. */
    static int latency (double sampleRate) { return Limiter::latency (sampleRate); }
    void process (float* outL, float* outR, int n, const EngineParams&) noexcept;

    Pad pad;                     // set before prepare(); stage 2: 32 of them, through a queue of commands

private:
    void quantum (const EngineParams&) noexcept;
    void samplePad (Pad&, bool playing) noexcept;
    void master (const EngineParams&) noexcept;

    double sr = 48000.0;
    double fadeStep = 0.0, envStep = 0.0, smooth = 0.0, volSmooth = 0.0;
    double gain = 0.0;           // Play / Stop fade, 30 ms
    double vol = -1.0;           // the master as it is now, on its way to EngineParams::vol; < 0 = not taken yet
    Limiter limiter;
    std::array<float, QUANTUM> L {}, R {};
    int used = QUANTUM;          // how much of L, R has gone out
};

} // namespace clinamen
