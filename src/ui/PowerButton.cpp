#include "PowerButton.h"

#include "Theme.h"

namespace revrev
{
PowerButton::PowerButton (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID, std::function<void()> onChange)
    : juce::Button (state.getParameter (parameterID)->getName (32)), attachment (state, parameterID, *this)
{
    setTitle (getName());
    setClickingTogglesState (true);
    onStateChange = std::move (onChange);
}

void PowerButton::mouseDown (const juce::MouseEvent& event)
{
    if (! event.mods.isPopupMenu())
        Button::mouseDown (event);
}

void PowerButton::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    const auto circle = getLocalBounds().toFloat().withSizeKeepingCentre (24.0f, 24.0f);
    const auto centre = circle.getCentre();
    g.setColour (isOn() ? (highlighted ? theme::deepSky.brighter (0.2f) : theme::deepSky) : highlighted ? theme::paleSky : theme::white);
    g.fillEllipse (circle);
    g.setColour (hasKeyboardFocus (true) ? theme::ink : isOn() ? theme::deepSky : theme::grey);
    g.drawEllipse (circle.reduced (0.75f), 1.5f);

    constexpr float gap = 0.7f;
    juce::Path symbol;
    symbol.addCentredArc (centre.x, centre.y, 5.5f, 5.5f, 0.0f, gap, juce::MathConstants<float>::twoPi - gap, true);
    symbol.startNewSubPath (centre.translated (0.0f, -7.0f));
    symbol.lineTo (centre.translated (0.0f, -1.0f));
    g.setColour (isOn() ? theme::white : theme::grey);
    g.strokePath (symbol, { 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
}
}
