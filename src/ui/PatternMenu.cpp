#include "PatternMenu.h"

#include "../dsp/Patterns.h"
#include "Theme.h"

namespace dicefx
{
namespace
{
juce::Path makeCurve (const Pattern& pattern, juce::Rectangle<float> area)
{
    constexpr int points = 192;
    juce::Path path;
    path.startNewSubPath (area.getBottomLeft());

    for (int i = 0; i < points; ++i)
    {
        const auto level = pattern.shape ((i + 0.5) / points);
        path.lineTo (area.getX() + area.getWidth() * static_cast<float> (i) / (points - 1), area.getBottom() - area.getHeight() * level);
    }

    path.lineTo (area.getBottomRight());
    path.closeSubPath();
    return path;
}
}

PatternMenu::PatternMenu (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID, const juce::String& switchID,
                          std::function<float()> getBarPosition)
    : barPosition (std::move (getBarPosition)), moduleOn (*state.getRawParameterValue (switchID))
{
    setTitle (state.getParameter (parameterID)->getName (32));

    for (size_t i = 0; i < patterns.size(); ++i)
    {
        auto icon = std::make_unique<juce::DrawablePath>();
        icon->setPath (makeCurve (patterns[i], { 0.0f, 0.0f, 48.0f, 24.0f }));
        icon->setFill (theme::brass);
        getRootMenu()->addItem (static_cast<int> (i) + 1, patterns[i].name, true, false, std::move (icon));
    }

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, parameterID, *this);
    showPower();
    startTimerHz (30);
}

void PatternMenu::showPower() { setAlpha (moduleOn.load (std::memory_order_relaxed) >= 0.5f ? 1.0f : 0.4f); }

juce::Rectangle<float> PatternMenu::curveArea() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (94.0f).withTrimmedRight (static_cast<float> (chevronWidth)).reduced (2.0f, 7.0f);
}

void PatternMenu::timerCallback()
{
    showPower();
    const auto position = barPosition();

    if (getSelectedItemIndex() <= 0 || juce::approximatelyEqual (position, shownPosition))
        return;

    shownPosition = position;
    repaint (curveArea().expanded (2.0f).toNearestInt());
}

void PatternMenu::paint (juce::Graphics& g)
{
    ComboBox::paint (g);

    const auto index = juce::jlimit (0, static_cast<int> (patterns.size()) - 1, getSelectedItemIndex());
    const auto area = curveArea();
    g.setColour (theme::brass.withAlpha (index == 0 ? 0.25f : 0.85f));
    g.fillPath (makeCurve (patterns[static_cast<size_t> (index)], area));

    if (index > 0)
    {
        g.setColour (theme::ivory);
        g.fillRect (juce::Rectangle<float> (2.0f, area.getHeight()).withCentre ({ area.getX() + shownPosition * area.getWidth(), area.getCentreY() }));
    }
}
}
