// Clinamen — a card of the panel. SPDX-License-Identifier: GPL-3.0-or-later
#include "Card.h"

namespace clinamen
{
using namespace juce;
using namespace ixi::ui;

// ---------------------------------------------------------------- CardRows
Rectangle<int> CardRows::next (Kind kind, int height)
{
    if (last != Kind::None) y += kind != last ? 5 : kind == Kind::Slider ? 1 : kind == Kind::Switch ? 4 : 5;      // sliders and switches in a row go closer
    last = kind;
    const Rectangle<int> r (x, y, w, height);
    y += height;
    return r;
}

void CardRows::slider (SliderRow& s, int nameWidth, int valueWidth)
{
    auto r = next (Kind::Slider, 20);
    put (s.name, r.removeFromLeft (nameWidth));
    r.removeFromLeft (6);
    put (s.value, r.removeFromRight (valueWidth));
    r.removeFromRight (6);
    put (s.slider, r);
}

void CardRows::put (SwitchRow& s, Rectangle<int> r)
{
    put (s.sw, r.removeFromRight (std::max (76, s.sw.getIdealWidth())));
    put (s.name, r.withTrimmedRight (6));
}

void CardRows::toggle (SwitchRow& s) { put (s, next (Kind::Switch, 20)); }

void CardRows::toggles (SwitchRow& a, SwitchRow& b)
{
    auto r = next (Kind::Switch, 20);
    const int half = (w - 18) / 2;
    put (a, r.removeFromLeft (half));
    put (b, r.removeFromRight (half));
}

void CardRows::buttons (std::initializer_list<Component*> cs)
{
    const auto r = next (Kind::Other, 24);
    const int n = (int) cs.size(), each = (w - 6 * (n - 1)) / n;
    int k = 0;
    for (auto* c : cs)                                         // the last one ends where the card does
    {
        const int left = k == n - 1 ? r.getRight() - each : r.getX() + k * (each + 6);
        put (*c, { left, r.getY(), each, r.getHeight() });
        ++k;
    }
}

// ---------------------------------------------------------------- Card
Card::Card (String cardName, String title) : name (std::move (cardName)), head (std::move (title))
{
    addAndMakeVisible (head);
    addChildComponent (badge);
    head.alsoOn (badge);
    head.onToggle = [this] { if (onFold) onFold(); };
}

void Card::setOpen (bool on)
{
    if (on == open) return;
    open = on;
    head.setOpen (on);
    if (onHeight) onHeight();
}

int Card::layOut (int width)
{
    head.setBounds (0, 0, width, open ? FoldHead::kHeight : FoldHead::kClosed);
    CardRows r (PAD, FoldHead::kHeight, width - 2 * PAD);
    if (open) rows (r);
    for (auto* c : getChildren())
        if (c != &head && c != &badge && ! c->getProperties().contains ("head"))
            c->setVisible (std::find (r.shown.begin(), r.shown.end(), c) != r.shown.end());
    lines = r.lines;
    setSize (width, open ? r.bottom() + FoldHead::kPad : FoldHead::kClosed);
    placeHead();
    repaint();
    return getHeight();
}

void Card::setBadge (const String& text, Badge::Tone tone, const String& tip, bool onlyClosed)
{
    badge.setTooltip (tip);
    if (text == badgeText && tone == badgeTone && onlyClosed == badgeOnlyClosed) return;
    badgeText = text;
    badgeTone = tone;
    badgeOnlyClosed = onlyClosed;
    if (getWidth() > 0) placeHead();
}

void Card::placeBadge (int left)
{
    badge.setVisible (badgeText.isNotEmpty() && ! (badgeOnlyClosed && open));
    const int right = getWidth() - PAD, room = right - left;
    String t = badgeText;
    badge.set (t, badgeTone);
    for (int n = badgeText.length() - 1; n > 0 && badge.getIdealWidth() > room; --n)
        badge.set (badgeText.substring (0, n).trimEnd() + u8 (IXI_ELLIPSIS), badgeTone);
    badge.setBounds (right - badge.getIdealWidth(), FoldHead::kPad - 1, badge.getIdealWidth(), 16);
}

void Card::init (SliderRow& s, const String& text, const String& tip)
{
    s.name.setText (text);
    s.name.setTooltip (tip);
    s.slider.setTooltip (tip);
    s.value.setTooltip (tip);
    add ({ &s.name, &s.slider, &s.value });
}

void Card::init (SwitchRow& s, const String& text, const String& tip, std::function<void (bool)> onChange)
{
    s.name.setText (text);
    s.name.setTooltip (tip);
    s.sw.setTooltip (tip);
    s.sw.onChange = std::move (onChange);
    add ({ &s.name, &s.sw });
}

void Card::paint (Graphics& g)
{
    paintCard (g, getLocalBounds());
    for (const int y : lines) paintSeparator (g, getLocalBounds(), y);
}

String Card::getTooltip()
{
    const auto at = getMouseXYRelative();
    for (auto* c : getChildren())
        if (auto* t = dynamic_cast<TextItem*> (c); t != nullptr && t->isVisible() && t->getBounds().contains (at)) return t->getTooltip();
    return {};
}

} // namespace clinamen
