// Clinamen — the guides of the field. SPDX-License-Identifier: GPL-3.0-or-later
#include "Guides.h"
#include "../ixi/look/IxiUiKit.h"

namespace clinamen
{
using namespace juce;
using namespace ixi::ui;

double rulerStep (const EngineParams& p, float height)
{
    return height / std::max (1.0, p.pitchMax - p.pitchMin) / 10 >= 2 ? 10.0 : 50.0;
}

static String signedInt (int v) { return (v > 0 ? "+" : "") + String (v); }

static void label (Graphics& g, const String& t, float x, float y, Justification j, const Font& f)       // y: its middle
{
    g.setFont (f);
    const float left = j.testFlags (Justification::right) ? x - 200 : j.testFlags (Justification::horizontallyCentred) ? x - 100 : x;
    g.drawText (t, Rectangle<float> (left, y - 10, 200, 20), j, false);
}

/** The name of an axis, on white. */
static void pill (Graphics& g, const String& t, float cx, float cy)
{
    const auto r = Rectangle<float> (textWidth (mono (11), t) + 16, 19).withCentre ({ cx, cy });
    g.setColour (Colours::white.withAlpha (0.9f));
    g.fillRoundedRectangle (r, 3);
    g.setColour (slate300);
    g.drawRoundedRectangle (r, 3, 1);
    g.setColour (Colour (0xff475569));
    label (g, t, cx, cy, Justification::centred, mono (11));
}

void paintGuides (Graphics& g, float W, float H, const EngineParams& p, bool dark)
{
    const double lo = p.pitchMin, hi = std::max (p.pitchMax, lo + 1), span = hi - lo;
    const auto yOf = [&] (double cents) { return (float) (H - (cents / 100 - lo) / span * H); };
    const int minC = roundToInt (lo * 100), maxC = roundToInt (hi * 100);
    const auto firstOf = [minC] (int step) { return (int) std::ceil ((double) minC / step) * step; };
    const auto ink = [dark] (Colour light, float whiteAlpha) { return dark ? Colours::white.withAlpha (whiteAlpha) : light; };
    constexpr float DASHES[] = { 3, 3 };
    const auto dashed = [&] (float y) { g.drawDashedLine ({ 0, y, W, y }, DASHES, 2, 1); };
    const auto textInk = ink (muted, 0.8f);

    for (int k = firstOf (100); k <= maxC; k += 100)           // every semitone
    {
        const float y = std::round (yOf (k)) + 0.5f;
        if (y < 0 || y >= H) continue;
        g.setColour (ink (slate400.withAlpha (k == 0 ? 0.55f : 0.30f), k == 0 ? 0.5f : 0.25f));
        dashed (y);
    }
    const int tick = (int) p.centsStep;                        // the ruler: cents, half semitones, semitones
    for (int k = firstOf (tick); k <= maxC; k += tick)
    {
        const bool semi = k % 100 == 0, half = k % 50 == 0;
        const float h = semi ? 1.5f : 1.0f;
        g.setColour (semi ? ink (slate400, 0.6f) : ink (slate300, 0.35f));
        g.fillRect (0.0f, std::round (yOf (k)) - h / 2, semi ? 11.0f : half ? 7.0f : 4.0f, h);
    }

    // Scale, Harmonic: a line where the circles take their notes, stronger at the root and the octaves
    const auto gridLineAt = [&] (double st, bool strong)
    {
        const float y = std::round (yOf (st * 100));
        if (y < 0 || y >= H) return -1.0f;
        g.setColour ((dark ? Colours::white : Colour (0xff475569)).withAlpha (strong ? 0.70f : 0.38f));
        g.fillRect (0.0f, y, W, 1.0f);
        return y;
    };
    const bool onGrid = p.grid == ixi::PitchGrid::Scale || p.grid == ixi::PitchGrid::Harmonic;
    if (p.grid == ixi::PitchGrid::Scale)
        ixi::forEachScaleNote (p.scale, lo, hi, gridLineAt);
    else if (p.grid == ixi::PitchGrid::Harmonic)
    {
        float last = 1e9f;
        for (int k = 1, n = ixi::harmonicCount (lo, hi); k <= n; ++k)
        {
            const float y = gridLineAt (ixi::harmonicSemitones (lo, k), (k & (k - 1)) == 0);
            if (y < 34 || y > H - 34 || std::abs (y - H / 2) < 16 || last - y < 12) continue;
            last = y;
            g.setColour (textInk);
            label (g, "h" + String (k), W - 12, y - 7, Justification::centredRight, mono (9, true));
        }
    }

    // at least three numbers in sight, whatever the range (guide §3)
    const int step = ixi::pitchLabelStepCents (lo, hi, 16 * span / H);
    for (int k = firstOf (step); k <= maxC; k += step)
    {
        const float y = std::round (yOf (k));
        if (y < 16 || y > H - 16) continue;
        if (onGrid) { g.setColour (textInk); g.fillRect (0.0f, y - 0.75f, 14.0f, 1.5f); }
        else if (k % 100 != 0) { g.setColour (ink (slate400.withAlpha (0.3f), 0.25f)); dashed (y + 0.5f); }
        g.setColour (textInk);
        label (g, k % 100 == 0 ? signedInt (k / 100) : (k > 0 ? "+" : "") + String (k / 100.0, 1) + " st", 16, y, Justification::centredLeft, mono (10, true));
    }
    if (lo < 0 && hi > 0)
        if (const float y = std::round (yOf (0)); std::abs (y - H / 2) > 0.01f * H && y >= 22 && y <= H - 22)
            label (g, "0 st", 76, y, Justification::centredLeft, mono (9, true));
    g.setColour (ink (slate400, 0.6f));
    label (g, "st", 8, 11, Justification::centredLeft, mono (9, true));

    const auto end = [] (double v) { const int n = roundToInt (v); return signedInt (n) + " st (" + signedInt (n * 100) + " ct)"; };
    pill (g, "+ PITCH (" + end (hi) + ")", W / 2, 21.5f);
    pill (g, "- PITCH (" + end (lo) + ")", W / 2, H - 21.5f);
    pill (g, "L (-1.0)", 64 + textWidth (mono (11), "L (-1.0)") / 2 + 8, H / 2);
    pill (g, "R (+1.0)", W - 12 - textWidth (mono (11), "R (+1.0)") / 2 - 8, H / 2);
    const double mid = std::round ((lo + span / 2) * 100) / 100;
    g.setColour (ink (slate400, 0.6f));
    label (g, (mid > 0 ? "+" : "") + (juce::exactlyEqual (mid, std::round (mid)) ? String ((int) mid) : String (mid)) + " st", W / 2 + 10, H / 2 + 11, Justification::centredLeft, mono (10));
}

} // namespace clinamen
