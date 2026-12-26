// Clinamen — the cards of the panel: PAD, SOUND SOURCE, PAD CONTROL, MOTION, PLATE, SAMPLING, SESSIONS, SETTINGS.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Card.h"
#include "../Model.h"
#include "../ixi/session/SessionRow.h"
#include "../ixi/ui/RegionEditor.h"

namespace clinamen
{

using PanelButton = ixi::ui::StyledButton;

/** A card that acts on the selected pads, or on all of them with none selected: its badge says it. */
class ModelCard : public Card
{
public:
    ModelCard (Model& m, juce::String cardName, juce::String title) : Card (std::move (cardName), std::move (title)), model (m) {}
protected:
    void syncPadsBadge (const juce::String& tip);
    /** Every pad of the card has it, none, or some (neither side is lit). */
    void syncSwitch (SwitchRow&, bool PadItem::* value);
    void initPads (SwitchRow&, const juce::String& text, const juce::String& tip, bool PadItem::* value);
    /** A slider of a host parameter. */
    void initParam (SliderRow&, const char* id, const juce::String& text, const juce::String& tip, std::function<juce::String (double)> format);
    void syncParams();
    Model& model;
private:
    struct Bound { SliderRow* row; const char* id; std::function<juce::String (double)> format; };
    std::vector<Bound> bound;
};

class PadCard : public ModelCard
{
public:
    explicit PadCard (Model&);
    void sync() override;

    SliderRow volume;
    SwitchRow mute { juce::Colour (0xff475569) }, lock { ixi::ui::rose }, solo { ixi::ui::blue };
    std::array<ixi::ui::Badge, 4> tags;                        // looping, reverse, muted or solo, locked: of one pad

private:
    void rows (CardRows&) override;
    void placeHead() override;
    struct Title : juce::Component                             // the colours of the selected pads and PAD #3
    {
        Title() { setInterceptsMouseClicks (false, false); getProperties().set ("head", true); }
        void paint (juce::Graphics&) override;
        void set (const juce::String&, std::vector<juce::Colour>);
        int idealWidth() const;
        juce::String text;
        std::vector<juce::Colour> colours;
    } title;
};

/** One of the six sources, each with its icon. */
class SourceButtons : public juce::Component, public juce::TooltipClient
{
public:
    SourceButtons() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<void (Source)> onChoose;
    void set (int source);                                     // -1: none
    juce::Rectangle<int> cell (int i) const;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
private:
    int at (juce::Point<int>) const;
    int chosen = -2;
};

class SourceCard : public ModelCard
{
public:
    explicit SourceCard (Model&);
    void sync() override;
    std::function<void()> onLoad;

    SourceButtons sources;
    juce::ComboBox sampleBox, bandsBox;
    PanelButton loadBtn { "Load Sample(s)", PanelButton::dark(), 11.0f };
    ixi::ui::ConfirmButton deleteBtn { "delete", PanelButton::danger(), 10.0f }, deleteAllBtn { "delete all", PanelButton::danger(), 10.0f };
    ixi::ui::RegionSection region;
    SwitchRow reverse { juce::Colour (0xff7c3aed) }, crossfade { ixi::ui::slate800 }, syncRow { ixi::ui::blue };
    SliderRow& control (const juce::String& text, Source);     // for the tests

private:
    /** A slider of a source: what it changes, and how it is read. */
    struct Control
    {
        const char* name;
        std::vector<Source> usedBy;
        double Synth::* value;
        double min, max, step;
        const char* tip;
        juce::String (*format) (double);
        bool tempo = false;                                    // blows: the slider runs over 0 (once), then 20..720 BPM
    };
    static const std::vector<Control>& controls();
    void rows (CardRows&) override;
    void syncSamples (const PadItem* shown);
    std::vector<std::unique_ptr<SliderRow>> sliders;           // as controls()
    ixi::ui::TextItem sampleName, bandsName;
    std::vector<std::pair<int, juce::String>> listed;          // what the menu of samples has
};

class ControlCard : public ModelCard
{
public:
    explicit ControlCard (Model&);
    void sync() override;
    std::function<void()> onClone;

    PanelButton newBtn { "New Pad", PanelButton::dark(), 11.0f }, cloneBtn { "Clone", PanelButton::normal(), 11.0f },
                placesBtn { "Reset Positions", PanelButton::normal(), 11.0f };
    ixi::ui::ConfirmButton killBtn { "Kill", PanelButton::danger(), 11.0f };
    PanelButton padsBtn { "Pads", PanelButton::normal(), 11.0f }, circlesBtn { "Circles", PanelButton::normal(), 11.0f },
                bothBtn { "Both", PanelButton::normal(), 11.0f }, vectorsBtn { "Vectors", PanelButton::normal(), 11.0f };
private:
    void rows (CardRows&) override;
    ixi::ui::TextItem scrambleName;
};

class MotionCard : public ModelCard
{
public:
    explicit MotionCard (Model&);
    void sync() override;
    SliderRow speed, reach;
    SwitchRow edges { ixi::ui::green, "Wrap", "Bounce" }, freeze { ixi::ui::blue };
private:
    void rows (CardRows&) override;
};

class PlateCard : public ModelCard
{
public:
    explicit PlateCard (Model&);
    void sync() override;
    SliderRow amount, size, ring, damp;
    SwitchRow sand { ixi::ui::slate800 };
private:
    void rows (CardRows&) override;
};

/** The level of what SAMPLING would record, as it would be recorded. */
class RecMeter : public juce::Component, public juce::SettableTooltipClient
{
public:
    RecMeter() { getProperties().set ("head", true); }
    void update (float peakL, float peakR, bool stereo, float startAtDb, double seconds);      // linear peaks since the last time
    void paint (juce::Graphics&) override;
private:
    float xOf (float db) const;
    struct Side { float now = -90, hold = -90; double holdUntil = 0; } sides[2];
    bool stereo = true;
    float startAt = REC_START_OFF;
    juce::String shown;
};

class SamplingCard : public ModelCard
{
public:
    explicit SamplingCard (Model&);
    void sync() override;
    void tick();                                               // the level and the time, from the editor's timer

    juce::ComboBox sourceBox;
    SliderRow gain, startAt;
    SwitchRow into { ixi::ui::blue };
    ixi::ui::Badge intoTag;
    PanelButton button { {}, PanelButton::danger(), 12.0f };
    RecMeter meter;

private:
    void rows (CardRows&) override;
    void placeHead() override;
    ixi::ui::TextItem sourceName;
    int shownState = -1;
    double lastTick = 0;
};

class SessionsCard : public ModelCard
{
public:
    explicit SessionsCard (Model&);
    void sync() override;
    std::function<void()> onSave, onImport;                    // their dialogs are the editor's

    ixi::SessionRow row { "Clinamen" };

private:
    void rows (CardRows&) override;
    juce::StringArray listed;                                  // what the menu shows: it is not filled again while it is open
    int chosen = -2;
};

class SettingsCard : public ModelCard
{
public:
    explicit SettingsCard (Model&);
    void sync() override;
    std::function<void()> onLoadImage;                         // its dialog is the editor's

    struct RangeSlider : juce::Slider
    {
        RangeSlider() : Slider (TwoValueHorizontal, NoTextBox) {}
        std::function<void()> onDefault;
        void mouseDoubleClick (const juce::MouseEvent&) override { if (onDefault) onDefault(); }
    } range;
    juce::ComboBox gridBox, scaleBox;
    PanelButton backgroundBtn { {}, PanelButton::normal(), 10.0f }, guidesBtn { "Hide Guides (G)", PanelButton::normal(), 11.0f };
    PanelButton imageBtn { "Load Image", PanelButton::normal(), 11.0f }, imageDelete { ixi::ui::u8 (IXI_TIMES), PanelButton::danger(), 12.0f };
    SliderRow amount;                                          // these two, only with an image
    SwitchRow fit { ixi::ui::slate700, "Stretch", "Crop" };
    SwitchRow animation { ixi::ui::slate800 }, outline { ixi::ui::slate800 };
    ixi::ui::ConfirmButton resetBtn { "reset to default", PanelButton::danger(), 10.0f };

private:
    void rows (CardRows&) override;
    void chooseBackground();
    void setRange (double lo, double hi);
    void nameImage();
    ixi::ui::TextItem rangeName, rangeValue { ixi::ui::mono (10.0f), ixi::ui::slate700, juce::Justification::centredRight },
                      ends[3] { { ixi::ui::mono (9.0f), ixi::ui::muted }, { ixi::ui::mono (9.0f), ixi::ui::muted, juce::Justification::centred },
                                { ixi::ui::mono (9.0f), ixi::ui::muted, juce::Justification::centredRight } },
                      gridName, backgroundName, imageName;
};

} // namespace clinamen
