#include "ModuleCard.h"

#include "../PluginProcessor.h"
#include "Theme.h"

namespace revrev
{
ModuleCard::ModuleCard (PluginProcessor& processor, const char* parameterID, const char* switchID, const char* patternID, const juce::String& textWhenOff)
    : movable (switchID != nullptr),
      paw (processor.parameters, parameterID, switchID, textWhenOff),
      pattern (processor.parameters, patternID, switchID, [&processor] { return processor.getBarPosition(); })
{
    addAndMakeVisible (paw);
    addAndMakeVisible (pattern);

    // Picking a block up shouldn't put a focus ring on its switch.
    setMouseClickGrabsKeyboardFocus (false);
    paw.setMouseClickGrabsKeyboardFocus (false);

    if (movable)
    {
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        paw.setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    }
}

void ModuleCard::setGripLit (bool lit)
{
    if (std::exchange (gripLit, lit) != lit)
        repaint (getLocalBounds().removeFromTop (20));
}

void ModuleCard::resized()
{
    constexpr int padding = 13, menuHeight = 70;
    auto area = getLocalBounds().reduced (0, 8);
    pattern.setBounds (area.removeFromBottom (menuHeight).reduced (padding - PatternMenu::inset, 0));
    paw.setBounds (area.withTrimmedBottom (4).reduced (padding, 0));
}

void ModuleCard::paint (juce::Graphics& g)
{
    g.setColour (theme::white);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), cornerRadius);

    if (! movable)
        return;

    g.setColour (gripLit ? theme::deepSky : theme::tick);

    for (const auto x : { -7.0f, 0.0f, 7.0f })
        for (const auto y : { 7.0f, 13.0f })
            g.fillEllipse (juce::Rectangle<float> (3.5f, 3.5f).withCentre ({ static_cast<float> (getWidth()) * 0.5f + x, y }));
}
}
