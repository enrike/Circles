// Clinamen — tests of the model and of the field. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>

using Check = std::function<void (bool, const juce::String&)>;

/** shots: a folder for a sheet with all the shapes of the pads, or none. */
void fieldTests (const Check&, const juce::File& shots);
/** To be asked until it says yes: the files that they load come from another thread. */
bool fieldTestsDone (const Check&);

/** The settings, the cards of the panel (panel_tests.cpp). */
void panelTests (const Check&, const juce::File& shots);
