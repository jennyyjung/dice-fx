#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace revrev
{
// Switches a module on and off. Lit when on, dim when off.
class PowerButton final : public juce::Button
{
public:
    PowerButton (juce::AudioProcessorValueTreeState&, const juce::String& parameterID, std::function<void()> onChange);

    bool isOn() const { return getToggleState(); }
    void flip() { setToggleState (! getToggleState(), juce::sendNotificationSync); }

    void mouseDown (const juce::MouseEvent&) override;

private:
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

    juce::AudioProcessorValueTreeState::ButtonAttachment attachment;
};
}
