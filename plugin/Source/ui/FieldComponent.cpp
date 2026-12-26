// Clinamen — the field. SPDX-License-Identifier: GPL-3.0-or-later
#include "FieldComponent.h"
#include "../ixi/look/IxiUiKit.h"

namespace clinamen
{
using namespace juce;

void FieldComponent::paint (Graphics& g)
{
    g.fillAll (Colours::white);                       // the web's default background
    const Colour colour (0xff2167e8);                // the web's first pad
    const auto box = getLocalBounds().toFloat().withSizeKeepingCentre (24.0f, 24.0f);
    g.setColour (Colours::white);
    g.fillRect (box);
    g.setColour (colour.withAlpha (0.65f));
    g.fillRect (box);
    g.setColour (colour);
    g.drawRect (box, 1.0f);
    g.setColour (ixi::ui::muted);
    g.setFont (ixi::ui::sans (12.0f));
    g.drawText (ixi::ui::u8 ("First build of the JUCE version \xc2\xb7 one pad with a fixed sound, nothing moves yet"),
                getLocalBounds().withTop (getHeight() / 2 + 24).withHeight (20), Justification::centred);
}

} // namespace clinamen
