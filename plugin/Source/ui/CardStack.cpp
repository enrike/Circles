// Clinamen — the panel. SPDX-License-Identifier: GPL-3.0-or-later
#include "CardStack.h"

namespace clinamen
{
using namespace juce;
using namespace ixi::ui;

/** The bar, and some room around it to catch it, from the gap above the card. */
struct CardStack::Grip : Component, SettableTooltipClient
{
    static constexpr int W = 72, H = 16;
    Grip (CardStack& s, Card& c) : stack (s), card (c)
    {
        setTooltip ("Drag to move this card. Double-click to open or close it");
        setMouseCursor (MouseCursor::DraggingHandCursor);
        setMouseClickGrabsKeyboardFocus (false);
        setRepaintsOnMouseActivity (true);
    }
    void paint (Graphics& g) override
    {
        g.setColour (isMouseOverOrDragging() ? muted : slate300);
        g.fillRoundedRectangle (24, 9, 24, 3, 1.5f);
    }
    void mouseDown (const MouseEvent& e) override { held = e.mods.isLeftButtonDown() && ! e.mods.isPopupMenu(); }
    void mouseDrag (const MouseEvent& e) override { if (held && std::abs (e.getDistanceFromDragStartY()) >= 4) stack.gripMoved (card); }
    void mouseUp (const MouseEvent&) override { held = false; stack.gripUp(); }
    void mouseDoubleClick (const MouseEvent&) override { if (stack.onFold) stack.onFold (card); }
    CardStack& stack;
    Card& card;
    bool held = false;                                         // Esc lets the card go, and the same drag does not take it again
};

void CardStack::addCard (std::unique_ptr<Card> c)
{
    addAndMakeVisible (*c);
    c->onFold = [this, p = c.get()] { if (onFold) onFold (*p); };
    c->onHeight = [this] { if (onHeight) onHeight(); };
    grips.push_back (std::make_unique<Grip> (*this, *c));
    order.push_back (c.get());
    cards.push_back (std::move (c));
    for (auto& g : grips) addAndMakeVisible (*g);              // over the cards
}

std::vector<Card*> CardStack::getCards() const { return order; }

StringArray CardStack::names() const
{
    StringArray list;
    for (auto& c : cards) list.add (c->name);
    return list;
}

StringArray CardStack::getOrder() const
{
    StringArray list;
    for (auto* c : order) list.add (c->name);
    return list == names() ? StringArray() : list;
}

void CardStack::setOrder (const StringArray& saved)
{
    const auto all = names();
    StringArray list;
    for (auto& n : saved) if (all.contains (n)) list.addIfNotAlreadyThere (n);
    for (int i = 0; i < all.size(); ++i)
        if (! list.contains (all[i])) list.insert (i > 0 ? list.indexOf (all[i - 1]) + 1 : 0, all[i]);
    std::vector<Card*> wanted;
    for (auto& n : list) wanted.push_back (cards[(size_t) all.indexOf (n)].get());
    if (wanted == order) return;
    order = wanted;
    if (onHeight) onHeight();
}

void CardStack::layOut (int width)
{
    int y = GAP;
    for (auto* c : order)
    {
        c->setTopLeftPosition (SIDE, y);
        const int height = c->layOut (width - 2 * SIDE);
        for (size_t i = 0; i < cards.size(); ++i)
            if (cards[i].get() == c) grips[i]->setBounds (width / 2 - Grip::W / 2, y - 6, Grip::W, Grip::H);
        y += height + GAP;
    }
    setSize (width, y);
}

void CardStack::gripMoved (Card& c)
{
    if (drag.card == nullptr)
    {
        drag = { &c, 0, -1 };
        c.setAlpha (0.45f);
        startTimerHz (60);                                     // it goes on scrolling while the pointer waits at an end
    }
    place();
}

/** Before the first card whose middle is under the pointer. */
void CardStack::place()
{
    if (drag.card == nullptr) return;
    const auto pointer = [this] { return pointerY ? pointerY() : getMouseXYRelative().y; };
    if (auto* view = findParentComponentOfClass<Viewport>())
    {
        const int y = pointer() - view->getViewPositionY(), d = y < 30 ? -8 : y > view->getHeight() - 30 ? 8 : 0;
        if (d != 0) view->setViewPosition (0, jlimit (0, std::max (0, getHeight() - view->getHeight()), view->getViewPositionY() + d));
    }
    const int y = pointer(), n = (int) order.size();
    int before = 0;
    while (before < n && y >= order[(size_t) before]->getBounds().getCentreY()) ++before;
    const int at = (int) (std::find (order.begin(), order.end(), drag.card) - order.begin());
    const bool stays = before == at || before == at + 1;
    const int line = stays ? -1 : before < n ? order[(size_t) before]->getY() - 4 : order.back()->getBottom() + 2;
    if (line == drag.line && before == drag.before) return;
    drag.before = before;
    drag.line = line;
    repaint();
}

void CardStack::gripUp()
{
    if (drag.card == nullptr) return;
    place();
    auto* card = drag.card;
    const int before = drag.before;
    const bool stays = drag.line < 0;
    cancelDrag();
    if (stays) return;
    auto* next = before < (int) order.size() ? order[(size_t) before] : nullptr;
    order.erase (std::find (order.begin(), order.end(), card));
    order.insert (next != nullptr ? std::find (order.begin(), order.end(), next) : order.end(), card);
    if (onHeight) onHeight();
    if (onOrder) onOrder();
}

bool CardStack::cancelDrag()
{
    if (drag.card == nullptr) return false;
    stopTimer();
    drag.card->setAlpha (1.0f);
    drag = {};
    for (auto& g : grips) static_cast<Grip*> (g.get())->held = false;
    repaint();
    return true;
}

void CardStack::paintOverChildren (Graphics& g)
{
    if (drag.card == nullptr || drag.line < 0) return;
    g.setColour (blue);
    g.fillRoundedRectangle ((float) SIDE, (float) drag.line, (float) (getWidth() - 2 * SIDE), 2.0f, 1.0f);
}

// ---------------------------------------------------------------- CardPanel
CardPanel::CardPanel()
{
    setMouseClickGrabsKeyboardFocus (false);
    viewport.setMouseClickGrabsKeyboardFocus (false);
    viewport.setViewedComponent (&stack, false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (8);
    addAndMakeVisible (viewport);
    stack.onHeight = [this] { refresh(); };
}

void CardPanel::refresh()
{
    if (getWidth() <= 0) return;
    viewport.setBounds (getLocalBounds().withTrimmedLeft (1));
    const int w = viewport.getWidth();
    stack.layOut (w);
    if (stack.getHeight() > viewport.getHeight()) stack.layOut (w - viewport.getScrollBarThickness());
}

void CardPanel::paint (Graphics& g)
{
    g.fillAll (panel);
    g.setColour (line);
    g.fillRect (0, 0, 1, getHeight());
}

} // namespace clinamen
