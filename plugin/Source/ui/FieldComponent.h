// Clinamen — the field: circles, pads, handles, sand and guides, and the mouse on them (from `draw` and the pointer of web/index.html; the
// structure, SpinDrum's). SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../Model.h"
#include "PadDrawing.h"
#include "Sand.h"

namespace clinamen
{

class FieldComponent : public juce::Component,
                       private Model::Listener,
                       private juce::Timer
{
public:
    explicit FieldComponent (Model&);
    ~FieldComponent() override;

    /** C held: the circles are taken before the squares and the handles that cover them. */
    std::function<bool()> circlesFirst;
    /** The menu's "import sound…", for those pads. */
    std::function<void (std::vector<int>)> onImportSound;
    /** For the tests: time in ms, and whether a mouse button is down. */
    std::function<double()> clock = [] { return juce::Time::getMillisecondCounterHiRes(); };
    std::function<bool()> mouseIsDown = [] { return juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown(); };

    /** Esc, Help, the window losing the focus: it ends where it is, with no throw and copying nothing. False when nothing was being dragged. */
    bool cancelDrag();
    bool isDragging() const { return drag.kind != Drag::None; }
    /** Next to the pointer, while a sound is dragged with the right button. */
    juce::String soundLabel() const { return drag.all ? "copy all" : "copy sound"; }
    /** Audio files over a pad (0: over none): the pads that will get the sound are ringed. */
    void setFileDropPad (int id);

    // where things are, px
    juce::Point<float> squareOf (const PadItem&) const;
    juce::Point<float> circleOf (const PadItem&) const;
    juce::Point<float> handleOf (const PadItem&) const;
    int padAt (juce::Point<float>) const;                      // the square under it; 0 = none

    double cloneStep() const { return (BOX + 6) / std::max (1, getWidth()); }      // how far a copy goes: beside its pad

    void tick() { timerCallback(); }                           // for the tests
    juce::PopupMenu makeMenu (int id) const;
    void menuChosen (int id, int item);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

private:
    struct Under { enum Kind { Nothing, Square, Handle, Circle } kind = Nothing; int id = 0; };
    Under under (juce::Point<float>) const;
    int handleAt (juce::Point<float>) const;
    int circleAt (juce::Point<float>) const;

    struct Drag
    {
        enum Kind { None, Box, Square, Handle, Circle, Sound } kind = None;
        int id = 0;
        juce::Point<float> from, to;                           // the mouse
        bool moved = false, adds = false, warned = false, all = false;
        int over = 0;                                          // Sound: the pad under it, never its own
        struct Carried { int id; juce::Point<float> offset; };
        std::vector<Carried> carried;                          // squares or circles, from the mouse
        struct Trail { juce::Point<float> at; double t; };
        std::vector<Trail> trail;                              // Circle: the last of the movement
    } drag;

    /** What moves by itself in the drawing of a pad. */
    struct Look
    {
        int id = 0;
        float flash = 0, ring = 0, hit = 1;                    // 1 -> 0 since its sound started, and how hard
        float beat = 0, level = 0;                             // of its pulse
        float turn = 0, turnSize = 0;                          // 1 -> 0 since its circle took another note
        juce::Point<float> turnAt;                             // 0..1
        std::optional<double> shown;                           // the note it had
        uint32_t starts = 0, given = 0;
        PadShapeCache shape;
    };

    void timerCallback() override;
    void padsChanged() override { dirty = true; }
    void padsReplaced() override { cancelDrag(); looks = {}; dirty = true; }
    void settingsChanged() override { dirty = true; }
    void advance (PadItem&, Look&, float dt);
    void showNote (const PadItem&, Look&);
    void endDrag();
    void setFast (bool);
    void aim (int id, juce::Point<float>);
    void moveSquares (juce::Point<float>);
    void throwCircles();

    bool isSounding (const PadItem&) const;
    float pulseSize (const PadItem&, double level) const;
    float unit() const { return (float) getHeight() / (float) UNITS_H; }
    const PadShape& shapeOf (const PadItem&);
    Look& lookOf (const PadItem& p) { return looks[(size_t) p.slot]; }

    void paintGround (juce::Graphics&);
    void paintCircle (juce::Graphics&, const PadItem&);
    void paintCentre (juce::Graphics&, const PadItem&);
    void paintPad (juce::Graphics&, const PadItem&, bool dark);
    void paintBeside (juce::Graphics&, const PadItem&, const PadShape&, juce::Point<float> centre, bool dark);
    void paintHandle (juce::Graphics&, const PadItem&, bool held);
    void paintDrag (juce::Graphics&);
    void paintLabel (juce::Graphics&, const juce::String&, float x, float y);
    void ringPads (juce::Graphics&, const std::vector<int>& ids);

    Model& model;
    std::array<Look, MAX_PADS> looks;
    std::array<juce::Path, MAX_PADS + 1> numbers;              // their outlines, for the rim
    Sand sand;
    ixi::BackImage::Scaled scaledImage;                         // the user's picture at the size of the field
    juce::Image ground, guides;                                // guides: alone, with nothing behind
    juce::String groundKey;
    float sandTime = 0;
    int fileDropPad = 0, buttonsUp = 0;
    double lastTick = 0;
    bool dirty = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FieldComponent)
};

} // namespace clinamen
