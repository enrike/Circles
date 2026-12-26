// Clinamen — tests of the settings, of what the cards of the panel do, and of the panel itself. Part of clinamen_plugin_tests.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "field_tests.h"
#include "PluginEditor.h"

using namespace juce;
using namespace clinamen;

namespace
{
/** A processor without an editor, and what the model says. */
struct Rig : Model::Listener
{
    explicit Rig (const Check& c) : check (c)
    {
        proc.prepareToPlay (48000, 512);
        std::vector<int> all;
        for (auto& p : model.pads) all.push_back (p.id);
        model.removePads (all);
        model.addListener (this);
    }
    ~Rig() override { model.removeListener (this); }
    void toast (const String& s, bool) override { last = s; }
    void settingsChanged() override { ++settings; }

    void run (int blocks)
    {
        AudioBuffer<float> buf (2, 512);
        MidiBuffer midi;
        for (int i = 0; i < blocks; ++i) proc.processBlock (buf, midi);
        model.control.update();
        model.readEngine();
    }
    int pad (Source src = Source::Lines, float volDb = DEFAULT_PAD_DB)
    {
        PadItem p;
        p.src = src; p.volDb = volDb; p.x = 0.2 + 0.05 * (double) model.pads.size(); p.hx = 0.8;
        return model.createPad (p);
    }
    PadItem& at (int id) { return *model.getPad (id); }
    Pad sent (int id) { run (3); return proc.engine.pad (at (id).slot); }
    void host (const char* id, float value) { auto* p = proc.apvts.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (value)); }

    const Check& check;
    ClinamenProcessor proc;
    Model& model = proc.model;
    String last;
    int settings = 0;
};

void parameters (Rig& r)
{
    const auto e = r.model.engineParams();
    const EngineParams web;
    r.check (exactlyEqual (e.speed, 1.0) && std::abs (e.reach - 200) < 1e-3 && exactlyEqual (e.pitchMin, -12.0) && exactlyEqual (e.pitchMax, 12.0) && e.grid == web.grid
             && e.scale == ixi::kDefaultScale && ! e.freeze && ! e.bounce && std::abs (e.plate.amount - 0.5) + std::abs (e.plate.size - 0.5) + std::abs (e.plate.ring - 0.5) + std::abs (e.plate.damp - 0.5) < 1e-6,
             "the settings start as the web's");
    r.check (r.proc.getParameters().size() == NUM_PARAMS && NUM_PARAMS == 13, "thirteen parameters");
    auto* reach = r.proc.apvts.getParameter ("reach");
    r.check (std::abs (reach->convertFrom0to1 (0.5f) - 154.9f) < 0.1f && reach->getText (reach->convertTo0to1 (300), 20) == "300", "Reach goes even in ratio");
    r.check (r.proc.apvts.getParameter ("plateRing")->getText (0.5f, 20) == "0.80 s" && r.proc.apvts.getParameter ("plateSize")->getText (0.3f, 20) == "30%", "and the host reads the units of the panel");

    r.settings = 0;
    r.host ("speed", 2.5f);
    r.host ("pitchGrid", 2);
    r.model.readEngine();
    r.check (r.settings == 1 && std::abs (r.model.engineParams().speed - 2.5) < 1e-4 && r.model.engineParams().grid == ixi::PitchGrid::Scale, "what the host changes reaches the engine, and the interface hears of it once");
    r.model.readEngine();
    r.check (r.settings == 1, "with nothing changed it hears nothing");
    r.host ("pitchMin", 20);
    r.host ("pitchMax", -5);
    r.check (r.model.engineParams().pitchMax > r.model.engineParams().pitchMin, "a range the wrong way round from the host does no harm");
    r.model.setFreeze (true);
    r.check (r.proc.apvts.getRawParameterValue ("freeze")->load() > 0.5f, "Freeze is a parameter too");

    r.model.setGuides (false);
    r.model.setPanelShown (false);
    r.model.setBackground (Colour (0xff203040));
    r.model.cardOpen["motion"] = false;
    r.model.cardOrder = { "set", "pad" };
    MemoryBlock mb;
    r.proc.getStateInformation (mb);
    ClinamenProcessor other;
    other.setStateInformation (mb.getData(), (int) mb.getSize());
    auto& m = other.model;
    r.check (m.isFrozen() && std::abs (m.engineParams().speed - 2.5) < 1e-3 && ! m.guides && m.sand && ! m.panelShown && m.background == Colour (0xff203040)
             && ! m.cardOpen["motion"] && m.cardOrder == r.model.cardOrder, "the state brings the settings and the panel back");

    r.model.resetToDefault();
    r.check (std::abs (r.model.engineParams().speed - 1) < 1e-6 && ! r.model.isFrozen() && r.model.background == Colours::white && r.model.cardOrder.isEmpty() && r.model.cardOpen["motion"], "reset to default");
    r.model.setGuides (true);
    r.model.setPanelShown (true);
}

void cards (Rig& r)
{
    auto& m = r.model;
    r.check (m.cardText() == "NO PADS" && ! m.cardIsAll() && m.shown() == nullptr, "without pads: NO PADS");
    const int a = r.pad (Source::Lines, 0), b = r.pad (Source::Pluck, -10), c = r.pad (Source::Sample, -4);
    r.check (m.cardText() == "ALL PADS" && m.cardIsAll() && m.shown()->id == a, "with none selected, all of them");
    m.select ([&] (const PadItem& p) { return p.id != b; });
    r.check (m.cardText() == "2 PADS" && ! m.cardIsAll(), "several");
    m.selectOnly (b);
    r.check (m.cardText() == "PAD #2" && m.shown()->id == b, "one");

    // volumes
    m.select ([] (const PadItem&) { return false; });
    r.check (approximatelyEqual (m.loudest(), 0.0f), "several volumes: the loudest");
    m.setVolumes (-55);
    r.check (approximatelyEqual (r.at (a).volDb, -55.0f) && approximatelyEqual (r.at (b).volDb, -60.0f), "all of them go down, to the bottom");
    m.setVolumes (-2);
    r.check (approximatelyEqual (r.at (a).volDb, -2.0f) && approximatelyEqual (r.at (b).volDb, -12.0f) && approximatelyEqual (r.at (c).volDb, -6.0f), "and come back with the same differences");
    m.editPads ({ b }, [] (PadItem& p) { p.volDb = -3; });
    m.setVolumes (-4);
    r.check (approximatelyEqual (r.at (b).volDb, -5.0f), "but not over a volume changed in between");

    // solo
    m.setSolo (true);
    r.check (r.last == "Solo: select a pad to hear it alone" && ! r.at (a).off, "Solo with nothing selected changes nothing yet");
    m.selectOnly (a);
    r.check (! r.at (a).off && r.at (b).off && r.sent (b).muted && ! r.sent (a).muted && ! r.at (b).muted, "Solo: the others are not heard, and their own Mute stays");
    m.selectOnly (b);
    r.check (! r.sent (b).muted && r.sent (a).muted, "it follows the selection");
    m.editPads ({ b }, [] (PadItem& p) { p.muted = true; });
    r.check (r.sent (b).muted, "a muted pad is not heard in Solo either");
    m.editPads ({ b }, [] (PadItem& p) { p.muted = false; });
    const int late = r.pad();
    r.check (r.sent (late).muted, "nor is a pad that comes later");
    m.removePads ({ late });
    m.setSolo (false);
    r.check (! r.sent (a).muted && ! r.sent (c).muted, "Solo off: all of them again");

    // sources
    m.setSource (Source::Klang);
    r.check (r.at (b).src == Source::Klang && r.at (a).src == Source::Lines && r.last == "Klang on pad 2.", "a source for the selected pad");
    m.select ([] (const PadItem&) { return false; });
    m.setSource (Source::Breath);
    r.check (r.at (a).src == Source::Breath && r.at (c).src == Source::Breath && r.last == "Breath on every pad.", "and for all");
    m.editPads ({ a }, [] (PadItem& p) { p.sampleId = 0; });
    m.setSource (Source::Sample);
    r.check (r.at (a).sampleId == m.lastSampleId && r.at (a).src == Source::Sample, "Sample on a pad that has none: the last one used");
    m.selectOnly (a);
    m.setSource (Source::Spectral);
    m.setSynth ([] (Synth& s) { s.shimmer = 0.9; });
    r.check (approximatelyEqual (r.at (a).synth.shimmer, 0.9) && approximatelyEqual (r.at (b).synth.shimmer, 0.2), "a control changes only the pads of the card");
    m.newPad();
    const auto& made = m.pads.back();
    r.check (m.pads.size() == 4 && made.src == Source::Spectral && approximatelyEqual (made.synth.shimmer, 0.9) && made.selected && ! r.at (a).selected && exactlyEqual (made.hm, 0.0) && made.volDb > -2,
             "New Pad: the last sound, selected and still");
    m.removeCardPads();
    r.check (m.pads.size() == 3, "Kill takes the selected ones");

    // samples
    const int second = m.library[1]->id, third = m.library[2]->id;
    m.chooseSample (second);
    r.check (r.at (a).sampleId == second && r.at (b).sampleId == second && r.last == m.getSample (second)->name + " on every pad.", "a sample for all of them");
    m.selectOnly (c);
    m.chooseSample (third);
    r.check (r.at (c).sampleId == third && r.at (a).sampleId == second && m.lastSampleId == third, "and for one");
    m.deleteSample (second);
    r.check (r.at (a).sampleId == 0 && ! r.at (a).hasSound() && r.at (c).sampleId == third && m.library.size() == 5, "deleted from the library, its pads are left empty");
    m.deleteAllSamples();
    r.check (m.library.empty() && r.at (c).sampleId == 0 && m.lastSampleId == 0, "and so are the others with none left");
    r.run (30);
    m.setSource (Source::Sample);
    m.newPad();
    m.removeCardPads();
    r.check (m.pads.size() == 3, "with an empty library nothing breaks");

    // places
    m.editPads ({ b }, [] (PadItem& p) { p.locked = true; });
    m.select ([] (const PadItem&) { return false; });
    const double hx = r.at (b).hx, x = r.at (b).x;
    m.scramble (true, false);
    r.check (exactlyEqual (r.at (b).hx, hx) && ! exactlyEqual (r.at (a).hx, 0.8) && r.last.startsWith ("Pads scrambled") && r.last.endsWith ("every pad"), "Scramble moves the pads, but not a locked one");
    m.scramble (false, true);
    r.check (r.last.startsWith ("Circles scrambled") && std::abs (r.at (b).x - x) < 1e-9 && r.at (a).x >= 0.08 && r.at (a).x <= 0.92, "or the circles");
    m.scrambleVectors();
    r.check (r.at (a).hm >= 80 * 0.08 && r.at (a).hm <= 80 * 0.75 && exactlyEqual (r.at (b).hm, 0.0), "or their speeds");
    m.selectOnly (b);
    m.scramble (true, true);
    r.check (r.last == "All those pads are locked", "with all of them locked it says so");
    m.select ([] (const PadItem&) { return false; });
    m.resetPositions();
    const double W = UNITS_H * m.aspect.load();
    r.check (std::abs (r.at (a).hx - (0.5 - 48 / W)) < 1e-9 && std::abs (r.at (a).hy - (0.5 - 16 / UNITS_H)) < 1e-9 && exactlyEqual (r.at (a).x, r.at (a).hx) && r.at (a).hm > 0 && exactlyEqual (r.at (b).hx, hx),
             "Reset Positions: four in a row in the middle, with their speeds, and the locked one where it was");
    m.resetToDefault();
    r.check (! r.at (b).locked && std::abs (r.at (b).hx - (0.5 - 16 / W)) < 1e-9 && exactlyEqual (r.at (a).hm, 0.0) && approximatelyEqual (r.at (a).volDb, DEFAULT_PAD_DB) && r.at (a).src == Source::Sample,
             "reset to default: the places, the volumes and the switches; the sounds stay");
}
} // namespace

void panelTests (const Check& check, const File&)
{
    Rig r (check);
    parameters (r);
    cards (r);
}
