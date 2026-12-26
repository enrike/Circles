// Clinamen — editor: top bar, field, panel, help, full screen, toasts, keys and files.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "PluginProcessor.h"
#include "ui/TopBar.h"
#include "ui/FieldComponent.h"
#include "ui/CardStack.h"
#include "ui/PanelCards.h"
#include "ui/HelpOverlay.h"
#include "ixi/standalone/FullScreen.h"
#include "ixi/standalone/MaximiseButton.h"
#include "ixi/ui/Toast.h"

class ClinamenEditor : public juce::AudioProcessorEditor,
                       public juce::FileDragAndDropTarget,
                       private clinamen::Model::Listener,
                       private juce::Timer
{
public:
    explicit ClinamenEditor (ClinamenProcessor&);
    ~ClinamenEditor() override;

    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override { maximise.attach (*this, processor.wrapperType); }
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool) override;

    // sessions (.json): anywhere. Audio files: over a pad, it (or its selection) gets the first one (guide §3); anywhere else, the selected pads
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override { fileDragMove (files, x, y); }
    void fileDragMove (const juce::StringArray&, int x, int y) override;
    void fileDragExit (const juce::StringArray&) override { showDrop (false, 0); }
    void filesDropped (const juce::StringArray&, int x, int y) override;

    clinamen::FieldComponent& getField() { return field; }
    ixi::Toast& getToast() { return toastView; }
    clinamen::CardPanel& getPanel() { return panel; }
    clinamen::HelpOverlay& getHelp() { return help; }
    bool isFull() const { return full; }
    void setFull (bool);                                        // only the field (guide §3, "Full screen"). Not saved anywhere

    static constexpr int MIN_W = 820, MIN_H = 560;

private:
    void timerCallback() override;
    void padsChanged() override     { syncPanel(); }
    void libraryChanged() override  { syncPanel(); }
    void sessionsChanged() override { syncPanel(); }
    void settingsChanged() override;
    void syncPanel()                { for (auto* c : panel.stack.getCards()) static_cast<clinamen::ModelCard*> (c)->sync(); }
    void addCards();
    void showHelp (bool);
    void toast (const juce::String& s, bool isError) override { toastView.show (s, isError); toastView.toFront (false); }
    void importSound (std::optional<std::vector<int>> toPads);
    void chooseImage();
    void saveSession();
    void importSession();
    /** After the dialog or a drop: opens the first one that was added, and says both things. */
    void sessionsImported (int index, const juce::String& said);
    void showDrop (bool on, int pad);
    void checkHeldKeys();

    ClinamenProcessor& proc;
    ixi::ui::IxiLookAndFeel lnf;
    clinamen::TopBar topBar;
    clinamen::FieldComponent field;
    clinamen::CardPanel panel;
    clinamen::SamplingCard* sampling = nullptr;                 // in the panel
    bool shownPlaying = false, shownPanel = false;
    ixi::ui::StyledButton exitFullBtn { "Exit Full Screen", ixi::ui::StyledButton::dark(), 12.0f };
    ixi::Toast toastView;
    clinamen::HelpOverlay help;
    bool full = false;
    int fullKey = 0;                                            // the key that entered or left it, until it is released (auto-repeat)
    ixi::MaximiseButton maximise;
    juce::TooltipWindow tooltips { this, 600 };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::File lastSessionDir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    bool focusedOnce = false, dropping = false;
    int dropPad = 0;
    bool escDown = false, spaceDown = false, cDown = false, rDown = false;     // held: one press does one thing
    int escTicks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClinamenEditor)
};
