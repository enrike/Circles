// Clinamen — how a pad is drawn. SPDX-License-Identifier: GPL-3.0-or-later
#include "PadDrawing.h"

namespace clinamen
{
using namespace juce;
using P = Point<float>;

static constexpr float H = BOX / 2, PI = MathConstants<float>::pi;

Colour padColour (int id)
{
    static constexpr uint32 colours[] = { 0xff2167e8, 0xff00b984, 0xffff991c, 0xff8a48e4, 0xfff02b62, 0xff00b7d4, 0xff8bc900, 0xffe8309a };
    return Colour (colours[(size_t) jmax (0, id - 1) % 8]);
}

Colour padInk (int id)
{
    static constexpr bool dark[] = { false, true, true, false, false, true, true, false };
    return dark[(size_t) jmax (0, id - 1) % 8] ? PAD_DARK : Colours::white;
}

float PadShape::edge (float c, float s) const
{
    float e = 0;
    for (size_t i = 0; i < points.size(); ++i)
    {
        const auto a = points[i], d = points[(i + 1) % points.size()] - a;
        const float k = c * d.y - s * d.x;
        if (std::abs (k) < 1e-9f) continue;
        const float t = (a.x * d.y - a.y * d.x) / k, u = (a.x * s - a.y * c) / k;
        if (t > 0 && u >= 0 && u <= 1) e = std::max (e, t);
    }
    return e;
}

/** The polygon with its corners as arcs of radius r (the canvas's `arcTo`). */
static void addRounded (Path& path, const std::vector<P>& pts, float r)
{
    const size_t n = pts.size();
    path.startNewSubPath ((pts[0] + pts[n - 1]) * 0.5f);
    for (size_t i = 0; i < n; ++i)
    {
        const P q = pts[i], back = (i == 0 ? (pts[0] + pts[n - 1]) * 0.5f : (pts[i - 1] + q) * 0.5f) - q, on = (q + pts[(i + 1) % n]) * 0.5f - q;
        const float la = back.getDistanceFromOrigin(), lb = on.getDistanceFromOrigin();
        const P a = back / la, b = on / lb;
        const float angle = std::acos (jlimit (-1.0f, 1.0f, a.getDotProduct (b)));      // between the two sides
        const float cut = r / std::tan (angle / 2), k = r * 4.0f / 3.0f * std::tan ((PI - angle) / 4);
        path.lineTo (q + a * cut);
        path.cubicTo (q + a * (cut - k), q + b * (cut - k), q + b * cut);
    }
    path.closeSubPath();
}

/** Always the same number, 0..1, for the same i. */
static float chance (int i)
{
    const double x = std::sin (i * 127.1 + 3.7) * 43758.5453;
    return (float) (x - std::floor (x));
}

/** Klang: an irregular pentagon, another one in each pad, that Partials turns. */
static std::vector<P> klangFigure (const PadLook& p, std::initializer_list<P> figure)
{
    const float flip = chance (p.id + 40) > 0.5f ? -1.0f : 1.0f, skew = flip * (-0.06f + 0.12f * chance (p.id + 80));
    const float angle = (chance (p.id) + (float) p.partials / 24) * 2 * PI, c = std::cos (angle), s = std::sin (angle);
    std::vector<P> out;
    for (const auto q : figure)
    {
        const float u = flip * q.x + skew * q.y;
        out.push_back ({ c * u - s * q.y, s * u + c * q.y });
    }
    return out;
}

static void addLine (Path& path, P a, P b) { path.startNewSubPath (a); path.lineTo (b); }

PadShape makePadShape (const PadLook& p)
{
    PadShape q;
    auto& pts = q.points;
    pts = { { -H, -H }, { H, -H }, { H, H }, { -H, H } };
    const auto blob = [&] (float r, auto&& f)                  // round, with f (angle) more or less
    {
        pts.clear();
        for (int i = 0; i < 72; ++i)
        {
            const float a = (float) i / 72 * 2 * PI, k = r * (1 + f (a));
            pts.push_back ({ k * std::cos (a), k * std::sin (a) });
            if (i == 0) q.outline.startNewSubPath (pts.back()); else q.outline.lineTo (pts.back());
        }
        q.outline.closeSubPath();
    };
    const float tone = (float) p.tone, shimmer = (float) p.shimmer;

    if (! p.hasSound || p.src == Source::Sample)
    {
        addRounded (q.outline, pts, 2.2f);
        if (p.hasSound && p.peaks != nullptr && ! p.peaks->empty())
        {
            // the wave of its region in four bars, never mirrored: with Reverse the playhead goes back, and a mark beside the pad says it
            const auto& pk = *p.peaks;
            const int size = (int) pk.size();
            const auto at = [&] (double i) { return (int) std::floor ((p.t0 + (p.t1 - p.t0) * i / 4) * size); };
            float bars[4], top = 1e-4f;
            for (int i = 0; i < 4; ++i)
            {
                const int a = at (i), e = std::max (a + 1, at (i + 1));
                float mean = 0;
                for (int j = std::max (0, a); j < e && j < size; ++j)
                {
                    mean += pk[(size_t) j] / (float) (e - a);
                    q.peak = std::max (q.peak, pk[(size_t) j]);
                }
                bars[i] = mean;
                top = std::max (top, mean);
            }
            for (int i = 0; i < 4; ++i)
            {
                const float a = std::max (0.6f, bars[i] / top * 7.6f), x = -7.4f + (float) i * 4.93f;
                addLine (q.ink, { x, -a }, { x, a });
            }
        }
    }
    else if (p.src == Source::Lines)                           // a round shape with a sine: more uneven and deeper with Tone
    {
        const float u = 0.008f + 0.075f * tone, a = 2.4f + 6.6f * tone;
        blob (12.8f, [u] (float t) { return u * std::cos (2 * t + 0.9f) + 0.7f * u * std::cos (3 * t - 1); });
        q.ink.startNewSubPath (-7.6f, 0);
        for (int i = 1; i <= 32; ++i) q.ink.lineTo (-7.6f + 15.2f * (float) i / 32, -a * 0.8f * std::sin ((float) i / 32 * 2 * PI));
    }
    else if (p.src == Source::Spectral)                        // a barrel with rows: more unequal with Shimmer
    {
        const float w = 11.6f + 2.6f * shimmer;
        pts = { { -9.8f, -H }, { 9.8f, -H }, { w, -5 }, { w, 5 }, { 9.8f, H }, { -9.8f, H }, { -w, 5 }, { -w, -5 } };
        addRounded (q.outline, pts, 3);
        for (const P row : { P (-5.8f, 7 - 1.6f * shimmer), P (0, 7 + 3.6f * shimmer), P (5.8f, 7 - 5.4f * shimmer) })      // its height and half its length
            addLine (q.ink, { -row.y, row.x }, { row.y, row.x });
    }
    else if (p.src == Source::Breath)                          // lobes and grains: deeper, and from an even ring to scattered, with Shimmer
    {
        blob (12.4f, [shimmer] (float t) { return (0.015f + 0.15f * shimmer) * std::cos (6 * (t + PI / 2)); });
        struct Grain { float x, y, r; int turn; };
        static constexpr Grain grains[] = { { -3.8f, -6.7f, 1.9f, 0 }, { 5, -4.6f, 1.6f, 1 }, { -7.6f, 0, 1.6f, 4 }, { 0, 0, 1.8f, 0 }, { 7.4f, 2.4f, 1.4f, 2 }, { -1.7f, 6.7f, 1.8f, 3 } };
        const float k = 2 * shimmer;
        for (const auto& g : grains)
        {
            const bool centre = juce::approximatelyEqual (g.x, 0.0f) && juce::approximatelyEqual (g.y, 0.0f);
            const float b = centre ? 0.0f : 6.6f, t = (float) g.turn * 2 * PI / 5 - 2.1f, x = b * std::cos (t), y = b * std::sin (t);
            const float z = 1.7f + (g.r - 1.7f) * k;
            q.grains.addEllipse (Rectangle<float> (2 * z, 2 * z).withCentre ({ x + (g.x - x) * k * 0.75f, y + (g.y - y) * k * 0.75f }));
        }
    }
    else if (p.src == Source::Pluck)                           // a rhombus: sharper with Brightness, as wide with round corners as with sharp ones
    {
        const float c = 0.8f + 9 * (1 - (float) p.bright), v = H * 1.25f, d = v + c * 0.414f, t = c * 0.707f;
        addRounded (q.outline, { { 0, -d }, { d, 0 }, { 0, d }, { -d, 0 } }, c);
        pts = { { 0, -v }, { t, t - d }, { d - t, -t }, { v, 0 }, { d - t, t }, { t, d - t }, { 0, v }, { -t, d - t }, { t - d, t }, { -v, 0 }, { t - d, -t }, { -t, t - d } };
        q.ink.startNewSubPath (-7.9f, 0.5f);
        for (const P w : { P (-3.8f, 0.5f), P (-1.9f, -7.2f), P (1.4f, 6), P (4.1f, -1.7f), P (5.8f, 2.9f), P (8.6f, 0.2f) }) q.ink.lineTo (w);
        q.inkWidth = 2;
    }
    else
    {
        pts = klangFigure (p, { { -13, -7.2f }, { 5.3f, -13 }, { 13.2f, -0.5f }, { 7.7f, 13 }, { -9.8f, 9.6f } });
        addRounded (q.outline, pts, 1.6f);
        const auto core = klangFigure (p, { { -6.7f, -4.8f }, { 3.4f, -7.4f }, { 7.9f, -0.5f }, { 3.4f, 7.7f }, { -5, 6.2f } });
        q.ink.startNewSubPath (core[0]);
        for (size_t i = 1; i < core.size(); ++i) q.ink.lineTo (core[i]);
        q.ink.closeSubPath();
        q.inkWidth = 2;
    }

    float most = 0;
    for (const auto a : pts)
    {
        q.reach = std::max (q.reach, a.getDistanceFromOrigin());
        q.right = std::max (q.right, a.x);
        q.left = std::max (q.left, -a.x);
        most = std::max ({ most, std::abs (a.x), std::abs (a.y) });
    }
    q.frame = std::max (3.0f, std::ceil (most - H) + 3);       // more where the shape goes past the square
    return q;
}

const PadShape& PadShapeCache::get (const PadLook& p)
{
    Key k;
    k.id = p.id;
    k.kind = p.hasSound ? (int) p.src : 100;
    if (p.hasSound) switch (p.src)
    {
        case Source::Sample:   k.sample = p.peaks != nullptr ? p.sampleId : -1; k.a = p.t0; k.b = p.t1; break;
        case Source::Lines:    k.a = p.tone; break;
        case Source::Spectral:
        case Source::Breath:   k.a = p.shimmer; break;
        case Source::Pluck:    k.a = p.bright; break;
        case Source::Klang:    k.a = p.partials; break;
    }
    if (! (k == key)) { key = k; shape = makePadShape (p); }
    return shape;
}

// ---------------------------------------------------------------- icons
static float iconWidth (Source src) { return src == Source::Breath ? 3.6f : 2.2f; }

const Path& sourceIcon (Source src)
{
    static const auto icons = []
    {
        std::array<Path, NUM_SOURCES> all;
        const char* const strokes[NUM_SOURCES] = {
            "M-7.4 -4.2V4.2M-2.6 -7.2V7.2M2.4 -8V8M7.4 -5.5V5.5",                               // Sample: a waveform in bars
            "M-8 0C-5.5 -8.5 -3 -8.5 0 0S5.5 8.5 8 0",                                        // Lines: a sine
            "M-6.2 -5.8H6.2M-9.3 0H9.3M-4.2 5.8H4.2",                                         // Spectral: rows of frequency
            "M-3.8 -6.7h.01M5 -4.6h.01M-7.9 0h.01M0 0h.01M7.7 2.4h.01M-1.7 6.7h.01",           // Breath: grains of noise
            "M-7.9 .5H-3.8L-1.9 -7.2L1.4 6L4.1 -1.7L5.8 2.9L8.9 .2",                          // Pluck: a vibration that dies away
            "M-6.7 -4.8L3.4 -7.4L7.9 -.5L3.4 7.7L-5 6.2Z",                                      // Klang: a piece of metal
        };
        for (size_t i = 0; i < all.size(); ++i) all[i] = Drawable::parseSVGPath (strokes[i]);
        return all;
    }();
    return icons[(size_t) src];
}

static PathStrokeType roundStroke (float width) { return { width, PathStrokeType::curved, PathStrokeType::rounded }; }

void drawSourceIcon (Graphics& g, Source src, P centre, Colour colour, float size)
{
    g.setColour (colour);
    g.strokePath (sourceIcon (src), roundStroke (iconWidth (src) * size * (size < 1 ? 1.2f : 1.0f)), AffineTransform::scale (size).translated (centre));
}

// ---------------------------------------------------------------- pulses
void drawPulse (Graphics& g, Source src, const PadShape& shape, P centre, Colour colour, const Pulse& p)
{
    const float loud = 0.15f + 0.85f * p.size;
    const auto ink = [&] (float alpha) { g.setColour (colour.withAlpha (jlimit (0.0f, 1.0f, alpha))); };
    if (src == Source::Sample)                                 // its four bars go out, up and down, with the level at the playhead (against the peak of its region)
    {
        const float level = std::min (1.0f, std::sqrt (p.level / shape.peak));
        Path bars;
        constexpr float share[] = { 0.65f, 1, 0.8f, 0.5f };
        for (int i = 0; i < 4; ++i)
        {
            const float x = -7.4f + (float) i * 4.93f, a = H + 4, b = a + 26 * share[i] * level * p.size;
            addLine (bars, { x, -a }, { x, -b - 0.01f });
            addLine (bars, { x, a }, { x, b + 0.01f });
        }
        ink (loud);
        g.strokePath (bars, roundStroke (2.2f), AffineTransform::translation (centre));
    }
    else if (src == Source::Lines)                             // its outline, opening
    {
        for (const float half : { 0.0f, 0.5f })
        {
            const float q = std::fmod (p.beat + half, 1.0f);
            ink (loud * (1 - q));
            g.strokePath (shape.outline, PathStrokeType (1.0f), AffineTransform::scale (1 + (3 + 22 * q * p.size) / H).translated (centre));
        }
    }
    else if (src == Source::Spectral)                          // rows that leave upwards and downwards
    {
        for (int i = 0; i < 4; ++i)
        {
            const float q = std::fmod (p.beat + (float) i / 4, 1.0f), d = H + 3 + 24 * q * p.size, w = 9.8f * (1 - 0.75f * q) + 0.5f;
            ink (loud * (1 - q));
            for (const float y : { centre.y - d, centre.y + d }) g.fillRect (Rectangle<float> (2 * w, 1).withCentre ({ centre.x, y }));
        }
    }
    else if (src == Source::Breath)                            // grains blown away, from the edge of its lobes
    {
        for (int i = 0; i < 26; ++i)
        {
            const float n = (float) i, q = std::fmod (p.beat + n * 0.75488f, 1.0f), a = n * 2.39996f + 0.5f * q, c = std::cos (a), s = std::sin (a);
            const float d = shape.edge (c, s) + 1.5f + 25 * q * p.size * (0.7f + 0.3f * std::sin (n * 7.3f)), r = (0.8f + p.size) * (1 - 0.4f * q);
            ink (loud * (1 - q));
            g.fillEllipse (Rectangle<float> (2 * r, 2 * r).withCentre ({ centre.x + c * d, centre.y + s * d }));
        }
    }
}

} // namespace clinamen
