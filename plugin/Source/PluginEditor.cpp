// Clinamen — editor. SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginEditor.h"

using namespace juce;

ClinamenEditor::ClinamenEditor (ClinamenProcessor& p)
    : AudioProcessorEditor (p), topBar (p), field (p.model)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (topBar);
    addAndMakeVisible (field);
    setWantsKeyboardFocus (true);
    setResizable (true, true);
    setResizeLimits (MIN_W, MIN_H, 4000, 3000);
    // tall enough for the whole right panel to come without a scroll bar, never bigger than the screen
    int w = 1280, h = 990;
    if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        w = jmin (w, (int) d->userBounds.getWidth() - 40);
        h = jmin (h, (int) d->userBounds.getHeight() - 60);
    }
    setSize (jmax (MIN_W, w), jmax (MIN_H, h));
    startTimerHz (15);
}

ClinamenEditor::~ClinamenEditor() { setLookAndFeel (nullptr); }

void ClinamenEditor::resized()
{
    auto r = getLocalBounds();
    topBar.setBounds (r.removeFromTop (44));
    field.setBounds (r);
}

void ClinamenEditor::timerCallback()
{
    topBar.tick();
    maximise.remember (*this);
    if (! focusedOnce && isShowing())   // once: the keys work without clicking first
    {
        focusedOnce = true;
        grabKeyboardFocus();
    }
}

bool ClinamenEditor::keyPressed (const KeyPress& k)
{
    if (k != KeyPress::escapeKey) return false;
    grabKeyboardFocus();   // never unfocusAllComponents(): with no focus at all the keys would not get here (guide §10)
    return true;           // and it never stops the sound (guide §3)
}
