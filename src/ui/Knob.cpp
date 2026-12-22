#include "Knob.h"

#include "Theme.h"

namespace dicefx
{
namespace
{
constexpr float startAngle = -0.75f * juce::MathConstants<float>::pi;
constexpr float endAngle = 0.75f * juce::MathConstants<float>::pi;
constexpr int captionHeight = 54;
}

Knob::Chip::Chip (juce::Colour chipColour) : colour (chipColour)
{
    setSliderStyle (RotaryHorizontalVerticalDrag);
    setTextBoxStyle (NoTextBox, true, 0, 0);
    setRotaryParameters (startAngle + juce::MathConstants<float>::twoPi, endAngle + juce::MathConstants<float>::twoPi, true);
    setMouseDragSensitivity (220);
}

bool Knob::Chip::hitTest (int x, int y)
{
    const auto centre = getLocalBounds().toFloat().getCentre();
    return centre.getDistanceFrom ({ static_cast<float> (x), static_cast<float> (y) }) <= static_cast<float> (getHeight()) * 0.5f;
}

void Knob::Chip::paint (juce::Graphics& g)
{
    const auto position = static_cast<float> (valueToProportionOfLength (getValue()));
    const auto angle = juce::jmap (position, startAngle, endAngle);
    const auto origin = getMinimum() < 0.0 ? 0.0f : startAngle;
    const auto bounds = getLocalBounds().toFloat();
    const auto centre = bounds.getCentre();
    const auto outer = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 2.0f;

    const auto ring = [&] (float radius) { return juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre); };

    juce::Path track, value;
    track.addCentredArc (centre.x, centre.y, outer - 2.0f, outer - 2.0f, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (centre.x, centre.y, outer - 2.0f, outer - 2.0f, 0.0f, juce::jmin (origin, angle), juce::jmax (origin, angle), true);
    const juce::PathStrokeType stroke (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (theme::feltEdge);
    g.strokePath (track, stroke);

    if (! juce::approximatelyEqual (origin, angle))
    {
        g.setColour (theme::brass);
        g.strokePath (value, stroke);
    }

    const auto chipRadius = outer - 11.0f;
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (ring (chipRadius).translated (0.0f, 4.0f));
    g.setColour (isMouseOverOrDragging() ? colour.brighter (0.15f) : colour);
    g.fillEllipse (ring (chipRadius));

    constexpr int numStripes = 8;
    constexpr float stripeHalfWidth = 0.15f;

    for (int i = 0; i < numStripes; ++i)
    {
        const auto stripe = angle + static_cast<float> (i) * juce::MathConstants<float>::twoPi / static_cast<float> (numStripes);
        juce::Path wedge;
        wedge.addPieSegment (ring (chipRadius), stripe - stripeHalfWidth, stripe + stripeHalfWidth, 0.78f);
        g.setColour (i == 0 ? theme::brass : theme::ivory);
        g.fillPath (wedge);
    }

    const auto faceRadius = chipRadius * 0.7f;
    g.setColour (colour.darker (0.35f));
    g.fillEllipse (ring (faceRadius));
    g.setColour (theme::ivory.withAlpha (0.55f));
    g.drawEllipse (ring (faceRadius - 3.0f), 1.5f);

    const auto tip = centre.getPointOnCircumference (faceRadius - 8.0f, angle);
    const auto tail = centre.getPointOnCircumference (faceRadius * 0.3f, angle);
    g.setColour (theme::ivory);
    g.drawLine ({ tail, tip }, 4.5f);

    if (hasKeyboardFocus (true))
    {
        g.setColour (theme::ivory);
        g.drawEllipse (ring (outer + 1.0f), 1.5f);
    }
}

Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID, juce::Colour chipColour)
    : name (state.getParameter (parameterID)->getName (32)),
      chip (chipColour),
      attachment (state, parameterID, chip)
{
    chip.setTitle (name);
    const auto* parameter = state.getParameter (parameterID);
    chip.setDoubleClickReturnValue (true, static_cast<double> (parameter->convertFrom0to1 (parameter->getDefaultValue())));
    chip.onValueChange = [this] { repaint(); };
    addAndMakeVisible (chip);
}

void Knob::resized()
{
    auto area = getLocalBounds();
    area.removeFromBottom (captionHeight);
    chip.setBounds (area.withSizeKeepingCentre (area.getHeight(), area.getHeight()));
}

void Knob::paint (juce::Graphics& g)
{
    auto caption = getLocalBounds().removeFromBottom (captionHeight);
    g.setColour (theme::print);
    g.setFont (theme::label (27.0f));
    g.drawText (name, caption.removeFromTop (29), juce::Justification::centred);
    g.setColour (theme::print.withAlpha (0.75f));
    g.setFont (theme::label (20.0f));
    g.drawText (chip.getTextFromValue (chip.getValue()), caption, juce::Justification::centredTop);
}
}
