#include "PowerButton.h"

#include "Theme.h"

namespace dicefx
{
PowerButton::PowerButton (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID, std::function<void()> onChange)
    : juce::Button (state.getParameter (parameterID)->getName (32)), attachment (state, parameterID, *this)
{
    setTitle (getName());
    setClickingTogglesState (true);
    onStateChange = std::move (onChange);
}

void PowerButton::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    const auto circle = getLocalBounds().toFloat().withSizeKeepingCentre (24.0f, 24.0f);
    const auto centre = circle.getCentre();
    g.setColour (isOn() ? theme::brass.brighter (highlighted ? 0.2f : 0.0f) : theme::feltEdge);
    g.fillEllipse (circle);
    g.setColour (highlighted || hasKeyboardFocus (true) ? theme::ivory : isOn() ? theme::brass : theme::printDim);
    g.drawEllipse (circle.reduced (0.75f), 1.5f);

    constexpr float gap = 0.7f;
    juce::Path symbol;
    symbol.addCentredArc (centre.x, centre.y, 5.5f, 5.5f, 0.0f, gap, juce::MathConstants<float>::twoPi - gap, true);
    symbol.startNewSubPath (centre.translated (0.0f, -7.0f));
    symbol.lineTo (centre.translated (0.0f, -1.0f));
    g.setColour (isOn() ? theme::feltEdge : theme::printDim);
    g.strokePath (symbol, { 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
}
}
