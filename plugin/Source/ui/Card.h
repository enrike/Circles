// Clinamen — a card of the panel: its title line, that folds it, and its rows (guide §3, "Side panel measures"). The panel stacks them (CardStack.h).
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>
#include "../ixi/look/IxiUiKit.h"

namespace clinamen
{

/** A slider whose double-click may do more than going back to one value. */
struct PanelSlider : juce::Slider
{
    PanelSlider() : Slider (LinearHorizontal, NoTextBox) {}
    std::function<void()> onDefault;
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (! onDefault) Slider::mouseDoubleClick (e);
        else if (isEnabled()) onDefault();
    }
};

struct SliderRow
{
    ixi::ui::TextItem name;
    PanelSlider slider;
    ixi::ui::TextItem value { ixi::ui::mono (10.0f), ixi::ui::slate700, juce::Justification::centredRight };
};

struct SwitchRow
{
    struct Switch : ixi::ui::SegmentedToggle, juce::SettableTooltipClient { using SegmentedToggle::SegmentedToggle; };
    ixi::ui::TextItem name;
    Switch sw;
    explicit SwitchRow (juce::Colour on, const char* offText = "OFF", const char* onText = "ON") : sw (offText, onText, on) {}
};

/** Lays out the rows of a card from top to bottom. What is laid out is what the card shows. */
class CardRows
{
public:
    CardRows (int left, int top, int width) : x (left), w (width), y (top) {}

    void separator()                                           { y += 6; lines.push_back (y); y += 5; last = Kind::None; }
    juce::Rectangle<int> row (int height)                      { return next (Kind::Other, height); }
    void put (juce::Component& c, juce::Rectangle<int> r)      { c.setBounds (r); shown.push_back (&c); }
    void slider (SliderRow&, int nameWidth = 44, int valueWidth = 52);
    void toggle (SwitchRow&);
    void toggles (SwitchRow&, SwitchRow&);                     // two in one line
    /** As many buttons as that, all as wide. */
    void buttons (std::initializer_list<juce::Component*>);

    int bottom() const { return y; }
    std::vector<int> lines;
    std::vector<juce::Component*> shown;

private:
    enum class Kind { None, Slider, Switch, Other };
    juce::Rectangle<int> next (Kind, int height);
    void put (SwitchRow&, juce::Rectangle<int>);
    const int x, w;
    int y;
    Kind last = Kind::None;
};

class Card : public juce::Component, public juce::TooltipClient
{
public:
    /** name: what the saved order calls it. It must never change. */
    Card (juce::String cardName, juce::String title);

    const juce::String name;
    std::function<void()> onFold, onHeight;                    // the title line was clicked; what it shows has changed
    void setOpen (bool);
    bool isOpen() const { return open; }
    /** Places everything for that width, and tells the height. */
    int layOut (int width);

    /** Shows what the model has now. */
    virtual void sync() = 0;

    void paint (juce::Graphics&) override;
    juce::String getTooltip() override;                        // of the labels: they let the mouse through

    ixi::ui::FoldHead head;
    ixi::ui::Badge badge;

protected:
    static constexpr int PAD = 10;                             // from the border to the rows
    virtual void rows (CardRows&) = 0;
    virtual void placeHead() { placeBadge (head.getTextEnd() + 8); }
    /** At the right end of the title line, cut if it has to be. */
    void setBadge (const juce::String& text, ixi::ui::Badge::Tone, const juce::String& tip, bool onlyClosed = false);
    void placeBadge (int left);
    /** For a card whose rows depend on what is selected: they are placed again when this changes. */
    void setShape (int s) { if (s != shape) { shape = s; if (onHeight) onHeight(); } }
    int getShape() const  { return shape; }

    void add (std::initializer_list<juce::Component*> cs) { for (auto* c : cs) addChildComponent (c); }
    void init (SliderRow&, const juce::String& text, const juce::String& tip);
    void init (SwitchRow&, const juce::String& text, const juce::String& tip, std::function<void (bool)> onChange);
    bool updating = false;                                     // the controls are following the model: nobody has moved them

private:
    bool open = true;
    int shape = 0;
    std::vector<int> lines;
    juce::String badgeText;
    ixi::ui::Badge::Tone badgeTone = ixi::ui::Badge::Tone::neutral;
    bool badgeOnlyClosed = false;
};

} // namespace clinamen
