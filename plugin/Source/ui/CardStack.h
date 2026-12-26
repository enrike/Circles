// Clinamen — the panel: its cards, one under the other, in the order that the user likes (docs/DECISIONS.md, "Cards that can be moved").
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Card.h"

namespace clinamen
{

/** Every card is dragged by the small bar at its top. A blue line shows where it would fall, the panel scrolls at its ends, and Esc cancels. */
class CardStack : public juce::Component, private juce::Timer
{
public:
    CardStack() { setMouseClickGrabsKeyboardFocus (false); }
    void addCard (std::unique_ptr<Card>);                      // in the order of the app
    std::vector<Card*> getCards() const;                       // as they are shown
    /** What the app has remembered. A card that it does not know goes after the one it follows in the app; a name that no longer exists is left out. */
    void setOrder (const juce::StringArray& saved);
    /** Empty when it is the one of the app: who never moved a card gets the order of a later version. */
    juce::StringArray getOrder() const;
    std::function<void()> onOrder, onHeight;
    std::function<void (Card&)> onFold;

    bool cancelDrag();                                         // false: there was none
    void layOut (int width);                                   // also its own height

    // for the tests
    juce::Component& getGrip (int card) { return *grips[(size_t) card]; }        // as they were added
    std::function<int()> pointerY;                             // the mouse's, over the stack
    void paintOverChildren (juce::Graphics&) override;

private:
    struct Grip;
    void gripMoved (Card&);
    void gripUp();
    void place();
    void timerCallback() override { place(); }
    juce::StringArray names() const;

    static constexpr int GAP = 6, SIDE = 8;
    std::vector<std::unique_ptr<Card>> cards;                  // in the order of the app
    std::vector<Card*> order;
    std::vector<std::unique_ptr<juce::Component>> grips;       // as the cards

    struct { Card* card = nullptr; int before = 0, line = -1; } drag;       // before: it would fall before the card with that index; line < 0: where it is
};

/** The panel with its scroll bar. */
class CardPanel : public juce::Component
{
public:
    CardPanel();
    CardStack stack;
    void refresh();                                            // the height of a card has changed
    void resized() override { refresh(); }
    void paint (juce::Graphics&) override;
private:
    juce::Viewport viewport;
};

} // namespace clinamen
