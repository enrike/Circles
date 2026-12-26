// Clinamen — what the message thread tells the audio thread. No JUCE, no locks. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <atomic>
#include <cstdint>
#include <optional>
#include <vector>

namespace clinamen
{

struct SampleData;

/** What a pad sounds with; the numbers are the web's. From Pluck on: struck, and then they ring by themselves. */
enum class Source { Sample, Lines, Spectral, Breath, Pluck, Klang };
constexpr int NUM_SOURCES = 6;

/** Some fields of a pad: the ones that change (the web's `setPad (i, f)`). */
struct PadChange
{
    std::optional<bool> active;                        // true: a new pad; false: removed
    std::optional<double> x, y;                        // its circle, 0..1
    std::optional<double> hx, hy;                      // its square, 0..1: where its sound goes into the plate
    std::optional<double> ha, hm;                      // the circle's direction (radians) and speed (the handle's length, units)
    std::optional<double> sx, sy;                      // +-1: turned round by a bounce
    std::optional<int> held;                           // 1 = carried by hand to tx, ty; 2 = let go
    std::optional<double> tx, ty;
    std::optional<int> sample;                         // id in the library, 0 = none
    std::optional<double> t0, t1;                      // region, 0..1
    std::optional<bool> reverse, loopXfade, muted;
    std::optional<double> vol;                         // linear
    std::optional<double> detune;                      // cents, of every source
    std::optional<Source> src;
    // the other sources than Sample: 0..1 where nothing else is said
    std::optional<double> note;                        // MIDI: what it plays at 0 st, as an oscillator has no pitch of its own
    std::optional<double> tone, glide;                 // Lines
    std::optional<int> bands;                          // Spectral, Breath: continuous, of the scale, harmonic
    std::optional<double> shimmer;
    std::optional<double> ringTime, bright, rate;      // Pluck; rate: blows per second, 0 = once per meeting
    std::optional<double> partials, harmonic, decay, attack, blows;     // Klang; 2..12 partials; blows: its rate
    std::optional<bool> sync;                          // Pluck, Klang: the blows follow the clock of Play

    /** Calls fn (a field of to, the same field of from) for all of them. `to` can be a Pad: its fields have the same names. */
    template <typename To, typename From, typename Fn>
    static void forEachField (To& to, const From& from, Fn&& fn)
    {
        fn (to.active, from.active);
        fn (to.x, from.x);               fn (to.y, from.y);
        fn (to.hx, from.hx);             fn (to.hy, from.hy);
        fn (to.ha, from.ha);             fn (to.hm, from.hm);
        fn (to.sx, from.sx);             fn (to.sy, from.sy);
        fn (to.held, from.held);
        fn (to.tx, from.tx);             fn (to.ty, from.ty);
        fn (to.sample, from.sample);
        fn (to.t0, from.t0);             fn (to.t1, from.t1);
        fn (to.reverse, from.reverse);   fn (to.loopXfade, from.loopXfade);   fn (to.muted, from.muted);
        fn (to.vol, from.vol);
        fn (to.detune, from.detune);
        fn (to.src, from.src);           fn (to.note, from.note);
        fn (to.tone, from.tone);         fn (to.glide, from.glide);
        fn (to.bands, from.bands);       fn (to.shimmer, from.shimmer);
        fn (to.ringTime, from.ringTime); fn (to.bright, from.bright);         fn (to.rate, from.rate);
        fn (to.partials, from.partials); fn (to.harmonic, from.harmonic);     fn (to.decay, from.decay);
        fn (to.attack, from.attack);     fn (to.blows, from.blows);           fn (to.sync, from.sync);
    }

    /** What comes later wins. */
    void merge (const PadChange& later) noexcept
    {
        forEachField (*this, later, [] (auto& to, const auto& from) { if (from) to = from; });
    }
};

struct Command
{
    enum class Type : int32_t { SetPad, AddSample, RemoveSample };
    Type type = Type::SetPad;
    int32_t index = 0;                                 // the pad's slot, or the sample's id
    const SampleData* data = nullptr;                  // AddSample
    PadChange pad;                                     // SetPad
};

/** Lock-free queue with one writer and one reader (as SpinDrum's). SIZE: a power of two. */
template <typename T, uint32_t SIZE>
class Queue
{
public:
    /** False when it is full: nothing is written. */
    bool push (const T& v) noexcept
    {
        const auto h = head.load (std::memory_order_relaxed);
        if (h - tail.load (std::memory_order_acquire) >= SIZE) return false;
        buf[h % SIZE] = v;
        head.store (h + 1, std::memory_order_release);
        return true;
    }
    bool pop (T& v) noexcept
    {
        const auto t = tail.load (std::memory_order_relaxed);
        if (t == head.load (std::memory_order_acquire)) return false;
        v = buf[t % SIZE];
        tail.store (t + 1, std::memory_order_release);
        return true;
    }

    uint32_t written() const noexcept { return head.load (std::memory_order_relaxed); }      // the writer's side: how many, ever
    uint32_t taken() const noexcept   { return tail.load (std::memory_order_relaxed); }      // the reader's

private:
    std::vector<T> buf = std::vector<T> (SIZE);        // allocated once, on construction
    std::atomic<uint32_t> head { 0 }, tail { 0 };
};

} // namespace clinamen
