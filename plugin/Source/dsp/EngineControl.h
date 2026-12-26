// Clinamen — the message thread's side of the engine: keeps the samples and sends the orders. No JUCE.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Engine.h"

#include <array>
#include <map>
#include <memory>
#include <vector>

namespace clinamen
{

/** Only from the message thread. Nothing is lost when the queue is full, as when no audio runs: what does not fit waits here, the changes of each
    pad joined in one, and update() sends it. */
class EngineControl
{
public:
    explicit EngineControl (Engine& e) : engine (e) {}

    /** The id of the sample: never used twice (an address is: the memory is given again). 0 when the library is full. */
    int addSample (SampleData);
    /** The pads that have it go on sounding with it until they get another one; then update() frees it. */
    void removeSample (int id);
    /** nullptr when it is not in the library. */
    const SampleData* findSample (int id) const;
    int numKept() const { return (int) kept.size(); }          // also the ones on their way out

    void setPad (int slot, const PadChange&);

    /** After moving circles by an order: until the engine has it, its status still says where they were. */
    void mark();
    /** Has the engine taken everything up to the last mark? */
    bool isMarkReached() const;

    /** Often, from a timer: sends what waits and frees the samples that the engine has let go. */
    void update();

private:
    bool flush();
    void send (const Command&);

    Engine& engine;
    struct Kept { std::unique_ptr<const SampleData> data; bool removed = false; };
    std::map<int, Kept> kept;
    int nextId = 1;

    std::vector<Command> waitingAdds, waitingRemoves;            // sent in this order: adds, pads, removes
    std::array<std::optional<PadChange>, MAX_PADS> waitingPads;
    bool waiting = false;
    uint32_t markAt = 0;
    bool markWaits = false;                                      // some of it has not even been sent
};

} // namespace clinamen
