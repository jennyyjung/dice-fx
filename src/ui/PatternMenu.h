#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace dicefx
{
// Chooses the pattern a module follows. Shows its curve, with a line that moves through the bar.
class PatternMenu final : public juce::ComboBox, private juce::Timer
{
public:
    PatternMenu (juce::AudioProcessorValueTreeState&, const juce::String& parameterID, std::function<float()> barPosition);

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    juce::Rectangle<float> curveArea() const;

    std::function<float()> barPosition;
    float shownPosition = 0.0f;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};
}
