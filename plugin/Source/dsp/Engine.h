// Clinamen — the engine (port of `Engine` in web/index.html, <script id="worklet">, frozen at 213b879). No JUCE, no DOM.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Threads:
//  - audio: process(). No locks and no allocations after prepare(). It owns the pads and moves their circles.
//  - message: sends commands through a queue (push), hands the settings over with every process() (EngineParams) and reads Status.
//
// Here: motion, distance, grid, Sample and what every source shares. The other sources, each in its file, in sources/.
// The plate, in Plate.h.
#pragma once

#include "Commands.h"
#include "Grid.h"
#include "Limiter.h"
#include "Plate.h"
#include "Random.h"
#include "sources/Blows.h"
#include "sources/Breath.h"
#include "sources/Klang.h"
#include "sources/Lines.h"
#include "sources/Pluck.h"
#include "sources/Spectral.h"

#include <array>
#include <atomic>
#include <optional>
#include <vector>

namespace clinamen
{

constexpr int MAX_PADS = Plate::PADS;
constexpr int MAX_SAMPLES = 512;     // of the library, as SpinDrum
constexpr double UNITS_H = 600.0;    // the height of the field in units: distances and speeds are in them
constexpr double HANDLE_K = 0.6;     // units per second of a circle, per unit of its handle (Speed 1x)

/** A sound of the library: mono, as the web mixes it on loading. Read-only while the engine has it. */
struct SampleData
{
    std::vector<float> data;
    double sr = 48000.0;
};

/** The settings, with the web's defaults. */
struct EngineParams
{
    bool playing = false;
    double vol = 0.8;                                  // master, linear
    double speed = 1.0;
    double reach = 200.0;                              // units: from here on, a circle is not heard by another one
    double pitchMin = -12.0, pitchMax = 12.0;          // semitones at the bottom and at the top of the field
    ixi::PitchGrid grid = ixi::PitchGrid::Off;
    int scale = ixi::kDefaultScale;
    double centsStep = 10.0;
    double aspect = 4.0 / 3.0;                         // the field's width over its height
    bool bounce = false, freeze = false;
    Plate::Settings plate;                             // off, as in the web's engine: the app turns it on
};

/** JavaScript counts in double: so do these. Only the audio blocks and the samples are float (Float32Array). */
struct Pad
{
    // what the message thread sets (PadChange has the same names)
    bool active = false;
    double x = 0.5, y = 0.5;                           // the circle, 0..1 from the top left: pan and pitch
    double hx = 0.5, hy = 0.5;                         // the square
    double ha = 0.0, hm = 0.0, sx = 1.0, sy = 1.0;
    int held = 0;
    double tx = 0.0, ty = 0.0;
    int sample = 0;
    double t0 = 0.0, t1 = 1.0;
    bool reverse = false, loopXfade = false, muted = false;
    double vol = 0.85, detune = 0.0;
    Source src = Source::Sample;
    double note = 57.0, tone = 0.15, glide = 0.35;
    int bands = 0;
    double shimmer = 0.2, ringTime = 0.55, bright = 0.55, rate = 2.0;
    double partials = 8.0, harmonic = 0.0, decay = 0.5, attack = 0.0, blows = 0.0;
    bool sync = false;

    // running state
    double d = 0.0, prox = 0.0;                        // how near the nearest circle is: units, and 0..1 (the volume)
    double born = 1.0;                                 // 0..1: a new circle grows from nothing
    double line = 0.0;                                 // the pitch of its circle on the grid, semitones
    double dr = 0.0;                                   // -1..1: how much of its Detune it has now
    double drTo = 0.0, drWait = 0.0;                   // where it wanders to, and samples until it changes its mind (sources with no blows nor loops)
    double level = 0.0;                                // 0..1, as heard now (not of Sample: there it is pg)
    double pos = -1.0, env = 0.0, pg = 0.0, gl = 0.0, gr = 0.0;
    uint32_t starts = 0;                               // +1 each time that its sound starts again
    bool dying = false;                                // removed, fading out: its slot is not free yet
    std::optional<PadChange> next;                     // the new pad that waits for the slot of a dying one
    std::optional<PadChange> hold;                     // a change that would cut the sound: it waits until this has faded out
};

/** What the interface sees, written by the audio thread after every process() (the web's snapshot). */
struct Status
{
    struct Pad
    {
        std::atomic<bool> active { false };
        std::atomic<float> x { 0.5f }, y { 0.5f };     // where the circle is now
        std::atomic<float> d { 0.0f };                 // its diameter, units
        std::atomic<float> level { 0.0f };             // 0..1, as heard now
        std::atomic<float> phase { 0.0f };             // of the playhead in the region, from left to right; of Pluck and Klang, beat()
        std::atomic<float> line { 0.0f };              // its note, semitones
        std::atomic<float> sx { 1.0f }, sy { 1.0f };
        std::atomic<uint32_t> starts { 0 };
    };
    std::array<Pad, MAX_PADS> pads;
    std::atomic<uint32_t> blocks { 0 };                // +1 every time that all this is written: the engine runs
    std::atomic<uint32_t> taken { 0 };                 // how many orders had been taken when it was written (Engine::sent)
    std::array<std::atomic<float>, PLATE_MODES> plate {};      // how much each mode of the plate rings; 0 with the plate off
};

class Engine
{
public:
    Engine();

    Status status;

    /** The engine always works in blocks of 128, as the web, whatever the host asks for: what is left over waits for the next
        call. So the output is the same with any block size, it can be compared with the web's, and nothing is delayed. */
    static constexpr int QUANTUM = Plate::BLOCK;

    /** Before the first process(), and when the sample rate changes: the pads stay as they are, their sound starts again. */
    void prepare (double sampleRate);
    /** The limiter needs to see 3 ms ahead: the output is that late. To be told to the host. */
    static int latency (double sampleRate) { return Limiter::latency (sampleRate); }
    void process (float* outL, float* outR, int n, const EngineParams&) noexcept;

    /** From the message thread. False when the queue is full: nothing is sent. */
    bool push (const Command& c) noexcept { return commands.push (c); }
    /** From the message thread: how many orders have been sent, ever. Once Status::taken gets there, the status is later than all of them. */
    uint32_t sent() const noexcept { return commands.written(); }
    /** From the message thread: a removed sample that no pad has any more. The engine will not touch it again. */
    bool popReleased (int& id) noexcept { return released.pop (id); }

    /** Only for the audio thread, or while nothing plays (tests). */
    const Pad& pad (int slot) const noexcept { return pads[(size_t) slot]; }
    /** Pluck, Klang: how far the next blow of Repeat is, 0..1; -1 = none is coming. As pad(). */
    double beat (int slot) const noexcept;
    const Plate& getPlate() const noexcept { return plate; }

private:
    void quantum() noexcept;
    void publish() noexcept;
    void handle (const Command&) noexcept;
    void setPad (int slot, const PadChange&) noexcept;
    bool cuts (const Pad&, const PadChange&) const noexcept;
    bool audible (const Pad&) const noexcept;
    void settle (int slot, bool now) noexcept;
    void restart (Pad&) const noexcept;
    void takeLine (Pad&, std::optional<double> held) const noexcept;
    void move (double dt) noexcept;
    double pitch (const Pad& pd) const noexcept { return pd.line + pd.dr * pd.detune / 100; }
    void wander (Pad&) noexcept;
    void samplePad (int slot) noexcept;
    void synthPad (int slot) noexcept;
    float* outL() noexcept { return plateOn ? padL.data() : L.data(); }       // where a pad writes: through the plate, on its own
    float* outR() noexcept { return plateOn ? padR.data() : R.data(); }
    void beginPad() noexcept;
    void endPad (int slot, bool struck) noexcept;
    void freeSynth (int slot) noexcept;
    void master() noexcept;
    const SampleData* findSample (int id) const noexcept;

    void sweep() noexcept;

    Queue<Command, 1024> commands;
    Queue<int, 1024> released;
    EngineParams p;
    std::array<Pad, MAX_PADS> pads {};
    struct Loaded { int id = 0; const SampleData* data = nullptr; bool removed = false; };
    std::array<Loaded, MAX_SAMPLES> samples {};        // the first numSamples
    int numSamples = 0, numRemoved = 0;

    double sr = 48000.0;
    double fadeStep = 0.0, envStep = 0.0, cutStep = 0.0, smooth = 0.0, volSmooth = 0.0;
    double gain = 0.0;           // Play / Stop fade, 30 ms
    double vol = -1.0;           // the master as it is now, on its way to EngineParams::vol; < 0 = not taken yet
    Limiter limiter;
    std::array<Lines, MAX_PADS> lines;                 // the voices of each pad
    std::array<Bands, MAX_PADS> bands;                 // of Spectral and Breath
    std::array<Breath, MAX_PADS> breath;
    std::array<Blows, MAX_PADS> blows;                 // of Pluck and Klang
    Pluck pluck;                                       // one for all: they share the strings
    std::array<Klang, MAX_PADS> klang;
    Random random;               // one series for everything, as in the web: who asks first matters
    double clock = -1.0;         // samples since Play, for the synced pads; -1 = stopped
    Plate plate;
    bool plateOn = false;        // in this block
    std::array<float, QUANTUM> padL {}, padR {}, mono {};      // one pad, for the plate
    std::array<float, QUANTUM> L {}, R {};
    int used = QUANTUM;          // how much of L, R has gone out
};

} // namespace clinamen
