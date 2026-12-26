#include "ModuleRow.h"

#include "../PluginProcessor.h"
#include "Theme.h"

namespace revrev
{
namespace
{
constexpr float stiffness = 24.0f;      // per second. A block arrives in about a quarter of a second
constexpr float raise = 8.0f;           // how far a held block rises
constexpr float stretch = 14.0f;        // how far a block can be pulled past the first or last slot
constexpr float reluctance = 0.06f;     // of a slot, so that a hand that trembles between two slots doesn't make blocks flicker
constexpr int shadowMargin = 24;

float slotX (int slot) { return static_cast<float> (ModuleRow::slotBounds (slot).getX()); }

juce::Image makeShadow()
{
    juce::Image image (juce::Image::ARGB, ModuleRow::cardWidth + 2 * shadowMargin, ModuleRow::cardHeight + 2 * shadowMargin, true);
    juce::Graphics g (image);
    juce::Path card;
    card.addRoundedRectangle (image.getBounds().reduced (shadowMargin).toFloat(), ModuleCard::cornerRadius);
    juce::DropShadow (theme::deepSky.darker (0.6f).withAlpha (0.45f), 20, { 0, 6 }).drawForPath (g, card);
    return image;
}
}

// Critically damped, and exact for any frame rate.
void ModuleRow::Spring::advance (float target, float seconds) noexcept
{
    const auto offset = position - target;
    const auto push = (speed + stiffness * offset) * seconds;
    const auto decay = std::exp (-stiffness * seconds);
    position = target + (offset + push) * decay;
    speed = (speed - stiffness * push) * decay;

    if (std::abs (position - target) < 0.002f && std::abs (speed) < 0.05f)
    {
        position = target;
        speed = 0.0f;
    }
}

void ModuleRow::Shadow::paint (juce::Graphics& g)
{
    g.setOpacity (juce::jlimit (0.0f, 1.0f, strength));
    g.drawImageAt (image, 0, 0);
}

juce::Rectangle<int> ModuleRow::slotBounds (int slot) { return { marginX + slot * (cardWidth + gap), marginY, cardWidth, cardHeight }; }

ModuleRow::ModuleRow (PluginProcessor& processor)
    : state (processor.parameters),
      cards { { { processor, ParamID::time, ParamID::timeOn, ParamID::timePattern, "Predelay" },
                { processor, ParamID::pitch, ParamID::pitchOn, ParamID::pitchPattern },
                { processor, ParamID::feedback, ParamID::feedbackOn, ParamID::feedbackPattern },
                { processor, ParamID::drive, ParamID::driveOn, ParamID::drivePattern },
                { processor, ParamID::reverb, ParamID::reverbOn, ParamID::reverbPattern },
                { processor, ParamID::mix, nullptr, ParamID::mixPattern } } },
      orderAttachment (*state.getParameter (ParamID::order), [this] (float value) { orderChanged (juce::roundToInt (value)); })
{
    setInterceptsMouseClicks (false, true);
    onBeforeSolo.fill (true);
    const auto shadow = makeShadow();

    for (auto& each : shadows)
    {
        each.image = shadow;
        each.setInterceptsMouseClicks (false, false);
        each.setSize (shadow.getWidth(), shadow.getHeight());
        addChildComponent (each);
    }

    for (auto& card : cards)
    {
        addAndMakeVisible (card);
        card.setSize (cardWidth, cardHeight);
        card.addMouseListener (this, true);
    }

    cards.back().setTopLeftPosition (slotBounds (static_cast<int> (numMovable)).getPosition());
    orderAttachment.sendInitialUpdate();

    // A window opens with every block where it belongs.
    for (int card = 0; card < static_cast<int> (numMovable); ++card)
    {
        across[static_cast<size_t> (card)].position = slotX (slotOf (card));
        place (card);
    }
}

int ModuleRow::slotOf (int card) const
{
    return static_cast<int> (std::find (order.begin(), order.end(), static_cast<Module> (card)) - order.begin());
}

int ModuleRow::cardUnder (const juce::MouseEvent& event) const
{
    for (size_t i = 0; i < cards.size(); ++i)
        if (&cards[i] == event.eventComponent || cards[i].isParentOf (event.eventComponent))
            return static_cast<int> (i);

    return none;
}

void ModuleRow::place (int card)
{
    const auto i = static_cast<size_t> (card);
    const auto x = across[i].position, y = static_cast<float> (marginY) - raise * lift[i].position;
    cards[i].setTransform (juce::AffineTransform::translation (x, y));
    shadows[i].setTransform (juce::AffineTransform::translation (x - shadowMargin, y - shadowMargin));
    shadows[i].strength = lift[i].position;
    shadows[i].setVisible (lift[i].position > 0.0f);
}

void ModuleRow::advance (double seconds)
{
    if (! moving)
        return;

    // After a hiccup, carry on from where things were instead of jumping ahead.
    const auto step = static_cast<float> (juce::jlimit (0.0, 0.05, seconds));
    auto settled = held == none;

    for (int card = 0; card < static_cast<int> (numMovable); ++card)
    {
        const auto i = static_cast<size_t> (card);
        const auto target = slotX (slotOf (card)), wantedLift = card == held ? 1.0f : 0.0f;

        if (card != held)
            across[i].advance (target, step);

        lift[i].advance (wantedLift, step);
        place (card);
        settled = settled && juce::exactlyEqual (across[i].position, target) && juce::exactlyEqual (lift[i].position, wantedLift);
    }

    if (settled)
    {
        moving = false;

        for (auto& card : cards)
            card.setBufferedToImage (false);

        repaint();
    }
}

void ModuleRow::orderChanged (int number)
{
    if (held != none)
        return; // whoever is dragging decides

    order = orderFromNumber (juce::jlimit (0, numOrders - 1, number));
    moving = true;
}

void ModuleRow::pickUp (int card, float mouseX)
{
    const auto i = static_cast<size_t> (card);
    held = lastHeld = card;
    orderBeforeDrag = order;
    grabbedAt = mouseX - across[i].position;
    across[i].speed = 0.0f;
    shadows[i].toFront (false);
    cards[i].toFront (false);
    moving = true;

    // Moving a picture of a block is much cheaper than drawing the block again for every frame.
    for (auto& each : cards)
        each.setBufferedToImage (true);

    repaint();
}

void ModuleRow::moveToSlot (int slot)
{
    const auto from = order.begin() + slotOf (held), to = order.begin() + slot;

    if (from == to)
        return;

    if (from < to)
        std::rotate (from, from + 1, to + 1);
    else
        std::rotate (to, from, from + 1);

    repaint();
}

void ModuleRow::mouseEnter (const juce::MouseEvent& event)
{
    if (const auto card = cardUnder (event); card != none)
        cards[static_cast<size_t> (card)].setGripLit (cards[static_cast<size_t> (card)].isHandle (event.eventComponent));
}

void ModuleRow::mouseExit (const juce::MouseEvent& event)
{
    if (const auto card = cardUnder (event); card != none && card != held)
        cards[static_cast<size_t> (card)].setGripLit (false);
}

void ModuleRow::mouseDown (const juce::MouseEvent& event)
{
    const auto card = cardUnder (event);

    if (card == none || held != none)
        return;

    if (event.mods.isPopupMenu())
    {
        if (static_cast<size_t> (card) < numMovable) // Dry/Wet has no switch, so there is nothing to solo
            solo (static_cast<size_t> (card));
    }
    else if (cards[static_cast<size_t> (card)].isHandle (event.eventComponent))
    {
        pressed = card;
    }
}

void ModuleRow::mouseDrag (const juce::MouseEvent& event)
{
    if (pressed == none)
        return;

    const auto mouseX = event.getEventRelativeTo (this).position.x;

    // A click switches the module. The same test decides here and there, so it is always one or the other.
    if (held == none)
    {
        if (! event.mouseWasDraggedSinceMouseDown())
            return;

        pickUp (pressed, mouseX);
    }

    const auto wanted = mouseX - grabbedAt, first = slotX (0), last = slotX (static_cast<int> (numMovable) - 1);
    const auto inside = juce::jlimit (first, last, wanted), beyond = wanted - inside;
    across[static_cast<size_t> (held)].position = inside + stretch * beyond / (stretch * 4.0f + std::abs (beyond));
    place (held);

    const auto exact = (inside - first) / static_cast<float> (cardWidth + gap);

    if (std::abs (exact - static_cast<float> (slotOf (held))) > 0.5f + reluctance)
        moveToSlot (juce::roundToInt (exact));
}

void ModuleRow::mouseUp (const juce::MouseEvent&)
{
    pressed = none;

    if (std::exchange (held, none) == none)
        return;

    if (order != orderBeforeDrag)
        orderAttachment.setValueAsCompleteGesture (static_cast<float> (numberFromOrder (order)));
    else
        orderAttachment.sendInitialUpdate(); // it may have changed during the drag
}

// Shows where the held block will land.
void ModuleRow::paint (juce::Graphics& g)
{
    if (! moving || lastHeld == none)
        return;

    const auto slot = slotBounds (slotOf (lastHeld)).toFloat();
    g.setColour (theme::background.interpolatedWith (theme::powder, 0.45f));
    g.fillRoundedRectangle (slot, ModuleCard::cornerRadius);
}

void ModuleRow::solo (size_t card)
{
    std::array<bool, numMovable> on {}, only {};
    only[card] = true;

    for (size_t i = 0; i < on.size(); ++i)
        on[i] = state.getRawParameterValue (ParamID::switches[i])->load() >= 0.5f;

    // Going from one solo to the next keeps what was on before the first.
    if (std::count (on.begin(), on.end(), true) > 1)
        onBeforeSolo = on;

    const auto& wanted = on == only ? onBeforeSolo : only;

    for (size_t i = 0; i < on.size(); ++i)
    {
        if (on[i] == wanted[i])
            continue;

        auto* parameter = state.getParameter (ParamID::switches[i]);
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (wanted[i] ? 1.0f : 0.0f);
        parameter->endChangeGesture();
    }
}
}
