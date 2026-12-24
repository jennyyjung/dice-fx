#pragma once

#include "../PluginProcessor.h"
#include "BouncePanel.h"
#include "PatternMenu.h"
#include "PawSlider.h"
#include "Theme.h"

namespace revrev
{
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void resized() override;

    static constexpr int designWidth = 960;
    static constexpr int designHeight = 708;

private:
    // Everything is laid out once at the design size, then scaled as a whole.
    class Chain final : public juce::Component, private juce::Timer
    {
    public:
        explicit Chain (PluginProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        static juce::Rectangle<int> cardBounds (int index);
        void timerCallback() override { showPresetName(); }
        void showPresetName();
        void fillPresetList();
        void choosePreset();
        void savePreset();

        juce::AudioProcessorValueTreeState& state;

        // A paw and its pattern menu, in the order the sound passes through them.
        struct Module
        {
            Module (PluginProcessor&, const char* parameterID, const char* switchID, const char* patternID, const char* textWhenOff = "Off");

            PawSlider paw;
            PatternMenu pattern;
        };

        std::array<Module, 6> modules;
        BouncePanel bounce;
        StepBox presets;
        juce::TextButton save { "Save current" };
        juce::Array<juce::File> userPresets;
        std::unique_ptr<juce::FileChooser> chooser;
        juce::ScopedMessageBox message;
    };

    PluginProcessor& owner;
    theme::LookAndFeel lookAndFeel;
    Chain chain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
}
