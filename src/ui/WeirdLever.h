#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace dicefx
{
class WeirdLever final : public juce::Component
{
public:
    WeirdLever (juce::AudioProcessorValueTreeState&, const juce::String& parameterID);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class Track final : public juce::Slider
    {
    public:
        Track();
        ~Track() override { setLookAndFeel (nullptr); }
        void paint (juce::Graphics&) override;

    private:
        struct Look final : juce::LookAndFeel_V4
        {
            int getSliderThumbRadius (juce::Slider&) override { return thumbInset; }
        };

        static constexpr int thumbInset = 14;
        Look look;
    };

    Track track;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};
}
