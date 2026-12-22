#pragma once

#include "StepBox.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace dicefx
{
// Chooses the pattern a module follows. Shows its curve, with a line that moves through the bar. Dims while its module is off.
class PatternMenu final : public StepBox, private juce::Timer
{
public:
    PatternMenu (juce::AudioProcessorValueTreeState&, const juce::String& parameterID, const juce::String& switchID, std::function<float()> barPosition);

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    void showPower();
    juce::Rectangle<float> curveArea() const;

    std::function<float()> barPosition;
    const std::atomic<float>& moduleOn;
    float shownPosition = 0.0f;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};
}
