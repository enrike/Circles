// Clinamen — the message thread's side of the engine. SPDX-License-Identifier: GPL-3.0-or-later
#include "EngineControl.h"

namespace clinamen
{

int EngineControl::addSample (SampleData s)
{
    if (numKept() >= MAX_SAMPLES) return 0;
    const int id = nextId++;
    auto& k = kept[id];
    k.data = std::make_unique<const SampleData> (std::move (s));
    Command c;
    c.type = Command::Type::AddSample;
    c.index = id;
    c.data = k.data.get();
    send (c);
    return id;
}

void EngineControl::removeSample (int id)
{
    const auto it = kept.find (id);
    if (it == kept.end() || it->second.removed) return;
    it->second.removed = true;
    Command c;
    c.type = Command::Type::RemoveSample;
    c.index = id;
    send (c);
}

const SampleData* EngineControl::findSample (int id) const
{
    const auto it = kept.find (id);
    return it == kept.end() || it->second.removed ? nullptr : it->second.data.get();
}

void EngineControl::setPad (int slot, const PadChange& f)
{
    if (slot < 0 || slot >= MAX_PADS) return;
    Command c;
    c.index = slot;
    c.pad = f;
    send (c);
}

void EngineControl::send (const Command& c)
{
    if (flush() && engine.push (c)) return;
    waiting = true;
    if (c.type == Command::Type::AddSample) waitingAdds.push_back (c);
    else if (c.type == Command::Type::RemoveSample) waitingRemoves.push_back (c);
    else if (auto& w = waitingPads[(size_t) c.index]) w->merge (c.pad);
    else w = c.pad;
}

/** True when nothing is left waiting. */
bool EngineControl::flush()
{
    if (! waiting) return true;
    const auto all = [this] (std::vector<Command>& list)
    {
        size_t n = 0;
        while (n < list.size() && engine.push (list[n])) ++n;
        list.erase (list.begin(), list.begin() + (std::ptrdiff_t) n);
        return list.empty();
    };
    if (! all (waitingAdds)) return false;
    for (int k = 0; k < MAX_PADS; ++k)
    {
        auto& w = waitingPads[(size_t) k];
        if (! w) continue;
        Command c;
        c.index = k;
        c.pad = *w;
        if (! engine.push (c)) return false;
        w.reset();
    }
    if (! all (waitingRemoves)) return false;
    waiting = false;
    if (markWaits) mark();
    return true;
}

void EngineControl::mark()
{
    markWaits = waiting;
    markAt = engine.sent();
}

bool EngineControl::isMarkReached() const
{
    return ! markWaits && (int32_t) (engine.status.taken.load (std::memory_order_acquire) - markAt) >= 0;       // the counts go round
}

void EngineControl::update()
{
    flush();
    for (int id; engine.popReleased (id);) kept.erase (id);
}

} // namespace clinamen
