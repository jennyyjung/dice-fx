#pragma once

#include "PowerButton.h"

namespace dicefx
{
// The big Dry/Wet control in the middle. The die shows more pips as the mix gets wetter. A click switches it on or off, a drag turns it.
class MixDie final : public juce::Component
{
public:
    MixDie (juce::AudioProcessorValueTreeState&, const juce::String& parameterID, const juce::String& switchID);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void showPower();

    class DieSlider final : public juce::Slider
    {
    public:
        DieSlider();
        void paint (juce::Graphics&) override;
        bool hitTest (int x, int y) override;
        void mouseUp (const juce::MouseEvent&) override;

        std::function<void()> onClick;
        bool on = true;
    };

    juce::String name;
    DieSlider die;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    PowerButton power;
};
}
