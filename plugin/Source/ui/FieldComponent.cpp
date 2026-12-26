// Clinamen — the field. SPDX-License-Identifier: GPL-3.0-or-later
#include "FieldComponent.h"
#include "../ixi/look/IxiUiKit.h"

namespace clinamen
{
using namespace juce;

static Colour padColour (size_t slot)            // the web's COLORS
{
    static constexpr uint32 colours[] = { 0xff2167e8, 0xff00b984, 0xffff991c, 0xff8a48e4, 0xfff02b62, 0xff00b7d4, 0xff8bc900, 0xffe8309a };
    return Colour (colours[slot % 8]);
}

FieldComponent::FieldComponent (Model& m) : model (m)
{
    setOpaque (true);
    startTimerHz (15);                              // as in every app (guide §3)
}

void FieldComponent::resized()
{
    if (getHeight() > 0) model.aspect = (double) getWidth() / getHeight();
}

Rectangle<float> FieldComponent::boundsOf (const Circle& c) const
{
    const float size = jmax (14.0f, c.d * (float) getHeight() / (float) UNITS_H);
    return Rectangle<float> (size, size).withCentre ({ c.x * (float) getWidth(), c.y * (float) getHeight() });
}

void FieldComponent::timerCallback()
{
    for (size_t k = 0; k < circles.size(); ++k)
    {
        const auto& s = model.status.pads[k];
        const Circle now { s.active, s.x, s.y, s.d, s.level };
        auto& c = circles[k];
        if (now == c) continue;
        if (c.active) repaint (boundsOf (c).expanded (2.0f).getSmallestIntegerContainer());
        c = now;
        if (c.active) repaint (boundsOf (c).expanded (2.0f).getSmallestIntegerContainer());
    }
}

void FieldComponent::paint (Graphics& g)
{
    g.fillAll (Colours::white);                       // the web's default background
    for (size_t k = 0; k < circles.size(); ++k)
    {
        const auto& c = circles[k];
        if (! c.active) continue;
        const auto r = boundsOf (c);
        g.setColour (padColour (k).withAlpha (0.18f + 0.32f * jmin (1.0f, c.level)));
        g.fillEllipse (r);
        g.setColour (padColour (k));
        g.drawEllipse (r.withSizeKeepingCentre (14.0f, 14.0f), 1.5f);
    }
    g.setColour (ixi::ui::muted);
    g.setFont (ixi::ui::sans (12.0f));
    g.drawText (ixi::ui::u8 ("Trial version \xc2\xb7 the engine with its eight first pads: the closer two circles, the louder. Nothing can be moved yet"),
                getLocalBounds().removeFromBottom (32), Justification::centred);
}

} // namespace clinamen
