// Clinamen — the field. Provisional (its real drawing and the mouse come in stage 3): the circles where the engine has them.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../Model.h"

namespace clinamen
{

class FieldComponent : public juce::Component,
                       private juce::Timer
{
public:
    explicit FieldComponent (Model&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Circle
    {
        bool active = false;
        float x = 0, y = 0, d = 0, level = 0;
        bool operator== (const Circle& o) const
        {
            return active == o.active && juce::exactlyEqual (x, o.x) && juce::exactlyEqual (y, o.y) && juce::exactlyEqual (d, o.d) && juce::exactlyEqual (level, o.level);
        }
    };
    void timerCallback() override;               // repaints only what has changed
    juce::Rectangle<float> boundsOf (const Circle&) const;

    Model& model;
    std::array<Circle, MAX_PADS> circles;
};

} // namespace clinamen
