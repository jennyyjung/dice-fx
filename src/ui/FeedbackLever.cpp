#include "FeedbackLever.h"

#include "Theme.h"

namespace dicefx
{
FeedbackLever::Track::Track()
{
    setSliderStyle (LinearHorizontal);
    setTextBoxStyle (NoTextBox, true, 0, 0);
    setLookAndFeel (&look);
}

void FeedbackLever::Track::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto inset = static_cast<float> (thumbInset);
    const auto y = bounds.getCentreY();
    const auto left = bounds.getX() + inset;
    const auto right = bounds.getRight() - inset;
    const auto x = juce::jmap (static_cast<float> (valueToProportionOfLength (getValue())), left, right);

    // The slot widens as the repeats build up.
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

FeedbackLever::FeedbackLever (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID)
    : name (state.getParameter (parameterID)->getName (32)), attachment (state, parameterID, track)
{
    track.setTitle (name);
    track.onValueChange = [this] { repaint(); };
    addAndMakeVisible (track);
}

void FeedbackLever::resized() { track.setBounds (getLocalBounds().withTrimmedLeft (92).withTrimmedRight (52)); }

void FeedbackLever::paint (juce::Graphics& g)
{
    g.setColour (theme::print);
    g.setFont (theme::label (27.0f));
    g.drawText (name, getLocalBounds().removeFromLeft (88), juce::Justification::centredRight);
    g.setColour (theme::print.withAlpha (0.75f));
    g.setFont (theme::label (20.0f));
    g.drawText (track.getTextFromValue (track.getValue()), getLocalBounds().removeFromRight (48), juce::Justification::centredLeft);
}
}
