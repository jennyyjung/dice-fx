#include "PatternMenu.h"

#include "../dsp/Patterns.h"
#include "Theme.h"

namespace revrev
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

PatternMenu::PatternMenu (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID, const char* switchID,
                          std::function<float()> getBarPosition)
    : barPosition (std::move (getBarPosition)), moduleOn (switchID != nullptr ? state.getRawParameterValue (switchID) : nullptr)
{
    setTitle (state.getParameter (parameterID)->getName (32));

    for (size_t i = 0; i < patterns.size(); ++i)
    {
        auto icon = std::make_unique<juce::DrawablePath>();
        icon->setPath (makeCurve (patterns[i], { 0.0f, 0.0f, 48.0f, 24.0f }));
        icon->setFill (theme::pink);
        getRootMenu()->addItem (static_cast<int> (i) + 1, patterns[i].name, true, false, std::move (icon));
    }

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, parameterID, *this);
    showPower();
    startTimerHz (30);
}

juce::Font PatternMenu::font() const { return theme::label (14.0f); }

void PatternMenu::showPower()
{
    const auto on = moduleOn == nullptr || moduleOn->load (std::memory_order_relaxed) >= 0.5f;

    if (on == shownOn)
        return;

    shownOn = on;
    setColour (textColourId, on ? theme::ink : theme::grey);
    repaint();
}

juce::Rectangle<float> PatternMenu::curveArea() const
{
    return getLocalBounds().withTrimmedBottom (rowHeight).reduced (inset, 0).toFloat();
}

void PatternMenu::timerCallback()
{
    showPower();
    const auto position = barPosition();

    if (getSelectedItemIndex() <= 0 || juce::approximatelyEqual (position, shownPosition))
        return;

    shownPosition = position;
    repaint (curveArea().toNearestInt());
}

void PatternMenu::paint (juce::Graphics& g)
{
    const auto index = juce::jlimit (0, static_cast<int> (patterns.size()) - 1, getSelectedItemIndex());
    const auto area = curveArea();
    juce::Path strip;
    strip.addRoundedRectangle (area, 8.0f);
    g.setColour (theme::blush);
    g.fillPath (strip);

    {
        const juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (strip);
        g.setColour (shownOn ? theme::pink : theme::mask);
        g.fillPath (makeCurve (patterns[static_cast<size_t> (index)], area.withTrimmedTop (4.0f)));

        if (index > 0 && shownOn)
        {
            g.setColour (theme::deepPink);
            g.fillRect (juce::Rectangle<float> (2.0f, area.getHeight()).withCentre ({ area.getX() + shownPosition * area.getWidth(), area.getCentreY() }));
        }
    }

    if (isMouseOver (true) || hasKeyboardFocus (true))
    {
        g.setColour (hasKeyboardFocus (true) ? theme::deepPink : theme::pink);
        g.drawRoundedRectangle (area.reduced (0.75f), 8.0f, 1.5f);
    }
}
}
