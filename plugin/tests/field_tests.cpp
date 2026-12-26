// Clinamen — tests of the model and of the field, with a pretended mouse, on the message thread. Part of clinamen_plugin_tests.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "field_tests.h"
#include "PluginEditor.h"

using namespace juce;
using namespace clinamen;

namespace
{
using P = Point<float>;

struct Toasts : Model::Listener
{
    explicit Toasts (Model& m) : model (m) { model.addListener (this); }
    ~Toasts() override { model.removeListener (this); }
    void toast (const String& s, bool isError) override { last = s; error = isError; }
    Model& model;
    String last;
    bool error = false;
};

struct Bench
{
    const Check& check;
    std::unique_ptr<ClinamenProcessor> made = std::make_unique<ClinamenProcessor>();      // not on the stack: 150 KB each, and Windows gives 1 MB
    ClinamenProcessor& proc = *made;
    ClinamenEditor editor { proc };
    Model& model = proc.model;
    FieldComponent& field = editor.getField();
    Toasts toasts { model };
    double ms = 0;
    P pressed;
    ModifierKeys mods;

    explicit Bench (const Check& c) : check (c)
    {
        proc.prepareToPlay (48000, 512);
        model.setPanelShown (false);                            // the field as wide as the window
        editor.setSize (1280, 800);
        field.clock = [this] { return ms; };
        field.mouseIsDown = [] { return true; };
        std::vector<int> all;
        for (auto& p : model.pads) all.push_back (p.id);
        model.removePads (all);
        run (20);
    }

    /** The engine works for so many blocks of 512, and the model hears of it. */
    void run (int blocks)
    {
        AudioBuffer<float> buf (2, 512);
        MidiBuffer midi;
        for (int i = 0; i < blocks; ++i) proc.processBlock (buf, midi);
        proc.model.control.update();
        model.readEngine();
    }

    int pad (double hx, double hy, double x, double y, Source src = Source::Lines, double hm = 0)
    {
        PadItem p;
        p.hx = hx; p.hy = hy; p.x = x; p.y = y; p.src = src; p.hm = hm;
        return model.createPad (p);
    }
    PadItem& at (int id) { return *model.getPad (id); }
    std::vector<int> ids() const { std::vector<int> v; for (auto& p : model.pads) v.push_back (p.id); return v; }

    MouseEvent event (P pos) const
    {
        const auto now = Time::getCurrentTime();
        return { Desktop::getInstance().getMainMouseSource(), pos, mods, 1.0f, 0, 0, 0, 0, &field, &field, now, pressed, now, 1, pos != pressed };
    }
    void down (P pos, int flags = ModifierKeys::leftButtonModifier) { mods = ModifierKeys (flags); pressed = pos; field.mouseDown (event (pos)); }
    /** In ten steps, so many ms in all. */
    void drag (P from, P to, double time = 100)
    {
        for (int i = 1; i <= 10; ++i) { ms += time / 10; field.mouseDrag (event (from + (to - from) * ((float) i / 10))); }
    }
    void up (P pos) { field.mouseUp (event (pos)); }
    void click (P pos, int flags = ModifierKeys::leftButtonModifier) { down (pos, flags); up (pos); }
    bool near (P a, P b) const { return a.getDistanceFrom (b) < 1.0f; }
};

constexpr int LEFT = ModifierKeys::leftButtonModifier, RIGHT = ModifierKeys::rightButtonModifier, SHIFT = ModifierKeys::shiftModifier;

void selecting (Bench& b)
{
    const int a = b.pad (0.2, 0.2, 0.7, 0.7), c = b.pad (0.4, 0.2, 0.8, 0.7), d = b.pad (0.4, 0.6, 0.9, 0.7);
    b.run (4);
    b.click (b.field.squareOf (b.at (a)));
    b.check (b.model.selectedIds() == std::vector<int> { a } && b.model.primaryId == a, "a click selects a pad");
    b.click (b.field.squareOf (b.at (c)), LEFT | SHIFT);
    b.check (b.model.selectedIds() == std::vector<int> { a, c } && b.model.primaryId == c, "Shift + click adds another one");
    b.click (b.field.squareOf (b.at (c)), LEFT | SHIFT);
    b.check (b.model.selectedIds() == std::vector<int> { a } && b.model.primaryId == c, "and takes it out");
    b.click ({ 1000, 100 });
    b.check (b.model.selectedIds().empty(), "a click on the empty field clears the selection");
    b.down ({ 200, 100 });
    b.drag ({ 200, 100 }, { 560, 250 });
    b.up ({ 560, 250 });
    b.check (b.model.selectedIds() == std::vector<int> { a, c }, "a drag on the empty field selects the squares inside");
    b.down ({ 480, 400 }, LEFT | SHIFT);
    b.drag ({ 480, 400 }, { 560, 500 });
    b.up ({ 560, 500 });
    b.check (b.model.selectedIds() == std::vector<int> { a, c, d }, "with Shift it adds them");
    b.model.removePads (b.ids());
}

void moving (Bench& b)
{
    const int a = b.pad (0.2, 0.2, 0.7, 0.7), c = b.pad (0.3, 0.2, 0.8, 0.7), d = b.pad (0.3, 0.4, 0.9, 0.7);
    b.run (4);
    b.model.select ([&] (const PadItem&) { return true; });
    b.at (d).locked = true;
    const P from = b.field.squareOf (b.at (a)), other = b.field.squareOf (b.at (c));
    const P grip = from + P (8, -6);                            // not in the middle: nothing jumps to the mouse
    b.down (grip);
    b.field.mouseDrag (b.event (grip + P (2, 0)));
    b.check (b.near (b.field.squareOf (b.at (a)), from), "less than 3 px is a click: nothing moves");
    b.drag (grip, grip + P (100, 60));
    b.up (grip + P (100, 60));
    b.check (b.near (b.field.squareOf (b.at (a)), from + P (100, 60)) && b.near (b.field.squareOf (b.at (c)), other + P (100, 60)), "the selected squares move together");
    b.check (juce::approximatelyEqual (b.at (d).hx, 0.3), "but not the locked one");
    b.check (std::abs (b.at (a).x - 0.7) < 1e-6, "and their circles stay");
    b.run (2);
    b.check (std::abs (b.proc.engine.pad (b.at (a).slot).hx - b.at (a).hx) < 1e-9, "the engine knows it");
    const P lockedAt = b.field.squareOf (b.at (d));
    b.down (lockedAt);
    b.drag (lockedAt, lockedAt + P (50, 0));
    b.up (lockedAt + P (50, 0));
    b.check (juce::approximatelyEqual (b.at (d).hx, 0.3) && b.toasts.last == "Pad 3 is locked", "a locked pad does not move, and says so");
    const P edge = b.field.squareOf (b.at (a));
    b.down (edge);
    b.drag (edge, { -100, -100 });
    b.up ({ -100, -100 });
    b.check (juce::exactlyEqual (b.at (a).hx, 0.0) && juce::exactlyEqual (b.at (a).hy, 0.0), "a square stays in the field");
    b.model.removePads (b.ids());
}

void handles (Bench& b)
{
    const int a = b.pad (0.5, 0.5, 0.2, 0.2);
    b.run (4);
    const float unit = (float) b.field.getHeight() / 600.0f;
    const P square = b.field.squareOf (b.at (a)), dot = b.field.handleOf (b.at (a));
    b.check (b.near (dot, square + P (20 * unit, 0)), "the handle of a still circle is on its ring");
    b.down (dot);
    b.drag (dot, square + P (0, 60 * unit));
    b.up (square + P (0, 60 * unit));
    b.check (std::abs (b.at (a).hm - 40) < 0.1 && std::abs (b.at (a).ha - MathConstants<double>::halfPi) < 0.01, "the handle takes the direction and the speed of the mouse");
    b.run (47);                                                // half a second
    b.check (std::abs (b.at (a).x - 0.2) < 1e-6 && std::abs (b.at (a).y - 0.2 - 40 * 0.6 * 0.5 / 600) < 0.002, "and the circle goes that way, 24 units per second");
    b.down (b.field.handleOf (b.at (a)));
    b.drag (b.field.handleOf (b.at (a)), square + P (300, 300));
    b.up (square + P (300, 300));
    b.check (juce::exactlyEqual (b.at (a).hm, 80.0), "never longer than its top");
    b.model.removePads (b.ids());
}

void circles (Bench& b)
{
    const int a = b.pad (0.2, 0.2, 0.5, 0.5), c = b.pad (0.2, 0.8, 0.6, 0.5);
    b.run (4);
    const P from = b.field.circleOf (b.at (a));
    b.down (from);
    b.drag (from, from + P (120, 90), 200);
    b.run (30);
    b.check (b.near (b.field.circleOf (b.at (a)), from + P (120, 90)), "a circle follows the hand");
    b.ms += 500;                                               // it waits before it lets go
    b.up (from + P (120, 90));
    b.run (30);
    b.check (juce::exactlyEqual (b.at (a).hm, 0.0) && b.near (b.field.circleOf (b.at (a)), from + P (120, 90)), "let go when it has stopped, it stays");

    const P again = b.field.circleOf (b.at (a));
    b.down (again);
    b.run (1);
    b.drag (again, again + P (0, -100), 100);                  // 1000 px per second
    b.up (again + P (0, -100));
    const double speed = 1000.0 * 600 / b.field.getHeight();
    b.check (std::abs (b.at (a).ha + MathConstants<double>::halfPi) < 0.01 && std::abs (b.at (a).hm - 80 * std::min (1.0, speed / 1200)) < 3, "let go on the move, it is thrown (" + String (b.at (a).hm, 1) + ")");
    const double y = b.at (a).y;
    b.run (40);
    b.check (b.at (a).y < y - 0.005, "and it goes on that way");

    // a fast one is easier to catch
    const P aside = b.field.circleOf (b.at (c)) + P (24, 0);
    b.click (aside);
    b.check (! b.at (c).selected, "24 px away from a still circle, it is not taken");
    b.at (c).hm = 80;
    b.click (aside);
    b.check (b.at (c).selected, "but it is if it goes fast");
    b.at (c).hm = 0;

    b.at (c).locked = true;
    const P locked = b.field.circleOf (b.at (c));
    b.down (locked);
    b.drag (locked, locked + P (80, 0));
    b.up (locked + P (80, 0));
    b.run (10);
    b.check (b.near (b.field.circleOf (b.at (c)), locked), "the circle of a locked pad cannot be taken");

    // a square on top of a circle: C takes the circle
    const int d = b.pad (0.8, 0.5, 0.8, 0.5);
    b.run (4);
    bool c1 = false;
    b.field.circlesFirst = [&c1] { return c1; };
    const P both = b.field.squareOf (b.at (d));
    c1 = true;
    b.down (both);
    b.drag (both, both + P (0, 60), 200);
    b.ms += 500;
    b.up (both + P (0, 60));
    b.run (30);
    b.check (juce::approximatelyEqual (b.at (d).hy, 0.5) && b.near (b.field.circleOf (b.at (d)), both + P (0, 60)), "with C, the circle and not the square that covers it");
    b.field.circlesFirst = nullptr;
    b.model.removePads (b.ids());
}

void sounds (Bench& b)
{
    const int a = b.pad (0.2, 0.2, 0.5, 0.5, Source::Sample), c = b.pad (0.3, 0.2, 0.6, 0.5, Source::Klang), d = b.pad (0.4, 0.2, 0.7, 0.5, Source::Pluck, 30);
    b.model.setPadSample ({ a }, b.model.library[1]->id);
    b.model.editPads ({ a }, [] (PadItem& p) { p.t0 = 0.25; p.reverse = true; p.volDb = -9; });
    b.run (4);
    const auto dragSound = [&] (int from, int to, int flags = RIGHT)
    {
        const P f = b.field.squareOf (b.at (from)), t = b.field.squareOf (b.at (to));
        b.down (f, flags);
        b.drag (f, t);
        const String label = b.field.soundLabel();
        b.up (t);
        return label;
    };
    b.check (dragSound (a, c) == "copy sound", "the label of a drag with the right button");
    b.check (b.at (c).src == Source::Sample && b.at (c).sampleId == b.at (a).sampleId && juce::exactlyEqual (b.at (c).t0, 0.25) && b.at (c).reverse
             && juce::exactlyEqual (b.at (c).volDb, DEFAULT_PAD_DB), "it copies the sound, its region and Reverse, not the volume");
    b.check (b.toasts.last == "Sound of pad 1 (" + b.model.library[1]->name + ") copied to pad 2.", b.toasts.last);
    b.check (dragSound (a, c, RIGHT | SHIFT) == "copy all" && juce::exactlyEqual (b.at (c).volDb, -9.0f), "with Shift, all");
    b.check (dragSound (d, a) == "copy all" && b.at (a).src == Source::Pluck && juce::exactlyEqual (b.at (a).hm, 30.0) && juce::exactlyEqual (b.at (a).hx, 0.2), "from a pad without a sample, all of it but its place");
    // the circle that takes the handle goes its way, also when it had bounced
    b.model.setBounce (true);
    b.run (20);                                                // the sound that it had fades out first
    PadChange turned;
    turned.sx = -1;
    b.model.control.setPad (b.at (a).slot, turned);
    b.run (2);
    const bool was = b.at (a).sx < 0;
    b.model.copyPad (d, { a }, true);
    b.run (2);
    b.check (was && b.at (a).sx > 0, "the circle goes the way of its new handle, also after a bounce");
    b.model.setBounce (false);
    b.model.select ([&] (const PadItem& p) { return p.id != d; });
    dragSound (d, c);
    b.check (b.at (c).src == Source::Pluck && b.toasts.last == "Pad 3 copied to 2 pads.", "dropped on the selection, all of it");
    const P f = b.field.squareOf (b.at (a));
    b.down (f, RIGHT);
    b.drag (f, b.field.squareOf (b.at (d)));
    b.toasts.last = {};
    b.check (b.field.cancelDrag() && ! b.field.isDragging(), "Esc ends a drag");
    b.up (b.field.squareOf (b.at (d)));
    b.check (b.toasts.last.isEmpty(), "and nothing is copied");
    b.model.removePads (b.ids());
}

void menu (Bench& b)
{
    const int a = b.pad (0.2, 0.2, 0.5, 0.5, Source::Sample), c = b.pad (0.3, 0.2, 0.6, 0.5, Source::Klang, 20);
    b.model.setPadSample ({ a }, b.model.library[0]->id);
    b.run (4);
    const auto items = [&] (int id)
    {
        StringArray names;
        const auto m = b.field.makeMenu (id);
        for (PopupMenu::MenuItemIterator i (m); i.next();) names.add (i.getItem().isSeparator ? "-" : i.getItem().text);
        return names;
    };
    const auto choose = [&] (int id, const String& name, const String& in = {})
    {
        const auto m = b.field.makeMenu (id);
        for (PopupMenu::MenuItemIterator i (m, true); i.next();)
            if (i.getItem().text == name && (in.isEmpty() || i.getItem().subMenu == nullptr) && i.getItem().itemID != 0) { b.field.menuChosen (id, i.getItem().itemID); return true; }
        return false;
    };
    b.model.selectOnly (a);
    auto names = items (a);
    names.remove (0);
    b.check (names.joinIntoString (",") == String::fromUTF8 ("mute,reverse sound,import sound\xe2\x80\xa6,sound,copy sound to,copy all to,-,lock position,clone pad,delete pad,-,stop,freeze circles"), "the menu: " + names.joinIntoString (", "));
    b.check (items (a)[0].startsWith (String::fromUTF8 ("Pad 1 \xc2\xb7 0.0 st (0 ct) \xc2\xb7 C (0.00)")), "its title: " + items (a)[0]);
    names = items (c);
    b.check (! names.contains ("sound") && ! names.contains ("copy sound to") && names[0].startsWith (String::fromUTF8 ("Pad 2 \xc2\xb7 A3 \xc2\xb7 0.0 st")), "nothing of a sample on a synthesis pad: " + names[0]);

    b.check (choose (a, "mute") && b.at (a).muted && ! b.at (c).muted && choose (a, "unmute") && ! b.at (a).muted, "mute and unmute");
    b.check (choose (a, b.model.library[2]->name) && b.at (a).sampleId == b.model.library[2]->id, "a sound of the library");
    b.model.select ([] (const PadItem&) { return true; });
    b.check (items (a)[0] == "2 pads" && choose (a, "lock position") && b.at (a).locked && b.at (c).locked, "with several selected, all of them");
    b.model.selectOnly (c);
    b.check (choose (c, "clone pad") && ! b.model.pads[2].locked && b.model.pads.size() == 3 && b.model.pads[2].src == Source::Klang && b.model.pads[2].selected && ! b.at (c).selected, "clone: the copy is selected");
    b.check (std::abs (b.model.pads[2].hx - b.at (c).hx - 30.0 / b.field.getWidth()) < 1e-6 && juce::exactlyEqual (b.model.pads[2].hm, 20.0), "beside it, with its movement, and not locked");
    b.model.select ([] (const PadItem& p) { return p.locked; });
    choose (a, "lock position");
    b.model.selectOnly (c);
    b.check (choose (c, "freeze circles") && b.model.isFrozen(), "freeze circles");
    choose (c, "freeze circles");
    b.check (choose (c, "stop") && ! b.model.isPlaying() && choose (c, "play") && b.model.isPlaying(), "stop and play");
    b.model.select ([&] (const PadItem& p) { return p.id != a; });
    b.check (choose (c, "delete pads") && b.model.pads.size() == 1 && b.model.selectedIds().empty() && b.toasts.last == "2 pads removed", "delete, with several selected");
    b.run (30);
    b.check (! b.proc.engine.status.pads[1].active && ! b.proc.engine.status.pads[2].active, "the engine has let them go");
    {
        int stop = 0;
        const auto open = b.field.makeMenu (a);                // kept: the iterator only looks at it
        for (PopupMenu::MenuItemIterator i (open); i.next();) if (i.getItem().text == "stop") stop = i.getItem().itemID;
        b.model.togglePlay();                                  // the sound ends with the menu open
        b.field.menuChosen (a, stop);
        b.check (stop != 0 && ! b.model.isPlaying(), "stop, when it has already stopped: it does not start");
        b.model.togglePlay();
    }
    b.field.menuChosen (c, 1);                                 // a pad that is not there any more: nothing
    while ((int) b.model.pads.size() < MAX_PADS) b.pad (0.5, 0.5, 0.5, 0.5);
    b.check (b.pad (0.5, 0.5, 0.5, 0.5) == 0 && b.toasts.last == "Up to 32 pads", "never more than 32");
    b.model.clonePads ({ a }, 0.1);
    b.check ((int) b.model.pads.size() == MAX_PADS, "nor by cloning");
    b.model.removePads (b.ids());
    b.check (b.model.pads.empty() && b.model.primaryId == -1, "all of them removed");
}

void keys (Bench& b)
{
    const int a = b.pad (0.2, 0.2, 0.5, 0.5), c = b.pad (0.4, 0.2, 0.52, 0.5);
    b.run (10);
    const auto press = [&] (const KeyPress& k)                 // and let go: the keyboard has nothing down
    {
        const bool taken = b.editor.keyPressed (k);
        b.editor.keyStateChanged (false);
        return taken;
    };
    const auto sounds = [&] { b.run (4); return b.model.isPlaying() && b.proc.engine.pad (b.at (a).slot).level > 0.01; };
    const KeyPress esc (KeyPress::escapeKey);
    const P square = b.field.squareOf (b.at (a));
    b.down (square);
    b.drag (square, square + P (40, 0));
    b.check (press (esc) && ! b.field.isDragging() && b.at (a).selected && sounds(), "Esc in a drag: only ends the drag, and it goes on sounding");
    b.check (press (esc) && b.model.selectedIds().empty() && sounds(), "Esc again: clears the selection");
    for (int i = 0; i < 5; ++i) press (esc);
    b.check (sounds(), "and again, and again: it never stops the sound");

    b.check (press (KeyPress (' ', {}, ' ')) && b.model.isBouncing() && press (KeyPress (' ', {}, ' ')) && ! b.model.isBouncing() && b.model.isPlaying(), "Space: bounce or wrap, not Play");
    b.check (press (KeyPress ('f', {}, 'f')) && b.model.isFrozen() && press (KeyPress ('f', {}, 'f')) && ! b.model.isFrozen(), "F: freeze");
    b.check (press (KeyPress ('g', {}, 'g')) && ! b.model.guides && press (KeyPress ('g', {}, 'g')) && b.model.guides, "G: guides");
    b.check (! press (KeyPress ('f', ModifierKeys::ctrlModifier, 'f')) && ! b.model.isFrozen(), "with Ctrl they are the host's");
    press (KeyPress (KeyPress::deleteKey));
    b.check (b.model.pads.size() == 2, "Delete with nothing selected: nothing");
    b.model.selectOnly (c);
    b.check (press (KeyPress (KeyPress::deleteKey)) && b.model.pads.size() == 1 && b.model.getPad (a) != nullptr, "Delete: the selected pads");
    b.model.removePads (b.ids());
}

void orders (Bench& b)
{
    const int a = b.pad (0.2, 0.2, 0.5, 0.5, Source::Sample), c = b.pad (0.4, 0.2, 0.5, 0.52);
    b.model.setPadSample ({ a }, b.model.library[0]->id);
    b.model.selectOnly (c);
    b.run (100);
    const auto starts = b.at (a).starts;
    b.model.editPads ({ a }, [] (PadItem& p) { p.volDb = -6; p.hx = 0.3; });
    b.run (4);
    b.check (starts > 0 && b.at (a).starts == starts && std::abs (b.proc.engine.pad (b.at (a).slot).vol - std::pow (10.0, -6 / 20.0)) < 1e-6, "a change of volume does not start the sound again");
    b.model.removePads (b.ids());

    // with no audio (a host that is stopped): the circles can be moved all the same
    ClinamenProcessor still;
    auto& m = still.model;
    m.readEngine();
    const int first = m.pads[0].id;
    m.holdCircle (first, 0.25, 0.75);
    m.readEngine();
    b.check (juce::exactlyEqual (m.pads[0].x, 0.25) && m.pads[1].d > 0, "with no audio running the circles can be moved, and have their size");
    m.dropCircle (first);
    still.prepareToPlay (48000, 512);
    AudioBuffer<float> buf (2, 512);
    MidiBuffer midi;
    for (int i = 0; i < 4; ++i) still.processBlock (buf, midi);
    m.readEngine();
    b.check (std::abs (m.pads[0].x - 0.25) < 0.01, "and when it comes they start from there");
}

void writeWav (const File& f, double sr, int channels, int length, float dc)
{
    f.deleteFile();
    std::unique_ptr<OutputStream> out = f.createOutputStream();
    WavAudioFormat wav;
    auto writer = wav.createWriterFor (out, AudioFormatWriterOptions {}.withSampleRate (sr).withNumChannels (channels).withBitsPerSample (24));
    AudioBuffer<float> buf (channels, length);
    for (int c = 0; c < channels; ++c) FloatVectorOperations::fill (buf.getWritePointer (c), c == 0 ? dc : 0.0f, length);
    writer->writeFromAudioSampleBuffer (buf, 0, length);
}

/** The files are read by another thread: what comes after needs the message loop. */
std::unique_ptr<Bench> loading;
int loadPad = 0, replaced = 0;
File loadDir;
void load (const Check& check)
{
    loading = std::make_unique<Bench> (check);
    auto& b = *loading;
    loadPad = b.pad (0.5, 0.5, 0.5, 0.5);
    b.pad (0.6, 0.5, 0.6, 0.5);
    loadDir = File::createTempFile ("clinamen");
    loadDir.createDirectory();
    writeWav (loadDir.getChildFile ("one.wav"), 44100, 2, 300000, 0.5f);      // longer than one piece
    writeWav (loadDir.getChildFile ("two.WAV"), 48000, 1, 4800, 0.25f);
    loadDir.getChildFile ("bad.wav").replaceWithText ("this is not audio");
    StringArray names;
    for (auto* n : { "one.wav", "two.WAV", "bad.wav", "notes.txt" }) names.add (loadDir.getChildFile (n).getFullPathName());
    check (b.editor.isInterestedInFileDrag (names) && ! b.editor.isInterestedInFileDrag ({ names[3] }), "audio files can be dropped, and others not");
    const auto at = b.editor.getLocalPoint (&b.field, b.field.squareOf (b.at (loadPad))).roundToInt();
    b.editor.fileDragMove (names, at.x, at.y);
    b.editor.filesDropped (names, at.x, at.y);
}
bool loaded (const Check& check)
{
    auto& b = *loading;
    if (b.model.isLoading()) return false;
    const auto& p = b.at (loadPad);
    if (replaced != 0)
    {
        check (b.model.library.size() == 8 && p.sampleId != replaced && b.model.getSample (p.sampleId) != nullptr, "a file loaded again takes the place of the old one");
        loading.reset();
        loadDir.deleteRecursively();
        return true;
    }
    const auto* s = b.model.getSample (p.sampleId);
    check (s != nullptr && s->name == "one.wav" && p.src == Source::Sample, "a file dropped on a pad: it plays it");
    if (s == nullptr) { loading.reset(); return true; }
    const auto* data = b.model.control.findSample (s->id);
    check (data->data.size() == 300000 && std::abs (data->data.back() - 0.25f) < 1e-4f && std::abs (data->sr - 44100) < 0.1, "mixed to mono, whole");
    check (b.model.library.size() == 8 && b.model.pads[1].src == Source::Lines, "the other one is only in the library");
    check (b.toasts.error && b.toasts.last == "Could not read: bad.wav", "the one that is not audio is told");
    // the same name again: the pad goes on with the new one
    replaced = p.sampleId;
    b.model.importAudioFiles ({ loadDir.getChildFile ("one.wav") }, {});
    return false;
}

/** How long a frame takes, with 32 pads that sound and the sand: only told. */
void frameTime (Bench& b)
{
    for (int k = 0; k < MAX_PADS; ++k)
        b.pad (0.05 + 0.03 * k, 0.1 + 0.8 * ((k * 7) % 32) / 32.0, 0.1 + 0.8 * ((k * 5) % 32) / 32.0, 0.1 + 0.8 * ((k * 11) % 32) / 32.0, (Source) (k % NUM_SOURCES), 30);
    for (const float scale : { 1.0f, 2.0f })
    {
        Image image (Image::RGB, roundToInt ((float) b.field.getWidth() * scale), roundToInt ((float) b.field.getHeight() * scale), true);
        double ms = 0;
        for (int i = 0; i < 12; ++i)
        {
            b.run (6);
            b.field.tick();
            Graphics g (image);
            g.addTransform (AffineTransform::scale (scale));
            const double t = Time::getMillisecondCounterHiRes();
            b.field.paint (g);
            if (i >= 2) ms += (Time::getMillisecondCounterHiRes() - t) / 10;
        }
        std::cout << "         a frame with 32 pads, " << image.getWidth() << " x " << image.getHeight() << ": " << String (ms, 1).toStdString() << " ms" << std::endl;
    }
    b.model.removePads (b.ids());
}

/** Every shape, with its control from one end to the other, and every state: to look at it, and to compare it with the web's. */
void sheet (const File& folder)
{
    std::unique_ptr<ClinamenProcessor> made = std::make_unique<ClinamenProcessor>();      // not on the stack: 150 KB each, and Windows gives 1 MB
    ClinamenProcessor& proc = *made;
    auto& m = proc.model;
    m.playing = false;
    m.sand = false;
    std::vector<int> all;
    for (auto& p : m.pads) all.push_back (p.id);
    m.removePads (all);
    for (int k = 0; k < 30; ++k)
    {
        const int row = k / 5, col = k % 5;
        PadItem p;
        p.src = (Source) row;
        p.hx = 0.1 + 0.18 * col; p.hy = 0.1 + 0.16 * row;
        p.x = p.hx + 0.05; p.y = p.hy + 0.05;
        p.ha = 0.7 * k; p.hm = col == 2 ? 0 : 8 * col + 5;
        const double v = col / 4.0;
        p.synth.tone = p.synth.shimmer = p.synth.bright = v;
        p.synth.partials = 2 + 10 * v;
        p.sampleId = row == 0 && col == 4 ? 0 : m.library[(size_t) col]->id;
        p.reverse = col == 1; p.muted = col == 3;
        const int id = m.createPad (p);
        m.getPad (id)->selected = col == 0;
        m.getPad (id)->locked = col == 1;
    }
    FieldComponent field (m);
    field.setSize (1280, 756);
    m.readEngine();
    const auto image = field.createComponentSnapshot (field.getLocalBounds(), true, 2.0f);
    const auto f = folder.getChildFile ("sheet.png");
    f.deleteFile();
    FileOutputStream os (f);
    PNGImageFormat().writeImageToStream (image, os);
}
} // namespace

void fieldTests (const Check& check, const File& shots)
{
    {
        Bench b (check);
        selecting (b);
        moving (b);
        handles (b);
        circles (b);
        sounds (b);
        menu (b);
        keys (b);
        orders (b);
        frameTime (b);
    }
    if (shots != File()) sheet (shots);
    load (check);
}
bool fieldTestsDone (const Check& check) { return loaded (check); }
