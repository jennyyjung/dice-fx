#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace dicefx
{
// A rotary control drawn as a casino chip, with its name and value printed below.
class Knob final : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& parameterID, juce::Colour chipColour);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class Chip final : public juce::Slider
    {
    public:
        explicit Chip (juce::Colour);
        void paint (juce::Graphics&) override;
        bool hitTest (int x, int y) override;

    private:
        juce::Colour colour;
    };

    juce::String name;
    Chip chip;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};
}
