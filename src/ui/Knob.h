#pragma once

#include "PowerButton.h"

namespace dicefx
{
// A rotary control drawn as a casino chip, with its name and value printed below. A click switches it on or off, a drag turns it.
class Knob final : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& parameterID, const juce::String& switchID, juce::Colour chipColour,
          const juce::String& textWhenOff = "Off");

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void showPower();

    class Chip final : public juce::Slider
    {
    public:
        explicit Chip (juce::Colour);
        void paint (juce::Graphics&) override;
        bool hitTest (int x, int y) override;
        void mouseUp (const juce::MouseEvent&) override;

        std::function<void()> onClick;
        bool on = true;

    private:
        juce::Colour colour;
    };

    juce::String name, offText;
    Chip chip;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    PowerButton power;
};
}
