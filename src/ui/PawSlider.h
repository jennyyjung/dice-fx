#pragma once

#include "PowerButton.h"

namespace revrev
{
// One module of the chain: its name and switch, a cat paw to raise and lower, and the value below.
// Drag the paw, or press anywhere in its lane to bring it there. A click on the name or value switches the module on or off.
// Right clicks do nothing here, because the window uses them to solo a module.
// Without a switchID the module is always on and has no switch.
class PawSlider final : public juce::Component
{
public:
    PawSlider (juce::AudioProcessorValueTreeState&, const juce::String& parameterID, const char* switchID,
               const juce::String& textWhenOff = "Off");

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void showPower();
    bool isOn() const { return power == nullptr || power->isOn(); }

    class Paw final : public juce::Slider
    {
    public:
        Paw();
        ~Paw() override { setLookAndFeel (nullptr); }
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;

        bool on = true;

    private:
        struct Look final : juce::LookAndFeel_V4
        {
            int getSliderThumbRadius (juce::Slider&) override { return reach; }
        };

        juce::Point<float> centre();

        // From the middle of the paw to the end of its lane.
        static constexpr int reach = 42;
        Look look;
        bool held = false;
    };

    juce::String name, offText;
    Paw paw;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    std::unique_ptr<PowerButton> power;
};
}
