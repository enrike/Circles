// Clinamen — the cards of the panel. SPDX-License-Identifier: GPL-3.0-or-later
#include "PanelCards.h"
#include "PadDrawing.h"

namespace clinamen
{
using namespace juce;
using namespace ixi::ui;

// ---------------------------------------------------------------- ModelCard
void ModelCard::syncPadsBadge (const String& tip)
{
    const auto text = model.cardText();
    setBadge (text, model.cardIsAll() ? Badge::Tone::all : Badge::Tone::neutral, tip);
}

void ModelCard::syncSwitch (SwitchRow& s, bool PadItem::* value)
{
    const auto ids = model.cardIds();
    const auto on = std::count_if (ids.begin(), ids.end(), [&] (int id) { return model.getPad (id)->*value; });
    if (ids.empty() || (on > 0 && on < (int) ids.size())) s.sw.setMixed(); else s.sw.setState (on > 0);
    s.sw.setEnabled (! ids.empty());
}

void ModelCard::initPads (SwitchRow& s, const String& text, const String& tip, bool PadItem::* value)
{
    init (s, text, tip, [this, value] (bool on) { model.editPads (model.cardIds(), [&] (PadItem& p) { p.*value = on; }); });
}

void ModelCard::initParam (SliderRow& s, const char* id, const String& text, const String& tip, std::function<String (double)> format)
{
    const auto r = model.paramRange (id);
    s.slider.setNormalisableRange ({ r.start, r.end,
                                     [r] (double, double, double t) { return (double) r.convertFrom0to1 ((float) t); },
                                     [r] (double, double, double v) { return (double) r.convertTo0to1 ((float) v); } });
    for (auto& d : PARAMS) if (String (d.id) == id) s.slider.setDoubleClickReturnValue (true, d.def);
    s.slider.onDragStart = [this, id] { model.beginParam (id); };
    s.slider.onDragEnd = [this, id] { model.endParam (id); };
    s.slider.onValueChange = [this, id, &s] { if (! updating) model.moveParam (id, (float) s.slider.getValue()); };
    init (s, text, tip);
    bound.push_back ({ &s, id, std::move (format) });
}

void ModelCard::syncParams()
{
    const ScopedValueSetter<bool> svs (updating, true);
    for (auto& b : bound)
    {
        const double v = model.param (b.id);
        b.row->slider.setValue (v, dontSendNotification);
        b.row->value.setText (b.format (v));
    }
}

// ---------------------------------------------------------------- PAD
void PadCard::Title::set (const String& t, std::vector<Colour> c)
{
    if (t == text && c == colours) return;
    text = t;
    colours = std::move (c);
    repaint();
}

static Font titleFont() { return sans (10.0f).withExtraKerningFactor (0.06f); }          // as the title of a FoldHead
constexpr int COLOUR_H = 14;

int PadCard::Title::idealWidth() const
{
    const int n = (int) colours.size();
    return (n == 0 ? 0 : n == 1 ? 14 + 7 : n * 11 - 2 + 7) + (int) textWidth (titleFont(), text) + 4;
}

void PadCard::Title::paint (Graphics& g)
{
    float x = 0;
    const float w = colours.size() == 1 ? 14.0f : 9.0f;
    for (const auto c : colours)
    {
        g.setColour (c);
        g.fillRoundedRectangle (x, 0, w, (float) COLOUR_H, 3.0f);
        x += w + 2;
    }
    if (! colours.empty()) x += 5;
    g.setColour (muted);
    g.setFont (titleFont());
    g.drawText (text, getLocalBounds().withTrimmedLeft ((int) x), Justification::centredLeft, false);
}

PadCard::PadCard (Model& m) : ModelCard (m, "pad", {})
{
    addAndMakeVisible (title);
    for (auto& t : tags) { t.getProperties().set ("head", true); addChildComponent (t); head.alsoOn (t); }
    volume.slider.setRange (-60, 6);
    init (volume, "Vol.", "Pad volume, -60 to +6 dB (double-click: " + formatDb (DEFAULT_PAD_DB) + "). Its circle scales it. With more than one pad: the loudest one, and the others keep their difference with it.");
    volume.slider.onValueChange = [this] { if (! updating) model.setVolumes ((float) volume.slider.getValue()); };
    volume.slider.onDefault = [this] { model.editPads (model.cardIds(), [] (PadItem& p) { p.volDb = DEFAULT_PAD_DB; }); };
    initPads (mute, "Mute", "Silence the pad (its circle keeps moving). Also in the right-click menu", &PadItem::muted);
    initPads (lock, "Lock", "The pad and its circle cannot be moved by hand. Also in the right-click menu", &PadItem::locked);
    init (solo, "Solo", "Only the selected pads are heard; the other circles go on moving and still set their volume. Not saved in the sessions",
          [this] (bool on) { model.setSolo (on); });
    sync();
}

void PadCard::sync()
{
    const ScopedValueSetter<bool> svs (updating, true);
    const auto ids = model.cardIds();
    const auto* one = ids.size() == 1 ? model.getPad (ids.front()) : nullptr;
    std::vector<Colour> colours;                               // as on the field: up to three pads. More say nothing, and ALL PADS has its amber badge
    if (ids.size() <= 3 && ! model.cardIsAll())
        for (const int id : ids) if (const auto c = padColour (id); std::find (colours.begin(), colours.end(), c) == colours.end()) colours.push_back (c);
    title.set (one != nullptr ? "PAD #" + String (model.padNumber (one->id)) : ids.empty() ? "PAD #-" : "PAD", colours);
    // of one pad; with several, the switches say it
    const bool sample = one != nullptr && one->src == Source::Sample;
    tags[0].set (sample && one->hasSound() && ! one->muted && model.isPlaying() ? "LOOPING" : "", Badge::Tone::ok);
    tags[1].set (sample && one->reverse ? "REVERSE" : "", Badge::Tone::info);
    if (one != nullptr && one->muted) tags[2].set ("MUTED", Badge::Tone::warn);
    else                              tags[2].set (one != nullptr && one->selected && model.solo ? "SOLO" : "", Badge::Tone::info);
    tags[3].set (one != nullptr && one->locked ? "LOCKED" : "", Badge::Tone::neutral);

    const String dot = u8 (" \xc2\xb7 ");
    if (one == nullptr) syncPadsBadge ("The pads this card changes: the selected ones, or all of them when none is selected");
    else if (! sample) setBadge (sourceName (one->src) + dot + noteName (roundToInt (one->synth.note)), Badge::Tone::neutral, "Its sound");
    else if (const auto* s = model.getSample (one->sampleId)) setBadge (s->name + dot + String (s->seconds, 2) + "s", Badge::Tone::neutral, s->name);
    else if (one->pending && one->pending->loading) setBadge ("loading: " + one->pending->name, Badge::Tone::neutral, one->pending->path);
    else if (one->pending) setBadge ("missing: " + one->pending->name, Badge::Tone::warn, "The file of this session was not found: load it, and the pad plays it, with its region");
    else setBadge ("no sample", Badge::Tone::neutral, "Its sound");
    if (getWidth() > 0) placeHead();

    const float db = model.loudest();
    volume.slider.setValue (db, dontSendNotification);
    volume.value.setText (ids.empty() ? String() : formatDb (db));
    volume.slider.setEnabled (! ids.empty());
    syncSwitch (mute, &PadItem::muted);
    syncSwitch (lock, &PadItem::locked);
    solo.sw.setState (model.solo);
    for (auto* c : std::initializer_list<Component*> { &volume.name, &volume.slider, &mute.name, &mute.sw, &lock.name, &lock.sw, &solo.name, &solo.sw })
        c->setAlpha (ids.empty() ? 0.45f : 1.0f);
}

void PadCard::placeHead()
{
    int x = FoldHead::kText;
    title.setBounds (x, FoldHead::kPad, title.idealWidth(), COLOUR_H);
    x = title.getRight() + 4;
    for (auto& t : tags)
    {
        t.setVisible (t.getText().isNotEmpty());
        if (! t.isVisible()) continue;
        t.setBounds (x, FoldHead::kPad - 1, t.getIdealWidth(), 16);
        x = t.getRight() + 4;
    }
    placeBadge (x);
}

void PadCard::rows (CardRows& r)
{
    r.slider (volume, 44, 60);
    r.separator();
    r.toggles (mute, lock);
    r.toggle (solo);
}

// ---------------------------------------------------------------- SOUND SOURCE
static constexpr const char* SOURCE_TIPS[] = { "The sample chosen below, looping", "One gliding oscillator per pad.", "A cloud of frequencies around the pad's pitch.",
                                               "Like Spectral, but every band is filtered noise.", "A string, plucked while the circles meet.",
                                               "A bell or a piece of metal, struck when the circles meet." };

void SourceButtons::set (int source)
{
    if (source == chosen) return;
    chosen = source;
    setEnabled (source >= 0);
    repaint();
}

Rectangle<int> SourceButtons::cell (int i) const
{
    // each one as wide as its name, and the room that is left in equal parts
    const auto r = getLocalBounds().reduced (2);
    static const auto ends = []
    {
        std::array<float, NUM_SOURCES + 1> e {};
        for (int k = 0; k < NUM_SOURCES; ++k) e[(size_t) k + 1] = e[(size_t) k] + textWidth (mono (10.0f), sourceName ((Source) k));
        return e;
    }();
    const float room = ((float) r.getWidth() - ends.back()) / (float) NUM_SOURCES;
    const auto edge = [&] (int k) { return r.getX() + roundToInt (ends[(size_t) k] + room * (float) k); };
    return r.withLeft (edge (i)).withRight (edge (i + 1));
}

int SourceButtons::at (Point<int> p) const
{
    for (int i = 0; i < NUM_SOURCES; ++i) if (cell (i).contains (p)) return i;
    return -1;
}

void SourceButtons::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (slate100);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (slate200);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    g.setFont (mono (10.0f));
    for (int i = 0; i < NUM_SOURCES; ++i)
    {
        const auto c = cell (i);
        if (i == chosen) { g.setColour (slate800); g.fillRoundedRectangle (c.toFloat(), 2.0f); }
        const auto ink = (i == chosen ? Colours::white : muted).withMultipliedAlpha (chosen < 0 ? 0.5f : 1.0f);
        drawSourceIcon (g, (Source) i, { (float) c.getCentreX(), (float) c.getY() + 11.0f }, ink, 0.95f);
        g.setColour (ink);
        g.drawText (sourceName ((Source) i), c.withTop (c.getBottom() - 14).expanded (2, 0), Justification::centred, false);
    }
}

void SourceButtons::mouseDown (const MouseEvent& e)
{
    if (const int i = at (e.getPosition()); i >= 0 && isEnabled() && e.mods.isLeftButtonDown() && onChoose) onChoose ((Source) i);
}

String SourceButtons::getTooltip()
{
    const int i = at (getMouseXYRelative());
    return i < 0 ? String() : String (SOURCE_TIPS[i]);
}

// Repeat is kept as blows per second, as the engine wants it, and shown in BPM: once, then 20 to 720 BPM, each step of the slider the same ratio.
static double blowsAt (double place) { return place > 0 ? std::round (20 * std::pow (36, (place - 1) / 199)) / 60 : 0; }
static double placeOf (double blows) { return blows > 0 ? std::max (1.0, std::round (1 + 199 * std::log (blows * 3) / std::log (36))) : 0; }
static String blowsText (double v) { return v > 0 ? String (roundToInt (v * 60)) + " BPM" : String ("once"); }

const std::vector<SourceCard::Control>& SourceCard::controls()
{
    using S = Source;
    static const std::vector<Control> list
    {
        { "Note",       { S::Lines, S::Spectral, S::Breath, S::Pluck, S::Klang }, &Synth::note, 24, 84, 1, "What the pad plays at 0 st; the height of its circle goes up and down from there",
          [] (double v) { return noteName (roundToInt (v)); } },
        { "Detune",     { S::Sample, S::Lines, S::Spectral, S::Breath, S::Pluck, S::Klang }, &Synth::detune, 0, 100, 0,
          "Random microtonal detune, after the Grid: another one at every blow (Pluck, Klang) or loop (Sample); the others wander slowly",
          [] (double v) { return v > 0 ? u8 ("\xc2\xb1") + String (std::max (1, roundToInt (v))) + " ct" : String ("off"); } },
        { "Tone",       { S::Lines }, &Synth::tone, 0, 1, 0, "Tone, pure to reedy", formatPercent },
        { "Glide",      { S::Lines }, &Synth::glide, 0, 1, 0, "How slowly the pitch follows the circle, or slides between the notes of the Grid", formatPercent },
        { "Shimmer",    { S::Spectral, S::Breath }, &Synth::shimmer, 0, 1, 0, "How much the bands breathe", formatPercent },
        { "Ring time",  { S::Pluck }, &Synth::ringTime, 0, 1, 0, "How long a string rings", [] (double v) { return String (0.25 + v * v * 7, 1) + " s"; } },
        { "Brightness", { S::Pluck }, &Synth::bright, 0, 1, 0, "Pick brightness", formatPercent },
        { "Repeat",     { S::Pluck }, &Synth::rate, 0, 200, 1,
          "Plucks per minute (BPM) while the circles meet. All the way left: once per meeting, when they are closest", blowsText, true },
        { "Partials",   { S::Klang }, &Synth::partials, 2, 12, 1, "How many partials the object has: few, a pure tone; many, bright metal", [] (double v) { return String (roundToInt (v)); } },
        { "Harmonic",   { S::Klang }, &Synth::harmonic, 0, 1, 0, "The partials, from a bell (0 %) to a harmonic series, like a string (100 %)", formatPercent },
        { "Ring time",  { S::Klang }, &Synth::decay, 0, 1, 0, "How long it rings; the high partials die first", [] (double v) { return String (0.3 + v * v * 9.7, 1) + " s"; } },
        { "Attack",     { S::Klang }, &Synth::attack, 0, 1, 0, "From a hard blow to a sound that swells",
          [] (double v) { const double t = 0.002 * std::pow (750, v); return t < 0.1 ? String (roundToInt (t * 1000)) + " ms" : String (t, 1) + " s"; } },
        { "Repeat",     { S::Klang }, &Synth::blows, 0, 200, 1,
          "Blows per minute (BPM) while the circles meet. All the way left: once per meeting, when they are closest", blowsText, true },
    };
    return list;
}
constexpr size_t CONTROLS_BEFORE_BANDS = 4;                    // Note, Detune, Tone, Glide: Bands goes after them

static bool uses (const std::vector<Source>& list, Source s) { return std::find (list.begin(), list.end(), s) != list.end(); }

SourceCard::SourceCard (Model& m) : ModelCard (m, "src", "Sound source")
{
    sources.onChoose = [this] (Source s) { model.setSource (s); };
    add ({ &sources });

    sampleName.setText ("Sample");
    sampleBox.setTooltip ("The sound of the selected pad(s), or of every pad when none is selected");
    for (auto set : { &ComboBox::setTextWhenNoChoicesAvailable, &ComboBox::setTextWhenNothingSelected })
        (sampleBox.*set) (u8 ("\xe2\x80\x94 Choose or import audio \xe2\x80\x94"));
    sampleBox.onChange = [this] { if (! updating && sampleBox.getSelectedId() > 0) model.chooseSample (sampleBox.getSelectedId()); };
    loadBtn.setTooltip ("Load audio files into the library (also: drop them on the window)");
    loadBtn.onClick = [this] { if (onLoad) onLoad(); };
    deleteBtn.setTooltip ("Remove the sample shown in the menu from the library (the pads that use it become empty)");
    deleteBtn.onConfirm = [this] { model.deleteSample (sampleBox.getSelectedId()); };
    deleteAllBtn.setTooltip ("Empty the sample library (every pad becomes empty)");
    deleteAllBtn.onConfirm = [this] { model.deleteAllSamples(); };
    region.editor.onChange = [this] (float a, float b) { model.editPads (model.selectedIds(), [=] (PadItem& p) { p.t0 = a; p.t1 = b; }); };
    region.editor.onReset = [this] { model.notifyToast (u8 ("Region reset to the whole sample (0% \xe2\x80\x93 100%).")); };
    add ({ &sampleName, &sampleBox, &loadBtn, &deleteBtn, &deleteAllBtn, &region });
    initPads (reverse, "Reverse", "Play the region backwards. Also in the right-click menu", &PadItem::reverse);
    initPads (crossfade, "Loop crossfade", "5 ms equal-power crossfade at the loop point (max 10% of the region)", &PadItem::loopXfade);

    const Synth first;
    for (auto& c : controls())
    {
        sliders.push_back (std::make_unique<SliderRow>());
        auto& row = *sliders.back();
        row.slider.setRange (c.min, c.max, c.step);
        row.slider.setDoubleClickReturnValue (true, c.tempo ? placeOf (first.*c.value) : first.*c.value);
        row.slider.onValueChange = [this, &c, &row]
        {
            const double v = c.tempo ? blowsAt (row.slider.getValue()) : row.slider.getValue();
            if (! updating) model.setSynth ([&] (Synth& s) { s.*c.value = v; });
        };
        init (row, c.name, c.tip);
    }
    bandsName.setText ("Bands");
    bandsBox.addItemList ({ "Continuous", "Scale notes", "Harmonic series" }, 1);
    bandsBox.setTooltip ("Frequency grid: continuous, the notes of the Scale in SETTINGS, or the harmonic series of the lowest pitch of the range");
    bandsBox.onChange = [this] { if (! updating) model.setSynth ([v = bandsBox.getSelectedItemIndex()] (Synth& s) { s.bands = v; }); };
    add ({ &bandsName, &bandsBox });
    init (syncRow, "Sync", "On: every pad with Sync counts from the same moment, each at its own BPM, so they stay in time. Off: each one starts to count when its circle meets another",
          [this] (bool on)
          {
              auto ids = model.cardIds();
              ids.erase (std::remove_if (ids.begin(), ids.end(), [this] (int id) { return ! model.getPad (id)->isStruck(); }), ids.end());
              model.lastSynth.sync = on;
              model.editPads (ids, [on] (PadItem& p) { p.synth.sync = on; });
          });
    sync();
}

SliderRow& SourceCard::control (const String& text, Source s)
{
    for (size_t i = 0; i < sliders.size(); ++i) if (text == controls()[i].name && uses (controls()[i].usedBy, s)) return *sliders[i];
    jassertfalse;
    return *sliders.front();
}

/** The sample of the pad that is shown; none selected: the one that every pad has, or none, so that any choice applies. */
void SourceCard::syncSamples (const PadItem* shown)
{
    std::vector<std::pair<int, String>> now;
    for (auto& s : model.library) now.push_back ({ s->id, s->name });
    if (now != listed)
    {
        listed = now;
        sampleBox.clear (dontSendNotification);
        for (auto& [id, text] : listed) sampleBox.addItem (text, id);
    }
    int id = model.pads.empty() ? model.lastSampleId : 0;
    if (model.primary() != nullptr) id = shown->src == Source::Sample ? shown->sampleId : 0;
    else if (shown != nullptr && std::all_of (model.pads.begin(), model.pads.end(), [shown] (auto& p) { return p.src == Source::Sample && p.sampleId == shown->sampleId; })) id = shown->sampleId;
    sampleBox.setSelectedId (id, dontSendNotification);
    deleteBtn.setEnabled (id != 0);
    deleteAllBtn.setEnabled (! model.library.empty());
}

void SourceCard::sync()
{
    const ScopedValueSetter<bool> svs (updating, true);
    const auto* p = model.shown();
    syncPadsBadge ("The pads this card changes: the selected ones, or all of them when none is selected");
    sources.set (p != nullptr ? (int) p->src : -1);
    syncSamples (p);
    syncSwitch (reverse, &PadItem::reverse);
    syncSwitch (crossfade, &PadItem::loopXfade);

    // Region needs a selected pad: each one has its own waveform
    const auto* own = model.primary();
    const auto* s = own != nullptr ? model.getSample (own->sampleId) : nullptr;
    static const std::vector<float> none;
    region.editor.setPeaks (s != nullptr ? s->id : 0, s != nullptr ? s->peaks : none);
    region.setHint (own != nullptr ? String() : model.pads.empty() ? "No pads" : "Select a pad");
    region.setValues (own != nullptr ? (float) own->t0 : 0.0f, own != nullptr ? (float) own->t1 : 1.0f, s != nullptr ? s->seconds : 0.0);

    if (p != nullptr)
    {
        for (size_t i = 0; i < sliders.size(); ++i)
        {
            const auto& c = controls()[i];
            const double v = p->synth.*c.value;
            sliders[i]->slider.setValue (c.tempo ? placeOf (v) : v, dontSendNotification);
            sliders[i]->value.setText (c.format (v));
        }
        bandsBox.setSelectedItemIndex (p->synth.bands, dontSendNotification);
    }
    int struck = 0, inTime = 0;
    bool once = true;                                          // nothing to keep in time
    for (const int id : model.cardIds())
        if (const auto& q = *model.getPad (id); q.isStruck())
        {
            ++struck;
            inTime += q.synth.sync ? 1 : 0;
            once = once && (q.src == Source::Klang ? q.synth.blows : q.synth.rate) <= 0;
        }
    syncRow.sw.setEnabled (! once);
    syncRow.sw.setAlpha (once ? 0.45f : 1.0f);
    if (once || (inTime > 0 && inTime < struck)) syncRow.sw.setMixed(); else syncRow.sw.setState (inTime > 0);
    setShape (p != nullptr ? 1 + (int) p->src : 0);
}

void SourceCard::rows (CardRows& r)
{
    r.put (sources, r.row (39));
    const int now = getShape();
    const auto src = now > 0 ? (Source) (now - 1) : Source::Sample;
    if (src == Source::Sample)
    {
        auto line = r.row (22);
        r.put (sampleName, line.removeFromLeft (44));
        r.put (sampleBox, line.withTrimmedLeft (6));
        line = r.row (24);
        const int small = (line.getWidth() - 12) / 4;
        r.put (deleteAllBtn, line.removeFromRight (small));
        line.removeFromRight (6);
        r.put (deleteBtn, line.removeFromRight (small));
        r.put (loadBtn, line.withTrimmedRight (6));
        r.separator();
        r.put (region, r.row (RegionSection::kHeight));
        r.separator();
        r.toggle (reverse);
        r.toggle (crossfade);
        if (now == 0) return;                                // without pads, what a new one may need
    }
    for (size_t i = 0; i < sliders.size(); ++i)
    {
        if (i == CONTROLS_BEFORE_BANDS && (src == Source::Spectral || src == Source::Breath))
        {
            auto line = r.row (22);
            r.put (bandsName, line.removeFromLeft (62));
            r.put (bandsBox, line.withTrimmedLeft (6));
        }
        if (uses (controls()[i].usedBy, src)) r.slider (*sliders[i], 62);
    }
    if (src == Source::Pluck || src == Source::Klang) r.toggle (syncRow);
}

// ---------------------------------------------------------------- PAD CONTROL
ControlCard::ControlCard (Model& m) : ModelCard (m, "ctl", "Pad control")
{
    newBtn.setTooltip ("Add a pad near the centre, its circle still, with the last sound source or sample chosen");
    newBtn.onClick = [this] { model.newPad(); };
    cloneBtn.setTooltip ("Copy the selected pads next to them. Also in the right-click menu");
    cloneBtn.onClick = [this] { if (onClone) onClone(); };
    placesBtn.setTooltip ("Put the selected pads (or all) back together in the middle, with their circles. Locked pads stay.");
    placesBtn.onClick = [this] { model.resetPositions(); };
    killBtn.setTooltip ("Remove the selected pads (Del), or all of them when none is selected: then it asks first. Also in the right-click menu");
    killBtn.asks = [this] { return model.primary() == nullptr; };
    killBtn.minGapMs = 600;                                    // quick clicks in a row never get to all of them
    killBtn.onConfirm = [this] { model.removeCardPads(); };
    scrambleName.setText ("Scramble");
    const String end = " Acts on the selected pads, or on all of them; locked pads stay";
    padsBtn.setTooltip ("Random places all over the field for the squares: where the sound goes into the plate. The circles stay." + end);
    padsBtn.onClick = [this] { model.scramble (true, false); };
    circlesBtn.setTooltip ("Random places all over the field for the circles: pitch, pan and volume. The squares stay." + end);
    circlesBtn.onClick = [this] { model.scramble (false, true); };
    bothBtn.setTooltip ("Squares and circles, each to its own random place." + end);
    bothBtn.onClick = [this] { model.scramble (true, true); };
    vectorsBtn.setTooltip ("A random direction and speed for every circle: it turns and stretches the handles. Nothing else moves." + end);
    vectorsBtn.onClick = [this] { model.scrambleVectors(); };
    add ({ &newBtn, &cloneBtn, &placesBtn, &killBtn, &scrambleName, &padsBtn, &circlesBtn, &bothBtn, &vectorsBtn });
    sync();
}

void ControlCard::sync()
{
    syncPadsBadge ("The pads that Kill, Reset Positions and Scramble act on: the selected ones, or all of them when none is selected. Clone needs selected ones");
    const bool some = model.primary() != nullptr;
    cloneBtn.setEnabled (some);
    killBtn.setEnabled (! model.pads.empty());
    if ((some || model.pads.empty()) && killBtn.isArmed()) killBtn.disarm();
}

void ControlCard::rows (CardRows& r)
{
    r.buttons ({ &newBtn, &cloneBtn });
    r.buttons ({ &placesBtn, &killBtn });
    r.separator();
    auto line = r.row (24);
    r.put (scrambleName, line.removeFromLeft (50));
    const int w = line.getWidth() - 6;                         // four, with 6 between them
    int k = 0;
    for (auto* b : { &padsBtn, &circlesBtn, &bothBtn, &vectorsBtn })
    {
        const int from = line.getX() + 6 + (w + 6) * k / 4, to = line.getX() + 6 + (w + 6) * (k + 1) / 4 - 6;
        r.put (*b, { from, line.getY(), to - from, line.getHeight() });
        ++k;
    }
}

// ---------------------------------------------------------------- MOTION
MotionCard::MotionCard (Model& m) : ModelCard (m, "motion", "Motion")
{
    initParam (speed, "speed", "Speed", "Speed of every circle (each handle sets its own)", formatSpeed);
    initParam (reach, "reach", "Reach", "How far every circle reaches, in units of the field (height = 600). Two circles closer than this grow and sound; the original: 200",
               [] (double v) { return String (roundToInt (v)); });
    init (edges, "Edges (Space)", "Wrap: a circle that goes out at one side comes in at the other. Bounce: it turns back at the edge", [this] (bool on) { model.setBounce (on); });
    init (freeze, "Freeze (F)", "The circles stand still, and go on sounding where they are", [this] (bool on) { model.setFreeze (on); });
    sync();
}

void MotionCard::sync()
{
    syncParams();
    edges.sw.setState (model.isBouncing());
    freeze.sw.setState (model.isFrozen());
    const double v = model.param ("speed");
    setBadge (model.isFrozen() ? "Frozen" : v > 0 ? formatSpeed (v) : "Speed 0", model.isFrozen() ? Badge::Tone::info : Badge::Tone::neutral, "Speed", true);
}

void MotionCard::rows (CardRows& r)
{
    r.slider (speed);
    r.slider (reach);
    r.toggle (edges);
    r.toggle (freeze);
}

// ---------------------------------------------------------------- PLATE
PlateCard::PlateCard (Model& m) : ModelCard (m, "plate", "Plate")
{
    initParam (amount, "plate", "Amount", "The field is a plate that resonates: the sound goes in where the square is and comes out where the circle is. 100%: only the plate is heard",
               [] (double v) { return v > 0 ? formatPercent (v) : String ("off"); });
    initParam (size, "plateSize", "Size", "Size of the plate: from a small, high one (left) to a large, low one (right). In between, the two sound together",
               [] (double v) { return formatPercent ((v - PLATE_SIZE_MIN) / (PLATE_SIZE_MAX - PLATE_SIZE_MIN)); });
    initParam (ring, "plateRing", "Ring", "How long the plate rings", formatRing);
    initParam (damp, "plateDamp", "Damp", "What the plate is made of. Left: the high resonances ring longer and louder, like metal. Right: they die at once, like wood. 50%: in between", formatPercent);
    init (sand, "Sand", "The sand on the field, that gathers where the plate stands still. It changes nothing in the sound", [this] (bool on) { model.setSand (on); });
    sync();
}

void PlateCard::sync()
{
    syncParams();
    sand.sw.setState (model.sand);
    const double v = model.param ("plate");
    setBadge (v > 0 ? formatPercent (v) : "Off", Badge::Tone::neutral, "Amount", true);
}

void PlateCard::rows (CardRows& r)
{
    for (auto* s : { &amount, &size, &ring, &damp }) r.slider (*s);
    r.toggle (sand);
}

// ---------------------------------------------------------------- SETTINGS
static constexpr const char* GRID_TOASTS[] = { "Pitch grid off: the pitch glides with the circles.", "The pitch of every circle is rounded to the cent marks.",
                                               "Every pad plays in the scale (root = each sample's own pitch).",
                                               "Every pad plays on the harmonic series of the lowest pitch of the range." };

// ---------------------------------------------------------------- SAMPLING
static constexpr float REC_MIN = -60, REC_MAX = 6, REC_FLOOR = -90, REC_FALL = 22;       // dB; dB per second

float RecMeter::xOf (float db) const { return 1 + (jlimit (REC_MIN, REC_MAX, db) - REC_MIN) / (REC_MAX - REC_MIN) * ((float) getWidth() - 2); }

void RecMeter::update (float l, float r, bool two, float start, double seconds)
{
    const double now = Time::getMillisecondCounterHiRes();
    const float loud[] = { Decibels::gainToDecibels (l, REC_FLOOR), Decibels::gainToDecibels (r, REC_FLOOR) };
    const float fall = REC_FALL * (float) seconds;
    stereo = two;
    startAt = start;
    String key;
    key << (int) two << ":" << roundToInt (xOf (start));
    for (int i = 0; i < 2; ++i)
    {
        auto& s = sides[i];
        s.now = std::max (loud[i], s.now - fall);
        if (loud[i] >= s.hold) { s.hold = loud[i]; s.holdUntil = now + 1500; }
        else if (now > s.holdUntil) s.hold = std::max (s.now, s.hold - fall);
        key << "|" << roundToInt (xOf (s.now)) << ":" << roundToInt (xOf (s.hold));
    }
    if (key != shown) { shown = key; repaint(); }
}

void RecMeter::paint (Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();
    g.setColour (Colour (0xff171b22));
    g.fillRoundedRectangle (0, 0, w, h, 2);
    ColourGradient colours (Colour (0xff15803d), xOf (REC_MIN), 0, Colour (0xffb91c1c), xOf (REC_MAX), 0, false);
    for (auto& [db, c] : { std::pair (-18.f, 0xff22c55eu), { -9.f, 0xffa3e635u }, { -6.f, 0xfffacc15u }, { -3.f, 0xfffb923cu }, { 0.f, 0xffef4444u } })
        colours.addColour ((db - REC_MIN) / (REC_MAX - REC_MIN), Colour (c));
    const int bars = stereo ? 2 : 1;
    const float high = (h - 2 - 2 * (float) (bars - 1)) / (float) bars;
    for (int i = 0; i < bars; ++i)
    {
        const auto& s = sides[i];
        const float y = 1 + (float) i * (high + 2);
        if (s.now > REC_MIN) { g.setGradientFill (colours); g.fillRect (1.0f, y, xOf (s.now) - 1, high); }
        if (s.hold > REC_MIN) { g.setColour (s.hold > 0 ? Colour (0xffef4444) : Colours::white.withAlpha (0.8f)); g.fillRect (xOf (s.hold) - 1, y, 2.0f, high); }
    }
    g.setColour (Colours::white.withAlpha (0.25f));
    g.fillRect (xOf (0), 1.0f, 1.0f, h - 2);
    if (startAt > REC_START_OFF) { g.setColour (Colour (0xfffbbf24)); g.fillRect (xOf (startAt) - 1, 0.0f, 2.0f, h); }
}

SamplingCard::SamplingCard (Model& m) : ModelCard (m, "smp", "Sampling")
{
    addAndMakeVisible (meter);
    head.alsoOn (meter);
    meter.setTooltip ("Level of the source (amber mark = Start at)");
    sourceName.setText ("Source");
    for (int i = 0; i < NUM_REC_SOURCES; ++i) sourceBox.addItem (REC_SOURCE_NAMES[i], i + 1);
    sourceBox.setTooltip ("What is recorded: an input of the sound card (in a plugin, of the host), what Clinamen sounds like, or both. The input is never heard through Clinamen");
    sourceBox.onChange = [this] { if (! updating && sourceBox.getSelectedItemIndex() >= 0) model.setRecSource ((RecSource) sourceBox.getSelectedItemIndex()); };
    gain.slider.setRange (REC_GAIN_MIN, REC_GAIN_MAX, 0.1);
    init (gain, "Gain", "Level of what is recorded, one setting per source (double-click: default). Clinamen output is recorded at +12.4 dB, because a pad plays its sample about 12 dB lower: so it comes back as loud as it was");
    gain.slider.onValueChange = [this] { if (! updating) model.setRecGainDb ((float) gain.slider.getValue()); };
    gain.slider.onDefault = [this] { model.setRecGainDb (REC_GAIN_DEFAULTS[(int) model.recSource()]); };
    startAt.slider.setRange (REC_START_OFF, 0);
    init (startAt, "Start at", "Wait until the source reaches this level (all the way left: off, record at once)");
    startAt.slider.onValueChange = [this] { if (! updating) model.setRecStartAtDb ((float) startAt.slider.getValue()); };
    startAt.slider.onDefault = [this] { model.setRecStartAtDb (REC_START_OFF); };
    init (into, "Into selected", "Off: the recording goes to the next pad that you click. On: to the selected pads", [this] (bool on) { model.setRecIntoSelected (on); });
    button.setTooltip ("Start / stop sampling (R). It is saved in Music/Clinamen/recordings and added to the library");
    button.onClick = [this] { model.toggleSampling(); };
    add ({ &sourceName, &sourceBox, &intoTag, &button });
    sync();
}

void SamplingCard::sync()
{
    const ScopedValueSetter<bool> svs (updating, true);
    const float db = model.recGainDb(), start = model.recorder.startAtDb.load();
    sourceBox.setSelectedItemIndex ((int) model.recSource(), dontSendNotification);
    gain.slider.setValue (db, dontSendNotification);
    gain.value.setText (formatDb (db));
    startAt.slider.setValue (start, dontSendNotification);
    startAt.value.setText (start <= REC_START_OFF ? String ("off") : formatDb (start));
    into.sw.setState (model.recIntoSelected);
    intoTag.set (model.recIntoSelected ? "SELECTED PAD" : "NEXT PAD CLICKED", model.recIntoSelected ? Badge::Tone::info : Badge::Tone::neutral);
    setShape (model.recIntoSelected ? 1 : 0);
    tick();
}

void SamplingCard::tick()
{
    const double now = Time::getMillisecondCounterHiRes();
    float l = 0, r = 0;
    model.recorder.takePeaks (l, r);
    meter.update (l, r, model.recorder.isStereo (model.recSource()), model.recorder.startAtDb.load(), std::min (0.1, (now - lastTick) / 1000));
    lastTick = now;
    using State = SampleRecorder::State;
    const auto state = model.recorder.getState();
    if (state == State::Recording)
    {
        const double s = model.recorder.seconds();
        const int tenths = (int) (s * 10);
        setBadge (u8 ("\xe2\x97\x8f REC ") + String (tenths / 600) + ":" + String (tenths / 10 % 60).paddedLeft ('0', 2) + "." + String (tenths % 10), Badge::Tone::bad, "Recording");
    }
    if ((int) state == shownState) return;
    shownState = (int) state;
    sourceBox.setEnabled (state == State::Idle);
    if (state == State::Recording) { button.setButtonText (u8 ("\xe2\x96\xa0 Stop (R)")); button.setStyle (PanelButton::rec()); return; }
    const bool waiting = state == State::Waiting;
    setBadge (waiting ? "WAITING" : "READY", waiting ? Badge::Tone::warn : Badge::Tone::neutral, waiting ? "It records when the source reaches the Start at level" : "Ready to record");
    button.setButtonText (waiting ? u8 ("Waiting\xe2\x80\xa6 (R to cancel)") : u8 ("\xe2\x97\x8f Sample (R)"));
    button.setStyle (waiting ? PanelButton::active() : PanelButton::danger());
}

void SamplingCard::placeHead()
{
    const int left = head.getTextEnd() + 8;
    placeBadge (left);
    meter.setBounds (left, FoldHead::kPad + 1, std::max (0, badge.getX() - 8 - left), 12);
}

void SamplingCard::rows (CardRows& r)
{
    auto line = r.row (22);
    r.put (sourceName, line.removeFromLeft (52));
    r.put (sourceBox, line);
    r.slider (gain, 52);
    r.slider (startAt, 52);
    r.separator();
    line = r.row (20);
    r.put (into.sw, line.removeFromRight (std::max (76, into.sw.getIdealWidth())));
    line.removeFromRight (6);
    r.put (intoTag, line.removeFromRight (intoTag.getIdealWidth()).withSizeKeepingCentre (intoTag.getIdealWidth(), 16));
    r.put (into.name, line);
    r.put (button, r.row (26));
}

// ---------------------------------------------------------------- SESSIONS
SessionsCard::SessionsCard (Model& m) : ModelCard (m, "sess", "Sessions")
{
    row.setNewSessionTooltip ("Start from scratch: eight pads with Lines together in the middle and default settings (keeps the samples)");
    row.onSelect = [this] (int i)
    {
        chosen = -2;                                           // the menu has changed by itself: it is filled again, also when nothing could be opened
        const auto text = model.selectSession (i);
        model.notifyToast (text, model.store.messageIsError);
    };
    row.onRemove = [this] (int i) { model.notifyToast (model.store.remove (i)); model.notifySessions(); };
    row.onSave = [this] { if (onSave) onSave(); };
    row.onImport = [this] { if (onImport) onImport(); };
    row.onNew = [this] { model.newSession(); };
    add ({ &row });
    sync();
}

void SessionsCard::sync()
{
    const auto names = model.store.displayNames();
    const int now = model.store.selectedIndex();
    if (names == listed && now == chosen) return;
    listed = names;
    chosen = now;
    row.setSessions (names, now);
    setBadge (now >= 0 ? names[now] : names.isEmpty() ? "No sessions" : "None selected", Badge::Tone::neutral, "The session that is open", true);
}

void SessionsCard::rows (CardRows& r) { r.put (row, r.row (ixi::SessionRow::idealHeight)); }

// ---------------------------------------------------------------- SETTINGS
SettingsCard::SettingsCard (Model& m) : ModelCard (m, "set", "Settings")
{
    rangeName.setText ("Pitch Range");
    range.setRange (-36, 36, 1);
    range.setTooltip ("Bottom = minimum, Top = maximum. Double-click: reset to +/-12 st");
    range.onDragStart = [this] { model.beginParam ("pitchMin"); model.beginParam ("pitchMax"); };
    range.onDragEnd = [this] { model.endParam ("pitchMin"); model.endParam ("pitchMax"); };
    range.onValueChange = [this]
    {
        if (updating) return;
        double lo = range.getMinValue(), hi = range.getMaxValue();
        if (hi < lo + 1) { if (range.getThumbBeingDragged() == 1) lo = hi - 1; else hi = lo + 1; }
        if (lo < -36) { lo = -36; hi = -35; }
        if (hi > 36) { hi = 36; lo = 35; }
        setRange (lo, hi);
    };
    range.onDefault = [this] { model.setParam ("pitchMin", -12); model.setParam ("pitchMax", 12); };
    for (int i = 0; i < 3; ++i) ends[i].setText (i == 0 ? "-36" : i == 1 ? "0 st" : "+36");

    gridName.setText ("Grid");
    for (int i = 0; i < ixi::kNumPitchGrids; ++i) gridBox.addItem (ixi::kPitchGridNames[i], i + 1);
    gridBox.setTooltip ("What the pitch of every circle is rounded to as it moves");
    gridBox.onChange = [this]
    {
        const int i = gridBox.getSelectedItemIndex();
        if (updating || i < 0) return;
        model.setParam ("pitchGrid", (float) i);
        model.notifyToast (GRID_TOASTS[i]);
    };
    for (int i = 0; i < ixi::kNumScales; ++i) scaleBox.addItem (ixi::kScales[i].name, i + 1);
    scaleBox.setTooltip ("Scale for the Scale grid. Its root is each sample's own pitch (0 st).");
    scaleBox.onChange = [this]
    {
        const int i = scaleBox.getSelectedItemIndex();
        if (updating || i < 0) return;
        model.setParam ("scale", (float) i);
        model.notifyToast (String ("Scale: ") + ixi::kScales[i].name + ".");
    };

    backgroundName.setText ("Background");
    backgroundBtn.onClick = [this] { chooseBackground(); };
    guidesBtn.setTooltip ("Show or hide the pitch grid, the ruler and the pitch/pan labels (G)");
    guidesBtn.onClick = [this] { model.setGuides (! model.guides); };
    add ({ &rangeName, &rangeValue, &range, &ends[0], &ends[1], &ends[2], &gridName, &gridBox, &scaleBox, &backgroundName, &backgroundBtn, &guidesBtn });
    imageName.setText ("Image");
    imageName.setTooltip ("A picture of yours behind the field. It changes nothing in the sound");
    imageBtn.onClick = [this] { if (onLoadImage) onLoadImage(); };
    imageDelete.setTooltip ("Remove the background image");
    imageDelete.setTitle ("Remove the background image");
    imageDelete.onClick = [this] { model.removeImage(); };
    amount.slider.setRange (0, 1);
    init (amount, "Amount", "How much of the image shows over the background colour (double-click: 35%)");
    amount.slider.onValueChange = [this] { if (! updating) model.setImageAmount ((float) amount.slider.getValue()); };
    amount.slider.onDefault = [this] { model.setImageAmount (ixi::BackImage::kDefaultAmount); };
    init (fit, "Fit", "Stretch: every pad stays on the same point of the image when the window changes. Crop: the image keeps its proportions and fills the field",
          [this] (bool on) { model.setImageCrop (on); });
    add ({ &imageName, &imageBtn, &imageDelete });
    init (animation, "Pad animation", "Playhead and pulses of the pads, and the ring of a circle that changes note. Turn off to save CPU on slow computers",
          [this] (bool on) { model.setPadAnimation (on); });
    init (outline, "Pad outline", "A thin dark line around the pads. It changes nothing in the sound", [this] (bool on) { model.setPadOutline (on); });
    resetBtn.setTooltip ("Back to the default settings and pad layout and the cards as they were (keeps the samples, the pad sounds and the session list)");
    resetBtn.onConfirm = [this] { model.resetToDefault(); };
    add ({ &resetBtn });
    sync();
}

void SettingsCard::setRange (double lo, double hi)
{
    model.moveParam ("pitchMin", (float) lo);
    model.moveParam ("pitchMax", (float) hi);
}

void SettingsCard::chooseBackground()
{
    struct Picker : ColourSelector, ChangeListener
    {
        explicit Picker (SettingsCard& c) : ColourSelector (showColourspace | showSliders), card (&c)
        {
            setCurrentColour (c.model.background, dontSendNotification);
            setSize (240, 260);
            addChangeListener (this);
            ixi::ui::wheelOnlyScrolls (*this);
        }
        ~Picker() override { removeChangeListener (this); }
        void changeListenerCallback (ChangeBroadcaster*) override { if (card != nullptr) card->model.setBackground (getCurrentColour()); }
        SafePointer<SettingsCard> card;
    };
    auto* editor = findParentComponentOfClass<AudioProcessorEditor>();
    if (editor == nullptr) return;
    CallOutBox::launchAsynchronously (std::make_unique<Picker> (*this), editor->getLocalArea (&backgroundBtn, backgroundBtn.getLocalBounds()), editor);
}

/** The name of the image in its button, cut if it has to be. */
void SettingsCard::nameImage()
{
    const String whole = model.imageName();
    String t = model.hasImage() ? whole : String ("Load Image");
    for (int n = whole.length() - 1; model.hasImage() && n > 0 && textWidth (sans (11.0f), t) > (float) imageBtn.getWidth() - 14; --n)
        t = whole.substring (0, n).trimEnd() + u8 (IXI_ELLIPSIS);
    imageBtn.setButtonText (t);
}

void SettingsCard::sync()
{
    const ScopedValueSetter<bool> svs (updating, true);
    const int lo = roundToInt (model.param ("pitchMin")), hi = std::max (lo + 1, roundToInt (model.param ("pitchMax")));
    range.setMinAndMaxValues (lo, hi, dontSendNotification);
    const auto st = [] (int v) { return (v > 0 ? "+" : "") + String (v); };
    rangeValue.setText (st (lo) + " to " + st (hi) + " st");
    const auto grid = ixi::pitchGridFromIndex (roundToInt (model.param ("pitchGrid")));
    const int scale = ixi::clampScale (roundToInt (model.param ("scale")));
    gridBox.setSelectedItemIndex ((int) grid, dontSendNotification);
    scaleBox.setSelectedItemIndex (scale, dontSendNotification);
    // the bands of Spectral and Breath may go on it too
    scaleBox.setEnabled (grid == ixi::PitchGrid::Scale || std::any_of (model.pads.begin(), model.pads.end(), [] (auto& p) { return (p.src == Source::Spectral || p.src == Source::Breath) && p.synth.bands == 1; }));
    backgroundBtn.setStyle ({ model.background, model.background.brighter (0.1f), line, slate700 });
    backgroundBtn.setTooltip ("Field colour #" + model.background.toDisplayString (false).toLowerCase() + ". Click to change it");
    guidesBtn.setButtonText (model.guides ? "Hide Guides (G)" : "Show Guides (G)");
    guidesBtn.setStyle (model.guides ? PanelButton::normal() : PanelButton::active());
    const auto& image = model.getImage();
    imageBtn.setTooltip (model.hasImage() ? model.imageName() + (image.picture.ok() ? String() : String (" (it is not where it was)")) + ". Click to choose another"
                                          : String ("Load a PNG or JPG (also: drop it on the window)"));
    amount.slider.setValue (image.amount, dontSendNotification);
    amount.value.setText (formatPercent (image.amount));
    fit.sw.setState (image.crop);
    nameImage();
    setShape (model.hasImage() ? 1 : 0);
    animation.sw.setState (model.padAnimation);
    outline.sw.setState (model.padOutline);
    setBadge (grid == ixi::PitchGrid::Off ? String() : String (grid == ixi::PitchGrid::Scale ? ixi::kScales[scale].name : ixi::kPitchGridNames[(int) grid]), Badge::Tone::info, "Grid", true);
}

void SettingsCard::rows (CardRows& r)
{
    auto block = r.row (16 + 21 + 12);
    auto line = block.removeFromTop (16);
    r.put (rangeValue, line.removeFromRight (100));
    r.put (rangeName, line);
    r.put (range, block.removeFromTop (21).expanded (5, 0).withHeight (22));
    for (auto& e : ends) r.put (e, block);
    line = r.row (22);
    r.put (gridName, line.removeFromLeft (38));
    line.removeFromLeft (6);
    r.put (gridBox, line.removeFromLeft (92));
    r.put (scaleBox, line.withTrimmedLeft (6));
    r.separator();
    line = r.row (24);
    r.put (guidesBtn, line.removeFromRight ((line.getWidth() - 6) / 2));
    r.put (backgroundName, line.removeFromLeft (66));
    r.put (backgroundBtn, line.withTrimmedLeft (2).withWidth (26).reduced (0, 2));
    line = r.row (22);
    r.put (imageName, line.removeFromLeft (52));
    if (model.hasImage())
    {
        r.put (imageDelete, line.removeFromRight (22));
        line.removeFromRight (6);
    }
    r.put (imageBtn, line);
    nameImage();
    if (model.hasImage())
    {
        r.slider (amount, 52);
        r.toggle (fit);
    }
    r.separator();
    r.toggle (animation);
    r.toggle (outline);
    r.separator();
    r.put (resetBtn, r.row (20).removeFromRight (104));
}

} // namespace clinamen
