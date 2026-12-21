#include "WeirdLever.h"

#include "Theme.h"

namespace dicefx
{
WeirdLever::Track::Track()
{
    setSliderStyle (LinearHorizontal);
    setTextBoxStyle (NoTextBox, true, 0, 0);
    setLookAndFeel (&look);
}

void WeirdLever::Track::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto inset = static_cast<float> (thumbInset);
    const auto y = bounds.getCentreY();
    const auto left = bounds.getX() + inset;
    const auto right = bounds.getRight() - inset;
    const auto x = juce::jmap (static_cast<float> (valueToProportionOfLength (getValue())), left, right);

    // The slot widens towards WEIRD, like the range of a roll does.
    juce::Path slot;
    slot.startNewSubPath (left, y - 2.0f);
    slot.lineTo (right, y - 9.0f);
    slot.lineTo (right, y + 9.0f);
    slot.lineTo (left, y + 2.0f);
    slot.closeSubPath();
    slot = slot.createPathWithRoundedCorners (2.0f);

    g.setColour (theme::feltEdge);
    g.fillPath (slot);

    {
        const juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (bounds.withRight (x).toNearestInt());
        g.setColour (theme::dieRed);
        g.fillPath (slot);
    }

    const auto handle = juce::Rectangle<float> (20.0f, 38.0f).withCentre ({ x, y });
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (handle.translated (0.0f, 3.0f), 6.0f);
    g.setColour (isMouseOverOrDragging() ? theme::brass.brighter (0.2f) : theme::brass);
    g.fillRoundedRectangle (handle, 6.0f);
    g.setColour (theme::feltEdge.withAlpha (0.6f));
    g.fillRect (juce::Rectangle<float> (2.0f, 20.0f).withCentre (handle.getCentre()));

    if (hasKeyboardFocus (true))
    {
        g.setColour (theme::ivory);
        g.drawRoundedRectangle (handle.expanded (3.0f), 8.0f, 1.5f);
    }
}

WeirdLever::WeirdLever (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID)
    : attachment (state, parameterID, track)
{
    track.setTitle (state.getParameter (parameterID)->getName (32));
    addAndMakeVisible (track);
}

void WeirdLever::resized() { track.setBounds (getLocalBounds().reduced (78, 0)); }

void WeirdLever::paint (juce::Graphics& g)
{
    g.setColour (theme::print);
    g.setFont (theme::display (19.0f));
    g.drawText ("SAFE", getLocalBounds().removeFromLeft (74), juce::Justification::centredRight);
    g.drawText ("WEIRD", getLocalBounds().removeFromRight (74), juce::Justification::centredLeft);
}
}
