#include "PawSlider.h"

#include "Cat.h"
#include "Theme.h"

namespace revrev
{
namespace
{
constexpr int nameHeight = 36, valueHeight = 28, gap = 4;
constexpr float pawScale = 0.8f, pawRadius = 40.0f;
}

PawSlider::Paw::Paw()
{
    setSliderStyle (LinearVertical);
    setTextBoxStyle (NoTextBox, true, 0, 0);
    setLookAndFeel (&look);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

juce::Point<float> PawSlider::Paw::centre()
{
    return { static_cast<float> (getWidth()) * 0.5f, static_cast<float> (getPositionOfValue (getValue())) };
}

void PawSlider::Paw::resized()
{
    Slider::resized();
    setMouseDragSensitivity (juce::jmax (1, getHeight() - 2 * reach)); // the paw stays under the mouse
}

void PawSlider::Paw::mouseDown (const juce::MouseEvent& event)
{
    held = ! event.mods.isPopupMenu();

    if (! held)
        return;

    // Grabbing the paw must not move it. Pressing elsewhere brings it there.
    setSliderSnapsToMousePosition (centre().getDistanceFrom (event.position) > pawRadius);
    Slider::mouseDown (event);
}

void PawSlider::Paw::mouseDrag (const juce::MouseEvent& event)
{
    if (held)
        Slider::mouseDrag (event);
}

void PawSlider::Paw::mouseUp (const juce::MouseEvent& event)
{
    if (std::exchange (held, false))
        Slider::mouseUp (event);
}

void PawSlider::Paw::mouseDoubleClick (const juce::MouseEvent& event)
{
    if (! event.mods.isPopupMenu())
        Slider::mouseDoubleClick (event);
}

void PawSlider::Paw::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    constexpr float radius = 19.0f;
    juce::Path lane;
    lane.addRoundedRectangle (bounds, radius);
    g.setColour (theme::mist);
    g.fillPath (lane);

    constexpr int ticks = 7;
    const auto top = static_cast<float> (reach), bottom = bounds.getBottom() - top;
    g.setColour (theme::tick);

    for (int i = 0; i < ticks; ++i)
        for (const auto x : { 11.0f, bounds.getRight() - 11.0f })
            g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ x, juce::jmap (static_cast<float> (i), 0.0f, ticks - 1.0f, top, bottom) }));

    {
        const juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (lane);

        if (! on)
            g.beginTransparencyLayer (0.5f);

        cat::drawPaw (g, centre(), pawScale, bounds.getBottom(), on && isMouseOverOrDragging());

        if (! on)
            g.endTransparencyLayer();
    }

    if (hasKeyboardFocus (true))
    {
        g.setColour (theme::deepSky);
        g.drawRoundedRectangle (bounds.reduced (1.0f), radius - 1.0f, 2.0f);
    }
}

PawSlider::PawSlider (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID, const char* switchID,
                      const juce::String& textWhenOff)
    : name (state.getParameter (parameterID)->getName (32)),
      offText (textWhenOff),
      attachment (state, parameterID, paw)
{
    paw.setTitle (name);
    const auto* parameter = state.getParameter (parameterID);
    paw.setDoubleClickReturnValue (true, static_cast<double> (parameter->convertFrom0to1 (parameter->getDefaultValue())));
    paw.onValueChange = [this] { repaint(); };
    addAndMakeVisible (paw);

    if (switchID != nullptr)
    {
        power = std::make_unique<PowerButton> (state, switchID, [this] { showPower(); });
        addAndMakeVisible (*power);
    }

    showPower();
}

void PawSlider::showPower()
{
    paw.on = isOn();
    repaint();
}

void PawSlider::mouseUp (const juce::MouseEvent& event)
{
    if (power != nullptr && event.mods.isLeftButtonDown() && ! event.mods.isPopupMenu() && ! event.mouseWasDraggedSinceMouseDown())
        power->flip();
}

void PawSlider::resized()
{
    auto area = getLocalBounds();
    const auto top = area.removeFromTop (nameHeight);

    if (power != nullptr)
        power->setBounds (top.withLeft (top.getRight() - nameHeight).translated (6, 0));

    area.removeFromBottom (valueHeight);
    paw.setBounds (area.withTrimmedTop (gap));
}

void PawSlider::paint (juce::Graphics& g)
{
    auto area = getLocalBounds();
    g.setColour (isOn() ? theme::ink : theme::grey);
    g.setFont (theme::strong (17.0f));
    g.drawText (name, area.removeFromTop (nameHeight).withTrimmedRight (nameHeight - 8), juce::Justification::centredLeft, false);
    g.setFont (theme::strong (18.0f));
    g.drawText (isOn() ? paw.getTextFromValue (paw.getValue()) : offText, area.removeFromBottom (valueHeight), juce::Justification::centred, false);
}
}
