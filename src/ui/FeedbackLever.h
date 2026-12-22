#pragma once

#include "PowerButton.h"

namespace dicefx
{
// The slider for the repeats. A click on its name switches it on or off.
class FeedbackLever final : public juce::Component
{
public:
    FeedbackLever (juce::AudioProcessorValueTreeState&, const juce::String& parameterID, const juce::String& switchID);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void showPower();

    class Track final : public juce::Slider
    {
    public:
        Track();
        ~Track() override { setLookAndFeel (nullptr); }
        void paint (juce::Graphics&) override;

        bool on = true;

    private:
        struct Look final : juce::LookAndFeel_V4
        {
            int getSliderThumbRadius (juce::Slider&) override { return thumbInset; }
        };

        static constexpr int thumbInset = 14;
        Look look;
    };

    juce::String name;
    Track track;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    PowerButton power;
};
}
