// Clinamen — editor: top bar and field (the panel, the help, the toasts and the keys come in stage 3).
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "PluginProcessor.h"
#include "ui/TopBar.h"
#include "ui/FieldComponent.h"
#include "ixi/standalone/MaximiseButton.h"

class ClinamenEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit ClinamenEditor (ClinamenProcessor&);
    ~ClinamenEditor() override;

    void resized() override;
    void parentHierarchyChanged() override { maximise.attach (*this, processor.wrapperType); }
    bool keyPressed (const juce::KeyPress&) override;

    static constexpr int MIN_W = 820, MIN_H = 560;

private:
    void timerCallback() override;

    ixi::ui::IxiLookAndFeel lnf;
    clinamen::TopBar topBar;
    clinamen::FieldComponent field;
    ixi::MaximiseButton maximise;
    juce::TooltipWindow tooltips { this, 600 };
    bool focusedOnce = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClinamenEditor)
};
