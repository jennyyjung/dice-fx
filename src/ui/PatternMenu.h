#pragma once

#include "StepBox.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace revrev
{
// Chooses the pattern a module follows. Shows its curve, with a line that moves through the bar. Turns grey while its module is off.
class PatternMenu final : public StepBox, private juce::Timer
{
public:
    PatternMenu (juce::AudioProcessorValueTreeState&, const juce::String& parameterID, const char* switchID, std::function<float()> barPosition);

    void paint (juce::Graphics&) override;
    juce::Rectangle<int> row() const override { return getLocalBounds().removeFromBottom (rowHeight); }
    juce::Font font() const override;

    // The curve lines up with the lane above it. The chevrons reach a little further out.
    static constexpr int rowHeight = 34, inset = 6;

private:
    void timerCallback() override;
    void showPower();
    juce::Rectangle<float> curveArea() const;

    std::function<float()> barPosition;
    const std::atomic<float>* moduleOn; // null when the module has no switch
    float shownPosition = 0.0f;
    bool shownOn = true;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};
}
