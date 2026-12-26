// Clinamen — the field. SPDX-License-Identifier: GPL-3.0-or-later
#include "FieldComponent.h"
#include "Guides.h"
#include "../ixi/look/IxiUiKit.h"

namespace clinamen
{
using namespace juce;
using namespace ixi::ui;
using P = Point<float>;

static constexpr float CLICK_PX = 3, SOUND_CLICK_PX = 4;      // less than this is a click
static constexpr double THROW_MS = 80, THROW_MIN = 60, THROW_FULL = 1200;      // the last of the movement that counts; hand speeds, units per second: less is no throw, more is the top of the handle
static const Colour GREY_FILL { slate400.withAlpha (0.5f) };

/** A dashed line as one path: much faster than Graphics::drawDashedLine, which draws each piece on its own. */
static void drawDashes (Graphics& g, Line<float> line, float on, float off, float thickness)
{
    const float length = line.getLength();
    if (length < 0.1f) return;
    const P along = (line.getEnd() - line.getStart()) / length, across = P (-along.y, along.x) * (thickness / 2);
    Path dashes;
    dashes.preallocateSpace ((int) (length / (on + off) + 1) * 13);
    for (float at = 0; at < length; at += on + off)
    {
        const P a = line.getStart() + along * at, b = line.getStart() + along * std::min (length, at + on);
        dashes.addQuadrilateral (a.x + across.x, a.y + across.y, b.x + across.x, b.y + across.y, b.x - across.x, b.y - across.y, a.x - across.x, a.y - across.y);
    }
    g.fillPath (dashes);
}

static Rectangle<float> around (P centre, float radius) { return Rectangle<float> (2 * radius, 2 * radius).withCentre (centre); }

FieldComponent::FieldComponent (Model& m) : model (m)
{
    model.addListener (this);
    setOpaque (true);
    setRepaintsOnMouseActivity (false);
    startTimerHz (15);                              // 60 while dragging (guide §3)
}

FieldComponent::~FieldComponent()
{
    cancelDrag();
    model.removeListener (this);
}

void FieldComponent::resized()
{
    if (getWidth() <= 0 || getHeight() <= 0) return;
    model.aspect = (double) getWidth() / getHeight();
    model.centsStep = rulerStep (model.engineParams(), (float) getHeight());
    dirty = true;
}

void FieldComponent::setFast (bool fast)
{
    const int ms = fast ? 1000 / 60 : 1000 / 15;
    if (getTimerInterval() != ms) startTimer (ms);  // each startTimer begins the wait again (guide §3)
}

// ---------------------------------------------------------------- where things are
P FieldComponent::squareOf (const PadItem& p) const { return { (float) p.hx * (float) getWidth(), (float) p.hy * (float) getHeight() }; }
P FieldComponent::circleOf (const PadItem& p) const { return { (float) p.x * (float) getWidth(), (float) p.y * (float) getHeight() }; }
P FieldComponent::handleOf (const PadItem& p) const
{
    const float length = (float) (HANDLE_R0 + p.hm) * unit();
    return squareOf (p) + P (std::cos ((float) p.ha), std::sin ((float) p.ha)) * length;
}

int FieldComponent::padAt (P at) const
{
    // the selected ones are drawn on top, so they are found first
    for (const bool selected : { true, false })
        for (auto p = model.pads.rbegin(); p != model.pads.rend(); ++p)
            if (p->selected == selected)
                if (const P d = at - squareOf (*p); std::abs (d.x) <= BOX / 2 + 2 && std::abs (d.y) <= BOX / 2 + 2) return p->id;
    return 0;
}

int FieldComponent::handleAt (P at) const
{
    for (auto p = model.pads.rbegin(); p != model.pads.rend(); ++p)
        if (at.getDistanceFrom (handleOf (*p)) <= 8) return p->id;
    return 0;
}

/** The nearest circle within reach: 16 px, and up to 40 the faster it goes, to catch it on the way. */
int FieldComponent::circleAt (P at) const
{
    const auto e = model.engineParams();
    int best = 0;
    float nearest = 1e9f;
    for (const auto& p : model.pads)
    {
        const float speed = e.freeze ? 0.0f : (float) (p.hm * HANDLE_K * e.speed) * unit();        // px per second
        const float d = at.getDistanceFrom (circleOf (p));
        if (d <= 16 + std::min (24.0f, speed * 0.3f) && d < nearest) { best = p.id; nearest = d; }
    }
    return best;
}

FieldComponent::Under FieldComponent::under (P at) const
{
    if (circlesFirst && circlesFirst())
        if (const int id = circleAt (at); id != 0) return { Under::Circle, id };
    if (const int id = handleAt (at); id != 0) return { Under::Handle, id };
    if (const int id = padAt (at); id != 0) return { Under::Square, id };
    if (const int id = circleAt (at); id != 0) return { Under::Circle, id };
    return {};
}

// ---------------------------------------------------------------- what moves
bool FieldComponent::isSounding (const PadItem& p) const { return model.isPlaying() && p.hasSound() && ! p.off && p.level > 0.002f; }

/** How loud a pad is, 0..1: its circle times its Vol. (the default Vol. = 1). The root keeps the quiet ones visible. */
float FieldComponent::pulseSize (const PadItem& p, double level) const
{
    const double gain = p.volDb <= -60 ? 0.0 : std::pow (10.0, (p.volDb - DEFAULT_PAD_DB) / 20.0);
    return (float) std::pow (std::min (1.0, level * gain), 0.7);
}

/** A circle that touches the line of another note of the grid shows it: its centre fills for a moment and a ring opens from it, as strong as the pad
    sounds. Only on the line, not when the note changes for another reason (another scale, a jump); not with Grid Off nor Cents. */
void FieldComponent::showNote (const PadItem& p, Look& l)
{
    const auto e = model.engineParams();
    const bool steps = e.playing && p.line && (e.grid == ixi::PitchGrid::Scale || e.grid == ixi::PitchGrid::Harmonic);
    const auto was = l.shown;
    l.shown = steps ? std::optional<double> (model.pitchOf (p)) : std::nullopt;
    if (! steps || ! was || std::abs (*l.shown - *was) < 1e-4 || ! model.padAnimation || p.off || ! p.hasSound()) return;
    const double range = std::max (e.pitchMax, e.pitchMin + 1) - e.pitchMin, level = p.isStruck() ? p.d / e.reach : p.level;
    if (level < 0.002 || std::abs (e.pitchMin + (1 - p.y) * range - *l.shown) > 0.02 * range) return;
    l.turn = 1;
    l.turnSize = pulseSize (p, level);
    l.turnAt = { (float) p.x, (float) (1 - (*l.shown - e.pitchMin) / range) };
}

void FieldComponent::advance (PadItem& p, Look& l, float dt)
{
    if (l.id != p.id)                               // another pad in this slot
    {
        l = {};
        l.id = p.id;
        l.beat = juce::Random::getSystemRandom().nextFloat();
        l.given = p.given;
    }
    const auto fade = [&] (float& v, float seconds) { if (v > 0) { v = std::max (0.0f, v - dt / seconds); dirty = true; } };
    fade (l.turn, 0.42f);
    fade (l.flash, 0.14f);
    fade (l.ring, 0.42f);

    if (p.given != l.given) { l.given = p.given; l.flash = l.ring = l.hit = 1; dirty = true; }
    if (p.starts != l.starts)                       // guide §3, "Trigger feedback"
    {
        if (l.starts != 0 && p.hasSound())
        {
            l.flash = l.ring = 1;
            l.hit = p.isStruck() ? pulseSize (p, p.d / model.engineParams().reach) : 1.0f;      // as hard as it was plucked
            dirty = true;
        }
        l.starts = p.starts;
    }
    showNote (p, l);

    if (! model.padAnimation) return;
    if (! isSounding (p)) { l.level = 0; return; }
    if (p.isStruck()) return;
    dirty = true;
    if (p.src == Source::Sample)                    // the level at its playhead: rises at once, falls in ~150 ms
    {
        const auto* s = model.getSample (p.sampleId);
        float now = 0;
        if (s != nullptr && ! s->peaks.empty())
        {
            const auto n = (int) s->peaks.size();
            now = s->peaks[(size_t) jlimit (0, n - 1, (int) ((p.t0 + (p.t1 - p.t0) * p.phase) * n))];
        }
        l.level = std::max (now, l.level * std::exp (-dt / 0.15f));
        return;
    }
    // Lines: faster the higher it plays; Spectral and Breath: slow
    const double rate = p.src == Source::Lines ? jlimit (0.4, 2.0, 0.8 * std::pow (2.0, (p.synth.note + model.pitchOf (p) - 57) / 24)) : p.src == Source::Spectral ? 0.6 : 0.5;
    l.beat = std::fmod (l.beat + dt * (float) rate, 1.0f);
}

void FieldComponent::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes();
    const float dt = (float) jlimit (0.0, 0.1, (now - lastTick) / 1000);
    lastTick = now;
    if (model.readEngine()) dirty = true;
    for (auto& p : model.pads) advance (p, lookOf (p), dt);

    if (model.sand && model.engineParams().plate.amount > 0)
    {
        std::array<float, PLATE_MODES> level {};
        for (size_t j = 0; j < level.size(); ++j) level[j] = model.status.plate[j].load (std::memory_order_relaxed);
        sandTime += dt;
        if (sandTime >= 0.06f) { if (sand.hear (level, sandTime)) dirty = true; sandTime = 0; }      // ~16 per second is enough, also while dragging
    }

    // a mouse-up that was lost (another window, the host) must not leave a drag on; a few ticks of grace, as one may still be on its way
    if (isDragging() && ! mouseIsDown()) { if (++buttonsUp >= 6) cancelDrag(); }
    else buttonsUp = 0;
    if (drag.kind == Drag::Sound)                   // Shift pressed or released with the mouse still
    {
        const auto* p = model.getPad (drag.id);
        const bool all = ModifierKeys::getCurrentModifiers().isShiftDown() || (p != nullptr && ! model.hasSample (*p));
        if (all != drag.all) { drag.all = all; dirty = true; }
    }
    if (dirty) { dirty = false; repaint(); }
}

// ---------------------------------------------------------------- painting
const PadShape& FieldComponent::shapeOf (const PadItem& p)
{
    PadLook k;
    k.id = p.id;
    k.hasSound = p.hasSound();
    k.src = p.src;
    k.tone = p.synth.tone; k.shimmer = p.synth.shimmer; k.bright = p.synth.bright; k.partials = p.synth.partials;
    k.t0 = p.t0; k.t1 = p.t1;
    k.sampleId = p.sampleId;
    if (p.src == Source::Sample)
        if (const auto* s = model.getSample (p.sampleId)) k.peaks = &s->peaks;
    return lookOf (p).shape.get (k);
}

/** The colour, the user's picture, the guides and the sand, in one opaque layer: the fastest to put on the screen. */
void FieldComponent::paintGround (Graphics& g)
{
    const auto e = model.engineParams();
    const auto& image = model.getImage();
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    String key;
    key << scale << "|" << getWidth() << "x" << getHeight() << "|" << model.background.toString() << "|" << (int) model.guides << "|"
        << (int) image.serial << ":" << image.amount << ":" << (int) image.crop << "|" << e.pitchMin << ":" << e.pitchMax << ":" << (int) e.grid << ":" << e.scale << ":" << e.centsStep;
    if (! ground.isValid() || key != groundKey)     // made again only when something of it changes
    {
        groundKey = key;
        const int w = jmax (1, roundToInt ((float) getWidth() * scale)), h = jmax (1, roundToInt ((float) getHeight() * scale));
        guides = {};
        if (model.guides)
        {
            guides = Image (Image::ARGB, w, h, true);
            Graphics gg (guides);
            gg.addTransform (AffineTransform::scale (scale));
            paintGuides (gg, (float) getWidth(), (float) getHeight(), e, model.isFieldDark());
        }
        ground = Image (Image::RGB, w, h, false);
        Graphics gg (ground);
        gg.fillAll (model.background);
        ixi::BackImage::draw (gg, ground.getBounds().toFloat(), image.picture.image, image.amount, image.crop, scaledImage);
        if (! image.picture.ok()) scaledImage = {};
        if (guides.isValid()) gg.drawImageAt (guides, 0, 0);
    }
    g.setOpacity (1.0f);
    blit (g, model.sand && e.plate.amount > 0 ? sand.over (ground, guides, jmax (1, roundToInt (Sand::GRAIN * scale))) : ground, *this);
}

/** Its size is the pad's volume. */
void FieldComponent::paintCircle (Graphics& g, const PadItem& p)
{
    const P at = circleOf (p);
    const float r = std::max (1.0f, (float) p.d / 2) * unit();
    const bool audible = ! p.off && p.hasSound();
    g.setColour (audible ? padColour (p.id).withAlpha (0.18f + 0.32f * std::min (1.0f, model.isPlaying() ? p.level : 0.6f)) : GREY_FILL.withMultipliedAlpha (0.25f));
    g.fillEllipse (around (at, r));
    if (! p.isStruck() || ! isSounding (p)) return;
    // Pluck, Klang: what still rings, once the circle is smaller than its sound
    const float rings = std::max (11.0f, (float) model.engineParams().reach / 2 * unit() * std::pow (p.level, 0.7f));
    if (rings <= r) return;
    g.setColour (padColour (p.id).withAlpha (std::min (0.9f, 0.3f + p.level)));
    g.drawEllipse (around (at, rings), 1);
}

/** The line from its square, and its centre, with the icon of its source. */
void FieldComponent::paintCentre (Graphics& g, const PadItem& p)
{
    const P at = circleOf (p);
    const auto colour = padColour (p.id);
    const auto& l = lookOf (p);
    g.setColour (colour.withAlpha (0.45f));
    drawDashes (g, { squareOf (p), at }, 2, 3, 1);
    if (drag.kind == Drag::Circle && std::any_of (drag.carried.begin(), drag.carried.end(), [&] (const Drag::Carried& c) { return c.id == p.id; }))
    {
        g.setColour (colour);
        g.drawEllipse (around (at, 13), 3);
    }
    if (l.turn > 0)                                 // another note: a ring opens where it touched the line, and stays there
    {
        const auto ring = around (l.turnAt * P ((float) getWidth(), (float) getHeight()), 7 * (1 + (1 + 1.5f * l.turnSize) * (1 - l.turn)));
        const float alpha = std::sqrt (l.turn) * (0.25f + 0.75f * l.turnSize);
        g.setColour (Colours::white.withAlpha (alpha));      // white under it: it lies on a circle of its own colour
        g.drawEllipse (ring, 5);
        g.setColour (colour.withAlpha (alpha));
        g.drawEllipse (ring, 2);
    }
    const bool sound = p.hasSound();
    const float r = sound ? 7.0f : 4.5f;
    if (sound) { g.setColour (Colours::white.withAlpha (0.85f)); g.fillEllipse (around (at, r)); }
    if (l.turn > 0.5f) { g.setColour (colour.withAlpha ((2 * l.turn - 1) * (0.3f + 0.7f * l.turnSize))); g.fillEllipse (around (at, r)); }
    g.setColour (colour.withAlpha (p.off ? 0.4f : 1.0f));
    g.drawEllipse (around (at, r), 1);
    if (sound) drawSourceIcon (g, p.src, at, p.off ? slate400 : colour, 0.5f);
    if (p.selected)                                 // the same mark as its square, round
    {
        g.setColour (blue);
        g.drawEllipse (around (at, r + 3), 1);
        g.setColour (Colours::white);
        g.drawEllipse (around (at, r + 2), 1);
    }
}

void FieldComponent::paintPad (Graphics& g, const PadItem& p, bool dark)
{
    const auto& shape = shapeOf (p);
    const auto& l = lookOf (p);
    const auto colour = padColour (p.id);
    const P exact = squareOf (p), at (std::round (exact.x - BOX / 2) + 0.5f + BOX / 2, std::round (exact.y - BOX / 2) + 0.5f + BOX / 2);
    const auto here = AffineTransform::translation (at);

    if (l.ring > 0)                                 // guide §3, "Trigger feedback": 1 -> 1.75; a struck one, as hard as it was struck
    {
        const float k = 1 - l.ring, hit = p.isStruck() ? l.hit : 1.0f;
        g.setColour (colour.withAlpha (l.ring * (0.15f + 0.65f * hit)));
        const auto ring = [&] (float size) { g.strokePath (shape.outline, PathStrokeType (1.0f), AffineTransform::scale (size).translated (exact)); };
        if (p.src == Source::Klang) { for (const float q : { k, k - 0.3f }) if (q > 0) ring (1.15f + 1.6f * hit * q); }
        else ring (1 + (p.isStruck() ? 1.5f * hit : 0.75f) * k);
    }

    g.setColour (Colours::white);
    g.fillPath (shape.outline, here);
    if (p.hasSound())                               // flat colour, and its sound drawn inside
    {
        const float faint = p.off ? 0.35f : 1.0f;
        const auto ink = p.off ? PAD_DARK : padInk (p.id);
        g.setColour (colour.withAlpha (faint));
        g.fillPath (shape.outline, here);
        if (l.flash > 0)
        {
            g.setColour (Colours::white.withAlpha (l.flash * 0.7f * (p.isStruck() ? l.hit : 1.0f)));
            g.fillPath (shape.outline, here);
        }
        g.setColour (ink.withAlpha (l.flash > 0 ? 1.0f : faint));
        g.strokePath (shape.ink, PathStrokeType (shape.inkWidth, PathStrokeType::curved, PathStrokeType::rounded), here);
        g.fillPath (shape.grains, here);
        if (model.padAnimation && model.isPlaying() && p.src == Source::Sample)      // the playhead moves also while the pad is silent
        {
            g.setColour (padInk (p.id) == Colours::white ? PAD_DARK : Colours::white);
            g.fillRect (at.x - BOX / 2 + std::round (p.phase * (BOX - 1)), at.y - BOX / 2, 1.5f, BOX);
        }
        if (model.padOutline) { g.setColour (PAD_DARK.withAlpha (p.off ? 0.4f : 1.0f)); g.strokePath (shape.outline, PathStrokeType (1.0f), here); }
        if (isSounding (p) && ! model.padAnimation)  // no pulses: a still ring tells that it sounds
        {
            g.setColour (colour);
            g.strokePath (shape.outline, PathStrokeType (1.0f), AffineTransform::scale (1 + 3 / shape.reach).translated (at));
        }
    }
    else
    {
        constexpr float DASHES[] = { 3, 2 };
        Path dashes;
        PathStrokeType (1.0f).createDashedStroke (dashes, shape.outline, DASHES, 2, here);
        g.setColour (slate400);
        g.fillPath (dashes);
    }

    if (p.selected)                                 // guide §3, "Selection mark"
    {
        const auto r = around (at, BOX / 2 + shape.frame + 0.5f);
        g.setColour (blue);
        g.drawRect (r, 1.0f);
        g.setColour (Colours::white);
        g.drawRect (r.reduced (1), 1.0f);
    }
    paintBeside (g, p, shape, at, dark);
    if (p.muted) { g.setColour (dark ? Colours::white : PAD_DARK); g.drawLine (at.x - 13, at.y + 13, at.x + 13, at.y - 13, 1.4f); }
    if (model.padAnimation && model.isPlaying() && p.isStruck() && ! p.off && p.phase >= 0)      // Repeat: a dot goes round once per blow, at the top when it strikes
    {
        const float a = p.phase * MathConstants<float>::twoPi - MathConstants<float>::halfPi, orbit = shape.reach + 4;
        const P dot = at + P (std::cos (a), std::sin (a)) * orbit;
        g.setColour (Colours::white);
        g.fillEllipse (around (dot, 3));
        g.setColour (colour);
        g.fillEllipse (around (dot, 2.1f));
    }
}

/** Its number, and under it a lock and an arrow (Reverse). On the right, lower or higher when the handle goes out that way; on the left at the end of the field. */
void FieldComponent::paintBeside (Graphics& g, const PadItem& p, const PadShape& shape, P at, bool dark)
{
    const float side = at.x > (float) getWidth() - 40 ? -1.0f : 1.0f, away = 5 + (p.selected ? shape.frame - 2 : 0.0f);
    const float out = std::max (p.isStruck() ? shape.reach + 5 : 0.0f, side > 0 ? shape.right : shape.left);
    const bool reversed = p.src == Source::Sample && p.reverse, marks = p.locked || reversed;
    const float x = at.x + side * (out + away), y = at.y + (side * std::cos ((float) p.ha) > 0.5f ? (std::sin ((float) p.ha) > 0 ? -9.0f : 9.0f) : 0.0f);
    const auto ink = dark ? Colours::white : PAD_DARK;

    const int number = model.padNumber (p.id);
    auto& digits = numbers[(size_t) jlimit (0, MAX_PADS, number)];
    if (digits.isEmpty())                           // around 0 in height, from 0 to the right
    {
        GlyphArrangement glyphs;
        glyphs.addLineOfText (mono (11), String (number), 0, 0);
        glyphs.createPath (digits);
        digits.applyTransform (AffineTransform::translation (-digits.getBounds().getX(), -digits.getBounds().getCentreY()));
    }
    const auto place = AffineTransform::translation (side > 0 ? x + 0.8f : x - 0.8f - digits.getBounds().getWidth(), marks ? y - 5 : y);
    g.setColour (model.background.withAlpha (0.7f));      // a rim, to be read on anything
    g.strokePath (digits, PathStrokeType (3.0f, PathStrokeType::curved), place);
    g.setColour (ink.withAlpha (p.off || ! p.hasSound() ? 0.55f : 1.0f));
    g.fillPath (digits, place);
    if (! marks) return;
    g.setColour (ink);
    float mx = x + side * 3.5f;
    if (p.locked)
    {
        g.fillRect (mx - 3.5f, y + 4, 7.0f, 5.5f);
        Path shackle;
        shackle.addCentredArc (mx, y + 4, 2.1f, 2.1f, 0, -MathConstants<float>::halfPi, MathConstants<float>::halfPi, true);
        g.strokePath (shackle, PathStrokeType (1.2f));
        mx += side * 9;
    }
    if (reversed)
    {
        Path arrow;
        arrow.addTriangle (mx - 3, y + 6.5f, mx + 2.5f, y + 3.5f, mx + 2.5f, y + 9.5f);
        g.fillPath (arrow);
    }
}

/** A stalk from the pad's edge to an arrow in a dot: its length past the ring is the speed of the circle. Grey when the circle does not move: at zero, a dot
    with a bar and no stalk; held by Freeze, a broken stalk. */
void FieldComponent::paintHandle (Graphics& g, const PadItem& p, bool held)
{
    const P from = squareOf (p), at = handleOf (p);
    const float c = std::cos ((float) p.ha), s = std::sin ((float) p.ha);
    const bool active = drag.kind == Drag::Handle && drag.id == p.id, zero = p.hm <= 0, moves = ! zero && ! held;
    const float r = active ? 6.5f : moves ? 5.5f : 4.5f;
    const auto colour = padColour (p.id);
    if (! zero)
    {
        const Line<float> stalk (from + P (c, s) * shapeOf (p).edge (c, s), at);
        g.setColour (moves ? colour : slate400);
        if (moves) g.drawLine (stalk, 1); else drawDashes (g, stalk, 3, 3, 1);
    }
    g.setColour (Colours::white);                   // a white rim: it reads over any circle
    g.fillEllipse (around (at, r + 1.5f));
    g.setColour (moves ? colour : slate200);
    g.fillEllipse (around (at, r));
    if (moves)                                      // where the circle goes now: after a bounce it turns, the stalk stays
    {
        const float a = c * (float) p.sx, b = s * (float) p.sy, z = r / 5.5f, front = 4.2f * z, back = 2.8f * z, wide = 3.2f * z, notch = 1.4f * z;
        Path arrow;
        arrow.startNewSubPath (at.x + a * front, at.y + b * front);
        arrow.lineTo (at.x - a * back - b * wide, at.y - b * back + a * wide);
        arrow.lineTo (at.x - a * notch, at.y - b * notch);
        arrow.lineTo (at.x - a * back + b * wide, at.y - b * back - a * wide);
        arrow.closeSubPath();
        g.setColour (Colours::white);
        g.fillPath (arrow);
    }
    else
    {
        g.setColour (slate400);
        g.drawEllipse (around (at, r), 1);
        g.setColour (muted);
        g.fillRect (at.x - 2.5f, at.y - 0.75f, 5.0f, 1.5f);
    }
}

void FieldComponent::paintLabel (Graphics& g, const String& text, float x, float y)
{
    const auto font = mono (11);
    const Rectangle<float> r (x, y, textWidth (font, text) + 12, 18);
    g.setColour (slate900.withAlpha (0.88f));
    g.fillRoundedRectangle (r, 3);
    g.setColour (Colours::white);
    g.setFont (font);
    g.drawText (text, r, Justification::centred, false);
}

void FieldComponent::ringPads (Graphics& g, const std::vector<int>& ids)
{
    for (const int id : ids)
        if (const auto* p = model.getPad (id))
        {
            const auto r = around (squareOf (*p), BOX / 2 + 4);
            g.setColour (blue.withAlpha (0.12f));
            g.fillRect (r);
            g.setColour (blue);
            g.drawRect (r.expanded (1), 2.0f);
        }
}

void FieldComponent::paintDrag (Graphics& g)
{
    const float W = (float) getWidth(), H = (float) getHeight();
    if (fileDropPad != 0) ringPads (g, model.soundTargets (fileDropPad));
    if (! drag.moved) return;
    const auto* p = model.getPad (drag.id);
    if (p != nullptr && (drag.kind == Drag::Handle || (drag.kind == Drag::Circle && ! p->locked)))
    {
        const String dot = String::fromUTF8 (" \xc2\xb7 ");
        String text;
        if (drag.kind == Drag::Circle) text = model.describe (*p);
        else if (p->hm <= 0) text = "Circle still";
        else
        {
            const int degrees = (roundToInt (-p->ha * 180 / MathConstants<double>::pi) + 360) % 360;
            text << "Circle speed " << roundToInt (p->hm / HANDLE_MAX * 100) << "%" << dot << degrees << String::fromUTF8 ("\xc2\xb0");
        }
        const P at = drag.kind == Drag::Circle ? circleOf (*p) : handleOf (*p);
        paintLabel (g, text, std::min (W - textWidth (mono (11), text) - 16, at.x + 10), std::max (4.0f, at.y - 26));
    }
    else if (p != nullptr && drag.kind == Drag::Sound)      // guide §3: a dotted line from the pad's edge to the pointer
    {
        auto targets = model.soundTargets (drag.over);
        targets.erase (std::remove (targets.begin(), targets.end(), drag.id), targets.end());
        ringPads (g, targets);
        const P from = squareOf (*p), d = drag.to - from;
        if (const float most = std::max (std::abs (d.x), std::abs (d.y)); most > BOX / 2)
        {
            const P start = from + d * (BOX / 2 / most);
            g.setColour (blue);
            drawDashes (g, { start, drag.to }, 2, 3, 1.5f);
            g.fillEllipse (around (start, 2.5f));
        }
        const float w = textWidth (mono (11), soundLabel()) + 12;
        paintLabel (g, soundLabel(), drag.to.x + 16 + w > W - 4 ? drag.to.x - w - 10 : drag.to.x + 16, jlimit (4.0f, std::max (4.0f, H - 22), drag.to.y + 14));
    }
    else if (drag.kind == Drag::Box)
    {
        const Rectangle<float> box (drag.from, drag.to);
        g.setColour (blue.withAlpha (0.08f));
        g.fillRect (box);
        g.setColour (blue.withAlpha (0.6f));
        g.drawRect (box, 1.0f);
    }
}

void FieldComponent::paint (Graphics& g)
{
    paintGround (g);
    const auto e = model.engineParams();
    const bool dark = model.isFieldDark();
    for (const auto& p : model.pads) paintCircle (g, p);
    for (const bool selected : { false, true })     // the selected ones on top (guide §3)
        for (const auto& p : model.pads) if (p.selected == selected) paintCentre (g, p);
    if (model.padAnimation)
        for (const auto& p : model.pads)
            if (isSounding (p) && ! p.isStruck()) drawPulse (g, p.src, shapeOf (p), squareOf (p), padColour (p.id), { lookOf (p).beat, pulseSize (p, p.level), lookOf (p).level });
    for (const bool selected : { false, true })
        for (const auto& p : model.pads) if (p.selected == selected) paintPad (g, p, dark);
    for (const auto& p : model.pads) paintHandle (g, p, e.freeze || e.speed <= 0);
    paintDrag (g);
}

// ---------------------------------------------------------------- the mouse
void FieldComponent::setFileDropPad (int id)
{
    if (id == fileDropPad) return;
    fileDropPad = id;
    repaint();
}

void FieldComponent::mouseMove (const MouseEvent& e)
{
    if (isDragging()) return;
    const auto u = under (e.position);
    const auto* p = model.getPad (u.id);
    setMouseCursor (p == nullptr ? MouseCursor::NormalCursor : u.kind != Under::Handle && p->locked ? MouseCursor::PointingHandCursor : MouseCursor::DraggingHandCursor);
}

void FieldComponent::mouseDown (const MouseEvent& e)
{
    if (isDragging()) cancelDrag();
    const auto u = under (e.position);
    drag = {};
    drag.id = u.id;
    drag.from = drag.to = e.position;
    drag.adds = e.mods.isShiftDown() || e.mods.isCtrlDown() || e.mods.isCommandDown();
    dirty = true;

    if (e.mods.isPopupMenu())
    {
        // right button (Ctrl + click on a Mac; guide §3): a click opens the menu at mouse up, a drag takes the sound to another pad. It selects nothing
        // yet: the drag may go to the selection
        if (u.kind != Under::Square && u.kind != Under::Handle) return;
        drag.kind = Drag::Sound;
        drag.all = e.mods.isShiftDown() || ! model.hasSample (*model.getPad (u.id));
        setFast (true);
        return;
    }
    if (! e.mods.isLeftButtonDown()) return;

    const auto* p = model.getPad (u.id);
    if (u.kind == Under::Nothing)
    {
        drag.kind = Drag::Box;
        if (! drag.adds) model.select ([] (const PadItem&) { return false; });
        setMouseCursor (MouseCursor::CrosshairCursor);
    }
    else if (u.kind == Under::Handle)
    {
        drag.kind = Drag::Handle;
        if (p->selected) model.primaryId = u.id; else model.selectOnly (u.id);
    }
    else
    {
        if (drag.adds) model.toggleSelected (u.id);
        else if (! p->selected) model.selectOnly (u.id);
        else model.primaryId = u.id;                // part of the selection: all of it can be dragged
        // the selection goes together, but the locked ones
        std::vector<int> ids;
        if (! p->locked) ids = p->selected ? model.selectedIds() : std::vector<int> { u.id };
        const bool circle = u.kind == Under::Circle;
        for (const int id : ids)
            if (const auto& o = *model.getPad (id); ! o.locked) drag.carried.push_back ({ id, (circle ? circleOf (o) : squareOf (o)) - e.position });
        drag.kind = circle ? Drag::Circle : Drag::Square;
        if (circle)
        {
            drag.trail.push_back ({ e.position, clock() });
            for (const auto& c : drag.carried)      // it waits under the pointer
            {
                const P at = e.position + c.offset;
                model.holdCircle (c.id, at.x / (float) getWidth(), at.y / (float) getHeight());
            }
        }
        else if (const auto* armed = model.getSample (model.armedSampleId))         // just loaded
        {
            model.setPadSample ({ u.id }, armed->id);
            model.notifyToast ("Pad " + String (model.padNumber (u.id)) + ": " + armed->name);
            model.armedSampleId = 0;
        }
        else if (! p->hasSound() && ! p->pending && model.lastSampleId != 0) model.setPadSample ({ u.id }, model.lastSampleId);      // an empty pad takes the last sound
        setMouseCursor (p->locked ? MouseCursor::PointingHandCursor : MouseCursor::DraggingHandCursor);
    }
    setFast (true);
}

void FieldComponent::aim (int id, P at)
{
    model.editPads ({ id }, [&] (PadItem& p)        // the dot follows the pointer around its square
    {
        const P d = (at - squareOf (p)) / unit();
        const double length = d.getDistanceFromOrigin();
        p.hm = jlimit (0.0, HANDLE_MAX, length - HANDLE_R0);
        if (length > 2) p.ha = std::atan2 ((double) d.y, (double) d.x);
    });
}

void FieldComponent::moveSquares (P mouse)
{
    // the one under the mouse stops at the edges, and the others keep their distance from it
    const auto to01 = [this] (P px) { return Point<double> (jlimit (0.0, 1.0, px.x / (double) getWidth()), jlimit (0.0, 1.0, px.y / (double) getHeight())); };
    P own;
    for (const auto& c : drag.carried) if (c.id == drag.id) own = c.offset;
    const auto lead = to01 (mouse + own);
    const P leadPx ((float) (lead.x * getWidth()), (float) (lead.y * getHeight()));
    for (const auto& c : drag.carried)
        model.editPads ({ c.id }, [&] (PadItem& p)
        {
            const auto at = to01 (leadPx + c.offset - own);
            p.hx = at.x;
            p.hy = at.y;
        });
}

void FieldComponent::mouseDrag (const MouseEvent& e)
{
    if (! isDragging()) return;
    if (! drag.moved && e.position.getDistanceFrom (drag.from) < (drag.kind == Drag::Sound ? SOUND_CLICK_PX : CLICK_PX)) return;
    drag.moved = true;
    drag.to = e.position;
    dirty = true;
    const auto* p = model.getPad (drag.id);
    if (drag.kind == Drag::Box) return;
    if (p == nullptr) { endDrag(); return; }
    if (drag.kind == Drag::Sound)
    {
        drag.all = e.mods.isShiftDown() || ! model.hasSample (*p);
        const int id = padAt (e.position);
        drag.over = id == drag.id ? 0 : id;
        setMouseCursor (MouseCursor::CopyingCursor);
    }
    else if (drag.kind == Drag::Handle) aim (drag.id, e.position);
    else if (p->locked)
    {
        if (! drag.warned) model.notifyToast ("Pad " + String (model.padNumber (drag.id)) + " is locked");
        drag.warned = true;
    }
    else if (drag.kind == Drag::Circle)
    {
        drag.trail.push_back ({ e.position, clock() });
        if (drag.trail.size() > 64) drag.trail.erase (drag.trail.begin());
        for (const auto& c : drag.carried)
        {
            const P at = e.position + c.offset;
            model.holdCircle (c.id, at.x / (float) getWidth(), at.y / (float) getHeight());
        }
    }
    else moveSquares (e.position);
}

/** Let go while the hand moves, a circle goes on that way: the throw sets its handle. Stopped before letting go, it keeps the direction and speed it had. */
void FieldComponent::throwCircles()
{
    const double now = clock();
    auto first = drag.trail.begin();
    while (first != drag.trail.end() && now - first->t > THROW_MS) ++first;
    if (drag.trail.end() - first < 2) return;
    const P d = (drag.trail.back().at - first->at) / unit();
    const double seconds = std::max (0.016, (now - first->t) / 1000), speed = d.getDistanceFromOrigin() / seconds;
    if (speed < THROW_MIN) return;
    std::vector<int> ids;
    for (const auto& c : drag.carried) ids.push_back (c.id);
    model.editPads (ids, [&] (PadItem& p)
    {
        p.ha = std::atan2 ((double) d.y, (double) d.x);
        p.hm = HANDLE_MAX * std::min (1.0, speed / THROW_FULL);
    });
}

void FieldComponent::mouseUp (const MouseEvent& e)
{
    if (! isDragging()) return;
    if (drag.kind == Drag::Circle && drag.moved) throwCircles();
    const auto done = drag;
    endDrag();
    if (done.kind != Drag::Sound || model.getPad (done.id) == nullptr) return;
    if (! done.moved)
    {
        // the menu acts on the selection when the pad is part of it
        if (model.getPad (done.id)->selected) model.primaryId = done.id; else model.selectOnly (done.id);
        SafePointer<FieldComponent> safe (this);
        makeMenu (done.id).showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                                          [safe, id = done.id] (int item) { if (safe != nullptr && item != 0) safe->menuChosen (id, item); });
        return;
    }
    if (const int to = padAt (e.position); to != 0 && to != done.id) model.copyPad (done.id, model.soundTargets (to), done.all);      // on itself or on the field: nothing
}

void FieldComponent::endDrag()
{
    const auto done = drag;
    drag = {};
    dirty = true;
    if (done.kind == Drag::Circle)
        for (const auto& c : done.carried) model.dropCircle (c.id);
    if (done.kind == Drag::Box && done.moved)
    {
        const Rectangle<float> box (done.from, done.to);
        model.select ([&] (const PadItem& p)
        {
            const P at = squareOf (p);
            const bool inside = at.x >= box.getX() && at.x <= box.getRight() && at.y >= box.getY() && at.y <= box.getBottom();
            return inside || (done.adds && p.selected);
        });
    }
    setMouseCursor (MouseCursor::NormalCursor);
    setFast (false);
}

bool FieldComponent::cancelDrag()
{
    if (! isDragging()) return false;
    endDrag();
    return true;
}

// ---------------------------------------------------------------- the menu of a pad (guide §3)
enum MenuItem { Mute = 1, Reverse, Import, Lock, Clone, Delete, Stop, Play, Freeze, SoundBase = 100, CopySoundBase = 10000, CopyAllBase = 20000 };

PopupMenu FieldComponent::makeMenu (int id) const
{
    PopupMenu m;
    m.setLookAndFeel (&getLookAndFeel());           // else it takes JUCE's dark colours
    const auto* p = model.getPad (id);
    if (p == nullptr) return m;
    const auto count = model.selectedIds().size();
    const bool many = count > 1;
    m.addSectionHeader (many ? String (count) + " pads" : "Pad " + String (model.padNumber (id)) + String::fromUTF8 (" \xc2\xb7 ") + model.describe (*p));
    // the sound: the same items, words and order in every ixi app
    m.addItem (Mute, p->muted ? "unmute" : "mute");
    if (p->src == Source::Sample)                   // nothing of a sample on a synthesis pad
    {
        m.addItem (Reverse, "reverse sound", true, p->reverse);
        m.addItem (Import, String::fromUTF8 ("import sound\xe2\x80\xa6"));
        PopupMenu sounds;
        for (const auto& s : model.library) sounds.addItem (SoundBase + s->id, s->name, true, s->id == p->sampleId);
        m.addSubMenu ("sound", sounds, ! model.library.empty());
    }
    const auto copyTo = [&] (int base)
    {
        PopupMenu to;
        for (const auto& o : model.pads) if (o.id != id) to.addItem (base + o.slot, "pad " + String (model.padNumber (o.id)));
        return to;
    };
    if (model.hasSample (*p)) m.addSubMenu ("copy sound to", copyTo (CopySoundBase), model.pads.size() > 1);
    m.addSubMenu ("copy all to", copyTo (CopyAllBase), model.pads.size() > 1);
    m.addSeparator();
    m.addItem (Lock, "lock position", true, p->locked);
    m.addItem (Clone, many ? "clone pads" : "clone pad", (int) model.pads.size() < MAX_PADS);
    m.addColouredItem (Delete, many ? "delete pads" : "delete pad", rose);
    m.addSeparator();
    if (model.isPlaying()) m.addItem (Stop, "stop"); else m.addItem (Play, "play");
    m.addItem (Freeze, "freeze circles", true, model.isFrozen());
    return m;
}

void FieldComponent::menuChosen (int id, int item)
{
    const auto* found = model.getPad (id);
    if (found == nullptr) return;                   // gone while the menu was open
    const PadItem p = *found;
    const auto ids = model.selectedIds();
    switch (item)
    {
        case Mute:    model.editPads (ids, [&] (PadItem& q) { q.muted = ! p.muted; }); return;
        case Reverse: model.editPads (ids, [&] (PadItem& q) { q.reverse = ! p.reverse; }); return;
        case Import:  if (onImportSound) onImportSound (ids); return;
        case Lock:    model.editPads (ids, [&] (PadItem& q) { q.locked = ! p.locked; }); return;
        case Clone:   model.clonePads (ids, cloneStep()); return;
        case Delete:  model.removePads (ids); return;
        case Stop:
        case Play:    if (model.isPlaying() == (item == Stop)) model.togglePlay(); return;      // it may have changed while the menu was open
        case Freeze:  model.setFreeze (! model.isFrozen()); return;
        default: break;
    }
    if (item >= CopySoundBase)
    {
        const bool all = item >= CopyAllBase;
        const int slot = item - (all ? CopyAllBase : CopySoundBase);
        for (const auto& o : model.pads)
            if (o.slot == slot) { model.copyPad (id, { o.id }, all); return; }      // the loop ends here: copying may repaint, not move, the pads
    }
    else if (item >= SoundBase)
    {
        model.lastSampleId = item - SoundBase;
        model.setPadSample (ids, item - SoundBase);
    }
}

} // namespace clinamen
