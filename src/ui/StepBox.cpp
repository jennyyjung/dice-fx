#include "StepBox.h"

#include "Theme.h"

namespace revrev
{
StepBox::Chevron::Chevron (const juce::String& title, bool pointsRight) : juce::Button (title), right (pointsRight)
{
    setTitle (title);
    setWantsKeyboardFocus (false); // the arrow keys already step through a focused menu
}

void StepBox::Chevron::mouseDown (const juce::MouseEvent& event)
{
    if (! event.mods.isPopupMenu())
        Button::mouseDown (event);
}

void StepBox::Chevron::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const auto centre = getLocalBounds().toFloat().getCentre();
    const auto side = right ? 1.0f : -1.0f;
    juce::Path path;
    path.startNewSubPath (centre.translated (-3.0f * side, -6.0f));
    path.lineTo (centre.translated (3.0f * side, 0.0f));
    path.lineTo (centre.translated (-3.0f * side, 6.0f));
    g.setColour (down || highlighted ? theme::deepSky : theme::grey);
    g.strokePath (path, { 2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
}

StepBox::StepBox()
{
    setJustificationType (juce::Justification::centred);
    previous.onClick = [this] { step (-1); };
    next.onClick = [this] { step (1); };
    addAndMakeVisible (previous);
    addAndMakeVisible (next);
}

juce::Font StepBox::font() const { return theme::strong (15.0f); }

void StepBox::resized()
{
    ComboBox::resized();
    previous.setBounds (row().removeFromLeft (chevronWidth));
    next.setBounds (row().removeFromRight (chevronWidth));
}

void StepBox::step (int direction)
{
    const auto count = getNumItems();

    if (count == 0)
        return;

    const auto current = getSelectedItemIndex();
    const auto start = current >= 0 ? current : (direction > 0 ? -1 : count);
    setSelectedItemIndex ((start + direction + count) % count, juce::sendNotificationSync);
}
}
