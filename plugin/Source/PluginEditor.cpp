// Clinamen — editor. SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginEditor.h"
#include "ui/HeldKeys.h"

using namespace juce;
using clinamen::isKeyReallyDown;

#if JUCE_LINUX || JUCE_BSD
static constexpr int ESC_KEY = 0xff1b;              // its X keysym (HeldKeys.h)
#else
static const int ESC_KEY = KeyPress::escapeKey;
#endif

/** Only the menus take the keyboard when they are clicked. A click on a label or a button goes up to the container, and JUCE would give the focus to its first menu:
    then the keys stop doing what they do in the field (guide §10). */
static void keepFocus (Component& parent)
{
    for (auto* c : parent.getChildren())
    {
        if (dynamic_cast<ComboBox*> (c) != nullptr) continue;
        c->setMouseClickGrabsKeyboardFocus (false);
        c->setWantsKeyboardFocus (false);
        keepFocus (*c);
    }
}

ClinamenEditor::ClinamenEditor (ClinamenProcessor& p)
    : AudioProcessorEditor (p), proc (p), topBar (p), field (p.model)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (topBar);
    addAndMakeVisible (field);
    addCards();
    addChildComponent (panel);
    addChildComponent (toastView);
    toastView.relayout = [this] { toastView.placeIn (field.getBounds()); };
    field.circlesFirst = [this] { return cDown; };
    field.onImportSound = [this] (std::vector<int> pads) { importSound (std::move (pads)); };
    proc.model.addListener (this);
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
    settingsChanged();
    keepFocus (*this);
    startTimerHz (15);
}

void ClinamenEditor::addCards()
{
    auto& model = proc.model;
    auto source = std::make_unique<clinamen::SourceCard> (model);
    source->onLoad = [this] { importSound ({}); };
    auto control = std::make_unique<clinamen::ControlCard> (model);
    control->onClone = [this, &model] { model.clonePads (model.selectedIds(), field.cloneStep()); };
    panel.stack.addCard (std::make_unique<clinamen::PadCard> (model));
    panel.stack.addCard (std::move (source));
    panel.stack.addCard (std::move (control));
    panel.stack.addCard (std::make_unique<clinamen::MotionCard> (model));
    panel.stack.addCard (std::make_unique<clinamen::PlateCard> (model));
    panel.stack.addCard (std::make_unique<clinamen::SettingsCard> (model));
    panel.stack.onFold = [&model] (clinamen::Card& c) { model.setCardOpen (c.name, ! c.isOpen()); };
    panel.stack.onOrder = [this, &model] { model.cardOrder = panel.stack.getOrder(); };
}

void ClinamenEditor::settingsChanged()
{
    const auto& model = proc.model;
    panel.stack.setOrder (model.cardOrder);
    for (auto* c : panel.stack.getCards()) c->setOpen (model.isCardOpen (c->name));
    syncPanel();
    if (panel.isVisible() != model.panelShown)
    {
        panel.setVisible (model.panelShown);
        resized();
    }
}

ClinamenEditor::~ClinamenEditor()
{
    proc.model.removeListener (this);
    setLookAndFeel (nullptr);
}

void ClinamenEditor::resized()
{
    auto r = getLocalBounds();
    topBar.setBounds (r.removeFromTop (44));
    if (panel.isVisible()) panel.setBounds (r.removeFromRight (jlimit (300, 350, getWidth() / 4)));
    field.setBounds (r);
    if (toastView.isVisible()) toastView.placeIn (field.getBounds());
}

void ClinamenEditor::timerCallback()
{
    topBar.tick();
    maximise.remember (*this);
    checkHeldKeys();
    // an Esc that something else took (it closed a menu): its auto-repeat must not come here as a new press
    if (escDown || ! isKeyReallyDown (ESC_KEY)) escTicks = 0;
    else if (++escTicks >= 2) escDown = true;
    if (! focusedOnce && isShowing())   // once: the keys work without clicking first
    {
        focusedOnce = true;
        grabKeyboardFocus();
    }
}

// ---------------------------------------------------------------- keys
void ClinamenEditor::checkHeldKeys()
{
    if (escDown && ! isKeyReallyDown (ESC_KEY)) escDown = false;
    if (spaceDown && ! isKeyReallyDown (' ')) spaceDown = false;
    if (cDown && ! isKeyReallyDown ('c')) cDown = false;
}

bool ClinamenEditor::keyStateChanged (bool)
{
    checkHeldKeys();
    return false;
}

bool ClinamenEditor::keyPressed (const KeyPress& k)
{
    auto& model = proc.model;
    const auto mods = k.getModifiers();
    if (k == KeyPress::escapeKey)
    {
        // guide §3, "Esc never stops the sound": each press does one thing, the first that applies
        if (escDown) return true;                   // held down: it does not go on to the next one
        escDown = true;
        if (field.cancelDrag() || panel.stack.cancelDrag()) return true;
        if (Desktop::getInstance().getMainMouseSource().isDragging()) return true;      // a control in use: without the selection it would act on every pad
        const bool inMenu = dynamic_cast<ComboBox*> (getCurrentlyFocusedComponent()) != nullptr;
        grabKeyboardFocus();   // never unfocusAllComponents(): with no focus at all the keys would not get here (guide §10)
        if (inMenu) return true;
        model.select ([] (const clinamen::PadItem&) { return false; });
        return true;
    }
    if (mods.isCommandDown() || mods.isCtrlDown() || mods.isAltDown()) return false;
    if (k.isKeyCode (KeyPress::spaceKey))           // bounce / wrap, the original's key; not Play (docs/DECISIONS.md)
    {
        if (! spaceDown) model.setBounce (! model.isBouncing());
        spaceDown = true;
        return true;
    }
    if (k.isKeyCode (KeyPress::deleteKey) || k.isKeyCode (KeyPress::backspaceKey)) { model.removePads (model.selectedIds()); return true; }
    switch (CharacterFunctions::toLowerCase (k.getTextCharacter()))
    {
        case 'c': cDown = true; return true;
        case 'f': model.setFreeze (! model.isFrozen()); return true;
        case 'g': model.setGuides (! model.guides); return true;
        default: return false;
    }
}

// ---------------------------------------------------------------- files
void ClinamenEditor::importSound (std::optional<std::vector<int>> toPads)
{
    chooser = std::make_unique<FileChooser> ("Load Sample(s)", File::getSpecialLocation (File::userMusicDirectory),
                                             // both cases: zenity / kdialog (Linux) match the patterns case-sensitively
                                             "*.wav;*.mp3;*.ogg;*.flac;*.aiff;*.aif;*.m4a;*.aac;"
                                             "*.WAV;*.MP3;*.OGG;*.FLAC;*.AIFF;*.AIF;*.M4A;*.AAC");
    SafePointer<ClinamenEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::canSelectMultipleItems,
                          [safe, toPads] (const FileChooser& fc)
                          {
                              if (safe != nullptr && ! fc.getResults().isEmpty()) safe->proc.model.importAudioFiles (fc.getResults(), toPads);
                          });
}

bool ClinamenEditor::isInterestedInFileDrag (const StringArray& files)
{
    return std::any_of (files.begin(), files.end(), [] (const String& f) { return clinamen::Model::isAudioFile (File (f)); });
}

void ClinamenEditor::showDrop (bool on, int pad)
{
    if (on == dropping && pad == dropPad) return;
    dropping = on;
    dropPad = pad;
    field.setFileDropPad (pad);
    repaint();
}

void ClinamenEditor::fileDragMove (const StringArray&, int x, int y)
{
    showDrop (true, field.padAt (field.getLocalPoint (this, Point<int> (x, y)).toFloat()));
}

void ClinamenEditor::filesDropped (const StringArray& names, int x, int y)
{
    const int pad = field.padAt (field.getLocalPoint (this, Point<int> (x, y)).toFloat());
    showDrop (false, 0);
    Array<File> files;
    for (auto& f : names) files.add (File (f));
    if (pad != 0) proc.model.importAudioFiles (files, proc.model.soundTargets (pad));
    else          proc.model.importAudioFiles (files);
}

void ClinamenEditor::paintOverChildren (Graphics& g)
{
    if (! dropping) return;
    using namespace ixi::ui;
    const auto& model = proc.model;
    if (const auto* p = model.getPad (dropPad))     // the label at the top of the field; the pads are ringed there
    {
        const auto targets = model.soundTargets (dropPad);
        const String sound = model.soundName (*p);
        const String text = targets.size() > 1 ? "Drop here: the " + String (targets.size()) + " selected pads get this sound"
                                               : "Drop here: pad " + String (model.padNumber (dropPad)) + (sound.isNotEmpty() ? " (" + sound + ")" : String()) + " gets this sound";
        const auto r = Rectangle<float> (textWidth (sans (12), text) + 28, 28).withCentre ({ (float) field.getBounds().getCentreX(), (float) field.getY() + 60 });
        g.setColour (slate900.withAlpha (0.9f));
        g.fillRoundedRectangle (r, 6);
        g.setColour (Colours::white);
        g.setFont (sans (12));
        g.drawText (text, r, Justification::centred, false);
        return;
    }
    g.setColour (slate900.withAlpha (0.55f));
    g.fillRect (field.getBounds());
    g.setColour (Colours::white);
    g.setFont (sans (18));
    g.drawText ("Drop audio files", field.getBounds(), Justification::centred, false);
}
