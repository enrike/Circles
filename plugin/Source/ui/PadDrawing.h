// Clinamen — how a pad is drawn: its shape, the icon of its source and what leaves it while it sounds (the web's `padShape`, `SRC_ICONS`, `drawPulse`).
// Kept apart on purpose, as the drawings may change: values of a pad come in, paths go out; nothing here of the engine, the sessions or the mouse.
// The area to click is always the square of BOX px. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>
#include "../dsp/Commands.h"

namespace clinamen
{

constexpr float BOX = 24.0f;             // px, the square of a pad

/** The colour of the pad with that id (1, 2, 3...), and what reads best on it. */
juce::Colour padColour (int id);
juce::Colour padInk (int id);
inline const juce::Colour PAD_DARK { 0xff20262e };

/** What the shape of a pad depends on. One control per source deforms it. */
struct PadLook
{
    int id = 0;
    bool hasSound = false;
    Source src = Source::Sample;
    double tone = 0.0, shimmer = 0.0, bright = 0.0, partials = 0.0;
    double t0 = 0.0, t1 = 1.0;
    int sampleId = 0;
    const std::vector<float>* peaks = nullptr;                 // of the sample, over all of it
};

/** Around 0, 0. */
struct PadShape
{
    juce::Path outline, ink, grains;                           // ink: lines of inkWidth; grains: filled
    float inkWidth = 2.2f;
    std::vector<juce::Point<float>> points;                    // the outline, without its round corners
    float peak = 1e-3f;                                        // Sample: the loudest of its region
    float reach = 0, left = 0, right = 0;                      // how far it goes from the centre
    float frame = 3;                                           // px from the square to the frame of the selection

    /** From the centre to the outline, in the direction c, s. */
    float edge (float c, float s) const;
};
PadShape makePadShape (const PadLook&);

/** Made again only when something of it changes. */
class PadShapeCache
{
public:
    const PadShape& get (const PadLook&);
private:
    struct Key
    {
        int id = -1, kind = -1, sample = 0;
        double a = 0, b = 0;
        bool operator== (const Key& o) const { return id == o.id && kind == o.kind && sample == o.sample && juce::exactlyEqual (a, o.a) && juce::exactlyEqual (b, o.b); }
    } key;
    PadShape shape;
};

/** The icon of a source: strokes in a box of 18 x 16 around 0, 0. */
const juce::Path& sourceIcon (Source);
void drawSourceIcon (juce::Graphics&, Source, juce::Point<float> centre, juce::Colour, float size = 1.0f);

/** What leaves the square while a pad sounds: each source its own way. Pluck and Klang have none: they ring at every blow. */
struct Pulse
{
    float beat = 0;                                            // 0..1, goes round
    float size = 0;                                            // 0..1, how loud the pad is
    float level = 0;                                           // Sample: of its wave at the playhead
};
void drawPulse (juce::Graphics&, Source, const PadShape&, juce::Point<float> centre, juce::Colour, const Pulse&);

} // namespace clinamen
