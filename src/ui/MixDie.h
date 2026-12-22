#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace dicefx
{
// The big Dry/Wet control in the middle. The die shows more pips as the mix gets wetter.
class MixDie final : public juce::Component
{
public:
    MixDie (juce::AudioProcessorValueTreeState&, const juce::String& parameterID);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class DieSlider final : public juce::Slider
    {
    public:
        DieSlider();
        void paint (juce::Graphics&) override;
        bool hitTest (int x, int y) override;
    };

    juce::String name;
    DieSlider die;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};
}
