// Clinamen — editor. SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginEditor.h"
#include "ui/HeldKeys.h"

using namespace juce;
using clinamen::isKeyReallyDown;

#if JUCE_LINUX || JUCE_BSD
static constexpr int ESC_KEY = 0xff1b, F11_KEY = 0xffc8;       // their X keysyms (HeldKeys.h)
#else
static const int ESC_KEY = KeyPress::escapeKey, F11_KEY = KeyPress::F11Key;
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
    exitFullBtn.setTooltip ("Back to the top bar and the panel (Esc, V or F11)");
    exitFullBtn.onClick = [this] { setFull (false); };
    addChildComponent (exitFullBtn);
    addChildComponent (toastView);
    addChildComponent (help);
    topBar.onHelp = [this] { showHelp (! help.isVisible()); };
    topBar.onPanel = [&m = p.model] { m.setPanelShown (! m.panelShown); };
    topBar.onFullScreen = [this] { setFull (true); };
    toastView.relayout = [this] { toastView.placeIn (field.getBounds()); };
    field.circlesFirst = [this] { return cDown; };
    field.onImportSound = [this] (std::vector<int> pads) { importSound (std::move (pads)); };
    proc.model.addListener (this);
    setWantsKeyboardFocus (true);
    setResizable (true, true);
    setResizeLimits (MIN_W, MIN_H, 4000, 3000);
    // tall enough for nearly all of the panel, never bigger than the screen
    int w = 1280, h = 990;
    if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        w = jmin (w, (int) d->userBounds.getWidth() - 40);
        h = jmin (h, (int) d->userBounds.getHeight() - 60);
        if (! p.editorSize.isOrigin())                 // as it was left
        {
            w = jmin (p.editorSize.x, (int) d->userBounds.getWidth());
            h = jmin (p.editorSize.y, (int) d->userBounds.getHeight());
        }
    }
    setSize (jmax (MIN_W, w), jmax (MIN_H, h));
    settingsChanged();
    keepFocus (*this);
    ixi::ui::wheelOnlyScrolls (*this);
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
    auto recorder = std::make_unique<clinamen::SamplingCard> (model);
    sampling = recorder.get();
    panel.stack.addCard (std::move (recorder));
    auto sessions = std::make_unique<clinamen::SessionsCard> (model);
    sessions->onSave = [this] { saveSession(); };
    sessions->onImport = [this] { importSession(); };
    panel.stack.addCard (std::move (sessions));
    auto settings = std::make_unique<clinamen::SettingsCard> (model);
    settings->onLoadImage = [this] { chooseImage(); };
    panel.stack.addCard (std::move (settings));
    panel.stack.onFold = [&model] (clinamen::Card& c) { model.setCardOpen (c.name, ! c.isOpen()); };
    panel.stack.onOrder = [this, &model] { model.cardOrder = panel.stack.getOrder(); };
}

void ClinamenEditor::settingsChanged()
{
    const auto& model = proc.model;
    panel.stack.setOrder (model.cardOrder);
    for (auto* c : panel.stack.getCards()) c->setOpen (model.isCardOpen (c->name));
    syncPanel();
    if (shownPanel != model.panelShown)
    {
        shownPanel = model.panelShown;
        topBar.setPanelShown (shownPanel);
        panel.setVisible (shownPanel && ! full);
        resized();
    }
}

void ClinamenEditor::showHelp (bool on)
{
    field.cancelDrag();
    panel.stack.cancelDrag();
    help.setVisible (on);
    if (on) help.toFront (false);
    else grabKeyboardFocus();
}

void ClinamenEditor::setFull (bool on)
{
    if (full == on) return;
    field.cancelDrag();
    panel.stack.cancelDrag();
    full = on;
    topBar.setVisible (! full);
    panel.setVisible (shownPanel && ! full);
    exitFullBtn.setVisible (false);
    ixi::setWindowFullScreen (*this, proc.wrapperType, full);   // the real one; in a plugin the window is the host's
    if (proc.wrapperType == AudioProcessor::wrapperType_Standalone)
        if (auto* window = findParentComponentOfClass<DocumentWindow>())
        {
            for (auto* c : window->getChildren())               // the title bar's Options button
                if (auto* options = dynamic_cast<TextButton*> (c)) options->setVisible (! full);
            window->resized();                                  // with or without the title bar, also when the size is the same
        }
    resized();
    grabKeyboardFocus();
    if (full) toast (String::fromUTF8 ("Full screen \xc2\xb7 Esc or V: back"), false);
}

ClinamenEditor::~ClinamenEditor()
{
    proc.model.removeListener (this);
    setLookAndFeel (nullptr);
}

void ClinamenEditor::resized()
{
    auto r = getLocalBounds();
    if (! full) topBar.setBounds (r.removeFromTop (44));
    if (panel.isVisible()) panel.setBounds (r.removeFromRight (jlimit (300, 350, getWidth() / 4)));
    field.setBounds (r);
    help.setBounds (getLocalBounds());
    exitFullBtn.setBounds (getWidth() - 132 - 12, 12, 132, 26);
    if (toastView.isVisible()) toastView.placeIn (field.getBounds());
}

void ClinamenEditor::timerCallback()
{
    topBar.tick();
    sampling->tick();
    maximise.remember (*this);
    if (! full && Desktop::getInstance().getKioskModeComponent() == nullptr)
        if (const auto* window = findParentComponentOfClass<DocumentWindow>(); proc.wrapperType != AudioProcessor::wrapperType_Standalone || (window != nullptr && ! window->isFullScreen()))
            proc.editorSize = { getWidth(), getHeight() };
    if (shownPlaying != proc.model.isPlaying()) { shownPlaying = ! shownPlaying; syncPanel(); }
    // full screen: the way out shows while the pointer is near the top and nothing is being dragged
    const auto mouse = getMouseXYRelative();
    const bool nearTop = full && ! help.isVisible() && ! field.isDragging() && getLocalBounds().contains (mouse) && mouse.y < 60;
    if (exitFullBtn.isVisible() != nearTop) { exitFullBtn.setVisible (nearTop); if (nearTop) exitFullBtn.toFront (false); }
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
    if (rDown && ! isKeyReallyDown ('r')) rDown = false;
    if (fullKey != 0 && ! isKeyReallyDown (fullKey)) fullKey = 0;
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
        if (help.isVisible()) { showHelp (false); return true; }
        const bool inMenu = dynamic_cast<ComboBox*> (getCurrentlyFocusedComponent()) != nullptr;
        grabKeyboardFocus();   // never unfocusAllComponents(): with no focus at all the keys would not get here (guide §10)
        if (inMenu) return true;
        if (full) { setFull (false); return true; }
        model.select ([] (const clinamen::PadItem&) { return false; });
        return true;
    }
    if (mods.isCommandDown() || mods.isCtrlDown() || mods.isAltDown()) return false;
    const auto ch = CharacterFunctions::toLowerCase (k.getTextCharacter());
    if (ch == 'h' || ch == '?') { showHelp (! help.isVisible()); return true; }
    if (help.isVisible()) return false;             // the field is behind it
    if (ch == 'v' || k.isKeyCode (KeyPress::F11Key))
    {
        const int key = ch == 'v' ? 'v' : F11_KEY;
        if (fullKey != key) { fullKey = key; setFull (! full); }
        return true;
    }
    if (k.isKeyCode (KeyPress::spaceKey))           // bounce / wrap, the original's key; not Play (docs/DECISIONS.md)
    {
        if (! spaceDown) model.setBounce (! model.isBouncing());
        spaceDown = true;
        return true;
    }
    if (k.isKeyCode (KeyPress::deleteKey) || k.isKeyCode (KeyPress::backspaceKey)) { model.removePads (model.selectedIds()); return true; }
    switch (ch)
    {
        case 'c': cDown = true; return true;
        case 'f': model.setFreeze (! model.isFrozen()); return true;
        case 'r': if (! rDown) model.toggleSampling(); rDown = true; return true;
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

void ClinamenEditor::chooseImage()
{
    chooser = std::make_unique<FileChooser> ("Load Image", File::getSpecialLocation (File::userPicturesDirectory), ixi::BackImage::kPatterns);
    SafePointer<ClinamenEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe] (const FileChooser& fc)
    {
        if (safe != nullptr && fc.getResult() != File()) safe->proc.model.loadImage (fc.getResult());
    });
}

void ClinamenEditor::saveSession()
{
    SafePointer<ClinamenEditor> safe (this);
    proc.model.store.saveWithDialog (chooser, lastSessionDir, proc.model.sessionSound(), [safe] (const String& said)
    {
        if (safe == nullptr) return;
        auto& model = safe->proc.model;
        model.notifySessions();
        model.notifyToast (said, model.store.messageIsError);
    });
}

void ClinamenEditor::importSession()
{
    SafePointer<ClinamenEditor> safe (this);
    proc.model.store.importWithDialog (chooser, lastSessionDir, [safe] (int index, const String& said) { if (safe != nullptr) safe->sessionsImported (index, said); });
}

void ClinamenEditor::sessionsImported (int index, const String& said)
{
    auto& model = proc.model;
    String text = said;
    bool isError = model.store.messageIsError;                  // of the import; opening sets it again
    if (index >= 0)
    {
        text = model.selectSession (index) + " " + said;
        isError = isError || model.store.messageIsError;
    }
    model.notifySessions();
    model.notifyToast (text, isError);
}

static bool isSession (const String& f) { return File (f).hasFileExtension ("json"); }
static bool isImage (const String& f)   { return clinamen::Model::isImageFile (File (f)); }
static bool isAudio (const String& f)   { return clinamen::Model::isAudioFile (File (f)); }

bool ClinamenEditor::isInterestedInFileDrag (const StringArray& files)
{
    return std::any_of (files.begin(), files.end(), [] (const String& f) { return isAudio (f) || isSession (f) || isImage (f); });
}

void ClinamenEditor::showDrop (bool on, int pad)
{
    if (on == dropping && pad == dropPad) return;
    dropping = on;
    dropPad = pad;
    field.setFileDropPad (pad);
    repaint();
}

void ClinamenEditor::fileDragMove (const StringArray& names, int x, int y)
{
    // a session changes all the pads, and an image is always the background: none of them is ringed
    const bool toPad = std::none_of (names.begin(), names.end(), isSession) && std::any_of (names.begin(), names.end(), isAudio);
    showDrop (true, toPad ? field.padAt (field.getLocalPoint (this, Point<int> (x, y)).toFloat()) : 0);
}

void ClinamenEditor::filesDropped (const StringArray& names, int x, int y)
{
    const int pad = field.padAt (field.getLocalPoint (this, Point<int> (x, y)).toFloat());
    showDrop (false, 0);
    Array<File> files, sessions;
    for (auto& f : names) if (! isImage (f)) (isSession (f) ? sessions : files).add (File (f));
    if (! sessions.isEmpty())
    {
        int index = -1;
        const auto said = proc.model.store.importFiles (sessions, index);
        sessionsImported (index, said);
    }
    if (pad != 0 && sessions.isEmpty()) proc.model.importAudioFiles (files, proc.model.soundTargets (pad));
    else          proc.model.importAudioFiles (files);
    // after a session that came with it, that brings its own or none
    if (const auto* image = std::find_if (names.begin(), names.end(), isImage); image != names.end()) proc.model.loadImage (File (*image));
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
    g.drawText ("Drop audio files, Clinamen sessions or a background image", field.getBounds(), Justification::centred, false);
}
