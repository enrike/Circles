// Clinamen — top bar: title, version, ixi logo (the site link), Play / Stop, the master box (L/R meters, Vol),
// Rec WAV, Help, Panel, Full Screen and the hints. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>
#include "../ixi/look/IxiUiKit.h"

class ClinamenProcessor;

namespace clinamen
{

class VuMeter : public juce::Component, public juce::SettableTooltipClient
{
public:
    void update (float peakL, float peakR, double dtSec);   // linear peaks since the last read
    void resetMax();
    float maxDb (int ch) const { return chans[ch].max; }
    void paint (juce::Graphics&) override;
private:
    struct Ch { float disp = -90, hold = -90, max = -1000; double holdUntil = 0; };
    Ch chans[2];
    juce::String lastKey;
    float xOf (float db) const;
};

class TopBar : public juce::Component
{
public:
    explicit TopBar (ClinamenProcessor&);
    ~TopBar() override;
    void tick();                       // ~15 Hz from the editor
    void updatePlay();                 // text, style and icon, only when the play state changes
    void setPanelShown (bool on)       { ixi::ui::setPanelButton (panelBtn, on); }
    std::function<void()> onHelp, onPanel, onFullScreen;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void updatePeakButtons();
    void toggleRecording();

    ClinamenProcessor& proc;
    ixi::ui::LogoLink logo;           // the ixi logo is the link to the site (guide §3)
    VuMeter vu;
    ixi::ui::StyledButton playBtn { "Stop", ixi::ui::StyledButton::stop() };
    bool shownPlaying = true;
    ixi::ui::StyledButton peakL { {}, ixi::ui::StyledButton::normal(), 10.0f, true },
                          peakR { {}, ixi::ui::StyledButton::normal(), 10.0f, true };
    ixi::ui::TextItem volLabel { ixi::ui::sans (10.0f), ixi::ui::slate700 },
                      volValue { ixi::ui::mono (10.0f), ixi::ui::slate700, juce::Justification::centredRight };
    juce::Slider masterVol { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volAttach;
    ixi::ui::StyledButton recBtn { "Rec WAV" }, helpBtn { "Help" }, panelBtn, fullBtn;
    bool shownRecording = false;
    double lastTick = 0;
    juce::Rectangle<int> masterBox, hintsArea;
    juce::String shownL, shownR;
};

} // namespace clinamen
