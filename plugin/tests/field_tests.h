// Clinamen — tests of the model and of the field. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>

using Check = std::function<void (bool, const juce::String&)>;

/** shots: a folder for a sheet with all the shapes of the pads, or none. */
void fieldTests (const Check&, const juce::File& shots);
/** To be asked until it says yes: the files that they load come from another thread. */
bool fieldTestsDone (const Check&);

/** Sessions, presets and the plugin's state (session_tests.cpp). shots: also a folder for sessions that the web has to open (web/make-sessions.js). */
void sessionTests (const Check&, const juce::File& shots);
bool sessionTestsDone (const Check&);

/** The background image, SAMPLING and Rec WAV (media_tests.cpp). To be asked until it says yes. */
void mediaTests (const juce::File& shots);
bool mediaTestsDone (const Check&);

/** The settings, the cards of the panel (panel_tests.cpp). */
void panelTests (const Check&, const juce::File& shots);
