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
        g.setColour (theme::tone (theme::dieRed, on));
        g.fillPath (slot);
    }

    const auto handle = juce::Rectangle<float> (20.0f, 38.0f).withCentre ({ x, y });
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (handle.translated (0.0f, 3.0f), 6.0f);
    g.setColour (theme::tone (theme::brass, on).brighter (isMouseOverOrDragging() ? 0.2f : 0.0f));
    g.fillRoundedRectangle (handle, 6.0f);
    g.setColour (theme::feltEdge.withAlpha (0.6f));
    g.fillRect (juce::Rectangle<float> (2.0f, 20.0f).withCentre (handle.getCentre()));

    if (hasKeyboardFocus (true))
    {
        g.setColour (theme::ivory);
        g.drawRoundedRectangle (handle.expanded (3.0f), 8.0f, 1.5f);
    }
}

FeedbackLever::FeedbackLever (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID, const juce::String& switchID)
    : name (state.getParameter (parameterID)->getName (32)),
      attachment (state, parameterID, track),
      power (state, switchID, [this] { showPower(); })
{
    track.setTitle (name);
    track.onValueChange = [this] { repaint(); };
    addAndMakeVisible (track);
    addAndMakeVisible (power);
    showPower();
}

void FeedbackLever::showPower()
{
    track.on = power.isOn();
    repaint();
}

void FeedbackLever::mouseUp (const juce::MouseEvent& event)
{
    if (event.mods.isLeftButtonDown() && ! event.mouseWasDraggedSinceMouseDown())
        power.flip();
}

void FeedbackLever::resized()
{
    power.setBounds (getLocalBounds().removeFromLeft (32));
    track.setBounds (getLocalBounds().withTrimmedLeft (122).withTrimmedRight (52));
}

void FeedbackLever::paint (juce::Graphics& g)
{
    g.setColour (theme::print);
    g.setFont (theme::label (26.0f));
    g.drawText (name, getLocalBounds().withTrimmedLeft (36).removeFromLeft (84), juce::Justification::centredLeft);
    g.setColour (theme::print.withAlpha (0.75f));
    g.setFont (theme::label (22.0f));
    g.drawText (power.isOn() ? track.getTextFromValue (track.getValue()) : "Off", getLocalBounds().removeFromRight (48), juce::Justification::centredLeft);
}
}
