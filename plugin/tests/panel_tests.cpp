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
    std::unique_ptr<ClinamenProcessor> made = std::make_unique<ClinamenProcessor>();      // not on the stack: 150 KB each, and Windows gives 1 MB
    ClinamenProcessor& proc = *made;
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

/** The panel in its editor, with a pretended mouse. */
struct Desk
{
    explicit Desk (const Check& c) : check (c) { editor.setSize (1280, 990); }
    const Check& check;
    std::unique_ptr<ClinamenProcessor> made = std::make_unique<ClinamenProcessor>();      // not on the stack: 150 KB each, and Windows gives 1 MB
    ClinamenProcessor& proc = *made;
    ClinamenEditor editor { proc };
    Model& model = proc.model;
    CardStack& stack = editor.getPanel().stack;

    template <class C> C& card() const { for (auto* c : stack.getCards()) if (auto* p = dynamic_cast<C*> (c)) return *p; std::abort(); }
    static MouseEvent event (Component& c, Point<int> at, Point<int> down, int clicks = 1)
    {
        const auto now = Time::getCurrentTime();
        return { Desktop::getInstance().getMainMouseSource(), at.toFloat(), ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, &c, &c, now, down.toFloat(), now, clicks, at != down };
    }
    static void click (Component& c, Point<int> at) { c.mouseDown (event (c, at, at)); c.mouseUp (event (c, at, at)); }
    /** On one of the sides of a switch. */
    static void click (SwitchRow& s, bool on) { click (s.sw, { on ? s.sw.getWidth() - 8 : 8, 10 }); }
    /** Drags the bar of a card (as they were added) to a height of the stack. */
    void drag (int which, int y, bool drop = true)
    {
        auto& grip = stack.getGrip (which);
        const Point<int> from (36, 9);
        stack.pointerY = [y] { return y; };
        grip.mouseDown (event (grip, from, from));
        grip.mouseDrag (event (grip, from + Point<int> (0, 5), from));
        if (drop) grip.mouseUp (event (grip, from, from));
    }
    String order() const { StringArray n; for (auto* c : stack.getCards()) n.add (c->name); return n.joinIntoString (" "); }
};

void folding (Desk& d)
{
    auto& motion = d.card<MotionCard>();
    d.check (d.order() == "pad src ctl motion plate smp sess set", "the cards, in the order of the app");
    const int open = motion.getHeight();
    d.check (! motion.badge.isVisible(), "open, MOTION says nothing in its title");
    Desk::click (motion.head, { 20, 10 });
    d.check (! motion.isOpen() && motion.getHeight() == ixi::ui::FoldHead::kClosed && ! motion.speed.slider.isVisible() && ! d.model.isCardOpen ("motion"), "a click on the title closes a card");
    d.check (motion.badge.isVisible() && motion.badge.getText() == String::fromUTF8 ("1.00\xc3\x97"), "closed, it still tells the speed");
    d.model.setFreeze (true);
    d.check (motion.badge.getText() == "Frozen", "or that it is frozen");
    d.model.setFreeze (false);
    d.stack.getGrip (3).mouseDoubleClick (Desk::event (d.stack.getGrip (3), { 36, 9 }, { 36, 9 }, 2));
    d.check (motion.isOpen() && motion.getHeight() == open && motion.speed.slider.isVisible(), "a double-click on the bar opens it");
    int y = 6;
    bool stacked = true;
    for (auto* c : d.stack.getCards()) { stacked = stacked && c->getY() == y; y = c->getBottom() + 6; }
    d.check (stacked && d.stack.getHeight() == y, "one under the other, 6 px apart");
}

void ordering (Desk& d)
{
    d.drag (7, 10, false);
    d.check (d.order().startsWith ("pad") && d.stack.cancelDrag() && ! d.stack.cancelDrag(), "a card in the hand can be let go");
    auto& grip = d.stack.getGrip (7);
    grip.mouseDrag (Desk::event (grip, { 36, 40 }, { 36, 9 }));
    grip.mouseUp (Desk::event (grip, { 36, 40 }, { 36, 9 }));
    d.check (d.order() == "pad src ctl motion plate smp sess set", "and the same drag does not take it again");
    d.drag (7, 10);
    d.check (d.order() == "set pad src ctl motion plate smp sess" && d.model.cardOrder.joinIntoString (" ") == d.order(), "SETTINGS to the top, and the app remembers it");
    d.drag (0, 5000);
    d.check (d.order() == "set src ctl motion plate smp sess pad", "PAD to the end");
    d.drag (1, d.stack.getCards()[2]->getBounds().getCentreY() - 2);
    d.check (d.order() == "set src ctl motion plate smp sess pad", "over its own place it stays");
    {
        ClinamenEditor other (d.proc);
        StringArray n;
        for (auto* c : other.getPanel().stack.getCards()) n.add (c->name);
        d.check (n.joinIntoString (" ") == d.order(), "a window opened again has the same order");
    }
    d.stack.setOrder ({ "plate", "gone", "pad", "plate" });
    d.check (d.order() == "plate smp sess set pad src ctl motion", "an order from another version: unknown names out, new cards after the one they follow in the app");
    d.model.resetToDefault();
    d.check (d.order() == "pad src ctl motion plate smp sess set" && d.model.cardOrder.isEmpty() && d.stack.getOrder().isEmpty(), "reset to default: the order of the app");
}

void controls (Desk& d)
{
    auto& m = d.model;
    auto& pad = d.card<PadCard>();
    auto& src = d.card<SourceCard>();
    auto& ctl = d.card<ControlCard>();
    auto& motion = d.card<MotionCard>();
    auto& plate = d.card<PlateCard>();
    auto& set = d.card<SettingsCard>();
    const int a = m.pads[0].id, b = m.pads[1].id;

    d.check (pad.badge.getText() == "ALL PADS" && src.badge.getText() == "ALL PADS" && ctl.badge.getText() == "ALL PADS" && ! ctl.cloneBtn.isEnabled(), "none selected: the three cards say ALL PADS");
    m.selectOnly (a);
    m.setSource (Source::Lines);
    d.check (pad.badge.getText() == String::fromUTF8 ("Lines \xc2\xb7 ") + noteName (roundToInt (m.getPad (a)->synth.note)) && src.badge.getText() == "PAD #1" && ctl.cloneBtn.isEnabled(), "one selected: its number and its sound");
    pad.volume.slider.setValue (-20, sendNotificationSync);
    d.check (approximatelyEqual (m.getPad (a)->volDb, -20.0f) && ! approximatelyEqual (m.getPad (b)->volDb, -20.0f) && pad.volume.value.getText() == "-20.0 dB", "Vol.");
    pad.volume.slider.mouseDoubleClick (Desk::event (pad.volume.slider, { 20, 10 }, { 20, 10 }, 2));
    d.check (approximatelyEqual (m.getPad (a)->volDb, DEFAULT_PAD_DB) && std::abs (pad.volume.slider.getValue() - DEFAULT_PAD_DB) < 1e-4, "double-click: its first value");
    Desk::click (pad.mute, true);
    Desk::click (pad.lock, true);
    d.check (m.getPad (a)->muted && m.getPad (a)->locked && ! m.getPad (b)->muted && pad.tags[2].getText() == "MUTED" && pad.tags[3].getText() == "LOCKED", "Mute and Lock, and the title says them");
    m.select ([] (const PadItem&) { return false; });
    d.check (pad.mute.sw.isMixed() && pad.lock.sw.isMixed() && ! pad.solo.sw.isMixed(), "some on and some off: neither side is lit");
    Desk::click (pad.mute, false);
    Desk::click (pad.lock, false);
    d.check (! m.getPad (a)->muted && ! pad.mute.sw.isMixed(), "a click sets them all");
    Desk::click (pad.solo, true);
    d.check (m.solo, "Solo");
    Desk::click (pad.solo, false);

    // the sources, and only their own controls
    m.selectOnly (a);
    int open[NUM_SOURCES] {};
    for (int i = 0; i < NUM_SOURCES; ++i)
    {
        Desk::click (src.sources, src.sources.cell (i).getCentre());
        open[i] = src.getHeight();
        d.check (m.getPad (a)->src == (Source) i && src.control ("Detune", (Source) i).slider.isVisible() && src.region.isVisible() == (i == 0) && src.reverse.sw.isVisible() == (i == 0)
                 && src.bandsBox.isVisible() == (i == 2 || i == 3) && src.syncRow.sw.isVisible() == (i >= 4) && src.control ("Tone", Source::Lines).slider.isVisible() == (i == 1),
                 "the button of " + sourceName ((Source) i) + " and its controls");
    }
    d.check (open[0] > open[1] && open[5] > open[2] && src.getBottom() + 6 == ctl.getY(), "the card is as high as what it shows");
    auto& repeat = src.control ("Repeat", Source::Klang);
    repeat.slider.setValue (200, sendNotificationSync);
    d.check (std::abs (m.getPad (a)->synth.blows - 12) < 1e-9 && repeat.value.getText() == "720 BPM", "Repeat at its top: 720 BPM");
    Desk::click (src.syncRow, true);
    d.check (m.getPad (a)->synth.sync && ! m.getPad (b)->synth.sync, "Sync");
    repeat.slider.setValue (1, sendNotificationSync);
    d.check (std::abs (m.getPad (a)->synth.blows * 60 - 20) < 1e-9 && approximatelyEqual (repeat.slider.getValue(), 1.0), "its first step: 20");
    repeat.slider.setValue (0, sendNotificationSync);
    d.check (repeat.value.getText() == "once" && ! src.syncRow.sw.isEnabled(), "and at its bottom, once: there is nothing to keep in time");
    src.control ("Note", Source::Klang).slider.setValue (60, sendNotificationSync);
    d.check (approximatelyEqual (m.getPad (a)->synth.note, 60.0) && src.control ("Note", Source::Klang).value.getText() == "C4" && approximatelyEqual (m.lastSynth.note, 60.0), "Note");
    m.setSource (Source::Spectral);
    d.check (! set.scaleBox.isEnabled(), "the Scale waits for something that uses it");
    src.bandsBox.setSelectedItemIndex (1, sendNotificationSync);
    d.check (m.getPad (a)->synth.bands == 1 && set.scaleBox.isEnabled(), "Bands on the notes of the scale: it can be chosen");

    // a sample
    m.setSource (Source::Sample);
    src.sampleBox.setSelectedId (m.library[3]->id, sendNotificationSync);
    d.check (m.getPad (a)->sampleId == m.library[3]->id && pad.badge.getText().startsWith (m.library[3]->name.substring (0, 3)), "the menu of samples");
    src.region.editor.onChange (0.25f, 0.5f);
    d.check (std::abs (m.getPad (a)->t0 - 0.25) < 1e-6 && std::abs (m.getPad (a)->t1 - 0.5) < 1e-6 && std::abs (src.region.editor.start() - 0.25f) < 1e-6f, "the region of the selected pad");
    src.region.editor.reset();
    d.check (exactlyEqual (m.getPad (a)->t1, 1.0), "and Full");
    m.select ([] (const PadItem&) { return false; });
    d.check (src.region.editor.getHint() == "Select a pad", "none selected: Region says so");

    // the settings of all of them
    motion.reach.slider.setValue (300, sendNotificationSync);
    d.check (std::abs (m.engineParams().reach - 300) < 0.01 && motion.reach.value.getText() == "300", "Reach");
    Desk::click (motion.edges, true);
    d.check (m.isBouncing(), "Edges");
    plate.amount.slider.setValue (0, sendNotificationSync);
    d.check (m.engineParams().plate.amount <= 0 && plate.amount.value.getText() == "off", "the plate off");
    set.range.setMinAndMaxValues (-24, 5, sendNotificationSync);
    d.check (exactlyEqual (m.engineParams().pitchMin, -24.0) && exactlyEqual (m.engineParams().pitchMax, 5.0), "Pitch Range");
    set.gridBox.setSelectedItemIndex (2, sendNotificationSync);
    d.check (m.engineParams().grid == ixi::PitchGrid::Scale && set.scaleBox.isEnabled(), "Grid");
    Desk::click (set.outline, true);
    d.check (m.padOutline, "Pad outline");
    auto* host = d.proc.apvts.getParameter ("speed");
    host->setValueNotifyingHost (host->convertTo0to1 (3));
    m.readEngine();
    d.check (std::abs (motion.speed.slider.getValue() - 3) < 1e-4, "what the host moves is seen in the panel");

    // Kill
    ctl.killBtn.onClick();
    d.check (m.pads.size() == 8 && ctl.killBtn.isArmed(), "Kill with none selected asks first");
    m.selectOnly (a);
    d.check (! ctl.killBtn.isArmed(), "and forgets it when one is selected");
    ctl.killBtn.onClick();
    d.check (m.pads.size() == 7, "a selected one goes at once");
    m.select ([] (const PadItem&) { return false; });
    ctl.killBtn.onClick();
    ctl.killBtn.onClick();
    d.check (m.pads.size() == 7 && ! ctl.killBtn.isArmed(), "quick clicks in a row never get to all of them");
    m.removeCardPads();
    d.check (pad.badge.getText() == "NO PADS" && ! ctl.killBtn.isEnabled() && ! pad.volume.slider.isEnabled() && src.region.editor.getHint() == "No pads", "without pads the panel says so");
    ctl.newBtn.onClick();
    d.check (m.pads.size() == 1 && src.badge.getText() == "PAD #1", "New Pad");

    d.editor.setSize (ClinamenEditor::MIN_W, ClinamenEditor::MIN_H);
    bool inside = true;
    for (auto* c : d.stack.getCards())
        for (auto* k : c->getChildren())
            if (k->isVisible()) inside = inside && c->getLocalBounds().contains (k->getBounds());
    d.check (inside && d.editor.getPanel().getWidth() == 300, "everything fits in the narrowest panel");
}

void sessions (Desk& d)
{
    auto& m = d.model;
    auto& card = d.card<SessionsCard>();
    auto& e = d.editor;
    m.setPanelShown (true);
    d.check (! card.isOpen() && card.badge.isVisible() && card.badge.getText() == "None selected", "SESSIONS is closed the first time, and says that none is selected");
    Desk::click (card.head, { 20, 10 });
    d.check (card.isOpen() && card.row.isVisible() && card.row.combo.getNumItems() == 4 && ! card.badge.isVisible(), "open, it has the four presets");
    card.row.combo.setSelectedItemIndex (2, sendNotificationSync);
    d.check (m.pads.size() == 6 && m.store.selected == "3 Melody.json" && e.getToast().isVisible(), "one that is chosen in the menu is opened");
    m.selectOnly (m.pads.front().id);
    m.removePads (m.selectedIds());
    card.row.combo.onReselect();
    d.check (m.pads.size() == 6, "and chosen again it comes back");
    Desk::click (card.head, { 20, 10 });
    d.check (card.badge.isVisible() && card.badge.getText() == "3 Melody", "closed, it says its name");

    // dropped on the window, with the mouse on a pad
    const auto folder = File::createTempFile ("clinamen-drop");
    folder.createDirectory();
    const auto mine = folder.getChildFile ("mine.json"), other = folder.getChildFile ("other.JSON"), strange = folder.getChildFile ("strange.json");
    m.setParam ("speed", 2);
    m.removePads ({ m.pads.front().id });
    mine.replaceWithText (JSON::toString (m.toSessionJson()));
    other.replaceWithText (JSON::toString (m.toSessionJson()));
    strange.replaceWithText ("[1, 2]");
    const StringArray names { strange.getFullPathName(), mine.getFullPathName(), other.getFullPathName() };
    m.selectSession (0);
    auto& f = e.getField();
    const auto at = e.getLocalPoint (&f, f.squareOf (m.pads.front())).roundToInt();
    d.check (e.isInterestedInFileDrag (names) && ! e.isInterestedInFileDrag ({ "/a/notes.txt" }), "sessions can be dropped on the window");
    f.mouseDown (Desk::event (f, f.squareOf (m.pads.front()).roundToInt(), f.squareOf (m.pads.front()).roundToInt()));        // and a pad in the hand
    e.fileDragMove (names, at.x, at.y);
    e.filesDropped (names, at.x, at.y);
    d.check (m.pads.size() == 5 && m.store.selected == "mine.json" && m.store.sessions.size() == 6 && std::abs (m.param ("speed") - 2) < 1e-4f && ! f.isDragging(), "the first one is opened, all of them join the list, and the hand lets go");
    d.check (e.getToast().isVisible() && m.store.messageIsError == false && card.badge.getText() == "mine", "the card shows it");
    const String library = m.library.front()->name;
    d.check (m.sessionSound() == library, "a new file is called after the first sample");
    m.selectOnly (m.pads.front().id);
    d.check (m.sessionSound() == sourceName (m.pads.front().src) && m.store.suggestedFileName (m.sessionSound()).startsWith ("clinamen-" + m.sessionSound().toLowerCase() + "-2"), "or after the sound of the selected pad: " + m.store.suggestedFileName (m.sessionSound()));
    folder.deleteRecursively();
    card.row.onRemove (m.store.selectedIndex());
    d.check (m.store.sessions.size() == 5 && m.store.selected.isEmpty() && card.badge.getText() == "None selected" && m.pads.size() == 5, "x takes it off the list, and the pads stay");
    card.row.onNew();
    d.check (m.pads.size() == 8 && m.primary() == nullptr, "new session");
}

void window (Desk& d)
{
    auto& e = d.editor;
    e.setSize (1280, 990);
    const auto press = [&e] (const KeyPress& k) { const bool taken = e.keyPressed (k); e.keyStateChanged (false); return taken; };
    const KeyPress esc (KeyPress::escapeKey), h ('h', {}, 'h'), v ('v', {}, 'v'), f ('f', {}, 'f');
    auto& m = d.model;
    m.setPanelShown (true);
    const int narrow = e.getField().getWidth();
    m.setPanelShown (false);
    d.check (! e.getPanel().isVisible() && e.getField().getWidth() == 1280 && narrow == 960, "without the panel, the field takes its place");
    m.setPanelShown (true);

    m.selectOnly (m.pads.front().id);
    d.check (press (h) && e.getHelp().isVisible(), "H: the help");
    press (f);
    d.check (! m.isFrozen(), "with the help open, the keys of the field do nothing");
    d.check (press (esc) && ! e.getHelp().isVisible() && m.selectedIds().size() == 1, "Esc closes it, and only that");
    d.check (press (v) && e.isFull() && ! e.getPanel().isVisible() && e.getField().getBounds() == e.getLocalBounds() && e.getToast().isVisible(), "V: full screen, only the field");
    d.check (press (f) && m.isFrozen() && press (f), "where the keys go on working");
    d.check (press (esc) && ! e.isFull() && e.getPanel().isVisible() && e.getField().getWidth() == 960 && m.selectedIds().size() == 1, "Esc comes back, and only that");
    d.check (press (esc) && m.selectedIds().empty(), "and then it clears the selection");
    d.check (press (KeyPress (KeyPress::F11Key)) && e.isFull() && press (v) && ! e.isFull(), "F11 too, and either of them comes back");

    // guide §3: the mouse wheel never changes a value
    e.setSize (1280, 560);
    auto& slider = d.card<MotionCard>().speed.slider;
    const double value = slider.getValue();
    const int top = d.stack.getY();
    MouseWheelDetails wheel;
    wheel.deltaX = 0; wheel.deltaY = -0.5f; wheel.isReversed = wheel.isSmooth = wheel.isInertial = false;
    slider.mouseWheelMove (Desk::event (slider, { 40, 8 }, { 40, 8 }), wheel);
    d.check (approximatelyEqual (slider.getValue(), value) && d.stack.getY() < top, "the wheel over a slider scrolls the panel, and does not move the slider");
    int loose = 0;
    const std::function<void (Component&)> sliders = [&] (Component& c)
    {
        for (auto* k : c.getChildren()) { if (auto* s = dynamic_cast<Slider*> (k)) loose += s->isScrollWheelEnabled() ? 1 : 0; sliders (*k); }
    };
    sliders (e);
    d.check (loose == 0, "nor any other, the volume of the top bar included");
    e.setSize (1280, 990);

    bool taken = false;                                        // guide §10: a click on them must not give the keyboard to a menu
    const std::function<void (Component&)> look = [&] (Component& c)
    {
        for (auto* k : c.getChildren())
            if (dynamic_cast<ComboBox*> (k) == nullptr) { taken = taken || k->getWantsKeyboardFocus() || k->getMouseClickGrabsKeyboardFocus(); look (*k); }
    };
    look (e);
    d.check (! taken, "only the menus take the keyboard");
}
} // namespace

/** The panel with each source: to look at it, and to compare it with the web's. */
static void pictures (const Check& check, const File& folder)
{
    Desk d (check);
    auto& panel = d.editor.getPanel();
    auto& m = d.model;
    m.playing = false;
    d.editor.setSize (1280, 1100 + 44);
    const auto save = [&] (const String& name)
    {
        const auto f = folder.getChildFile ("panel_" + name + ".png");
        f.deleteFile();
        FileOutputStream os (f);
        PNGImageFormat().writeImageToStream (panel.createComponentSnapshot (panel.getLocalBounds()), os);
    };
    save ("all");
    m.setCardOpen ("sess", true);
    m.selectSession (1);
    save ("sessions");
    m.newSession();
    m.setCardOpen ("sess", false);
    for (size_t k = 0; k < m.pads.size(); ++k) m.setPadSample ({ m.pads[k].id }, m.library[k % m.library.size()]->id);
    m.setSource (Source::Lines);
    const int id = m.pads[2].id;
    m.selectOnly (id);
    for (int i = 0; i < NUM_SOURCES; ++i)
    {
        m.setSource ((Source) i);
        m.editPads ({ id }, [i] (PadItem& p) { p.locked = i > 3; p.reverse = p.muted = i == 0; });
        save ("src" + String (i));
    }
    // the whole window, with something of everything
    d.editor.setSize (1280, 990);
    m.playing = true;
    std::vector<int> all;
    for (auto& p : m.pads) all.push_back (p.id);
    int k = 0;
    m.editPads (all, [&k] (PadItem& p)
    {
        constexpr Source SOURCES[] = { Source::Sample, Source::Lines, Source::Klang, Source::Breath, Source::Pluck, Source::Spectral, Source::Lines, Source::Klang };
        p.src = SOURCES[k];
        p.hx = 0.12 + 0.76 * ((k * 3) % 8) / 7.0;
        p.hy = 0.12 + 0.76 * ((k * 5) % 8) / 7.0;
        p.ha = 0.6 + 2.4 * k;
        p.hm = 14 + 6 * k;
        p.locked = p.muted = p.reverse = false;
        ++k;
    });
    AudioBuffer<float> buf (2, 512);
    MidiBuffer midi;
    d.proc.prepareToPlay (48000, 512);
    for (int i = 0; i < 900; ++i)
    {
        d.proc.processBlock (buf, midi);
        if (i % 6 == 0) d.editor.getField().tick();
    }
    const auto f = folder.getChildFile ("window.png");
    f.deleteFile();
    FileOutputStream os (f);
    PNGImageFormat().writeImageToStream (d.editor.createComponentSnapshot (d.editor.getLocalBounds(), true, 2.0f), os);
}

void panelTests (const Check& check, const File& shots)
{
    if (shots != File()) pictures (check, shots);
    {
        Desk d (check);
        folding (d);
        ordering (d);
        controls (d);
        sessions (d);
        window (d);
    }
    Rig r (check);
    parameters (r);
    cards (r);
}
