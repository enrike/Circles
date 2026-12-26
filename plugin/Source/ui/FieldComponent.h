// Clinamen — the field. For now only its colour and the square of the one pad there is. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>

namespace clinamen
{

class FieldComponent : public juce::Component
{
public:
    FieldComponent() { setOpaque (true); }
    void paint (juce::Graphics&) override;
};

} // namespace clinamen
