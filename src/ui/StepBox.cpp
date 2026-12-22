#include "StepBox.h"

#include "Theme.h"

namespace dicefx
{
StepBox::Chevron::Chevron (const juce::String& title, bool pointsRight) : juce::Button (title), right (pointsRight)
{
    setTitle (title);
    setWantsKeyboardFocus (false); // the arrow keys already step through a focused menu
}

void StepBox::Chevron::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const auto centre = getLocalBounds().toFloat().getCentre();
    const auto side = right ? 1.0f : -1.0f;
    juce::Path path;
    path.startNewSubPath (centre.translated (-3.0f * side, -6.0f));
    path.lineTo (centre.translated (3.0f * side, 0.0f));
    path.lineTo (centre.translated (-3.0f * side, 6.0f));
    g.setColour (down ? theme::brass : highlighted ? theme::ivory : theme::print.withAlpha (0.75f));
    g.strokePath (path, { 2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
}

StepBox::StepBox()
{
    previous.onClick = [this] { step (-1); };
    next.onClick = [this] { step (1); };
    addAndMakeVisible (previous);
    addAndMakeVisible (next);
}

void StepBox::resized()
{
    ComboBox::resized();
    previous.setBounds (getLocalBounds().removeFromLeft (chevronWidth));
    next.setBounds (getLocalBounds().removeFromRight (chevronWidth));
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
