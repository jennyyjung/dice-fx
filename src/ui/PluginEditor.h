#pragma once

#include "../PluginProcessor.h"
#include "FeedbackLever.h"
#include "Knob.h"
#include "MixDie.h"
#include "PatternMenu.h"
#include "Theme.h"

namespace dicefx
{
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void resized() override;

    static constexpr int designWidth = 960;
    static constexpr int designHeight = 540;

private:
    // Everything is laid out once at the design size, then scaled as a whole.
    class Table final : public juce::Component, private juce::Timer
    {
    public:
        explicit Table (PluginProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        void timerCallback() override { showPresetName(); }
        void showPresetName();
        void fillPresetList();
        void choosePreset();
        void savePreset();

        juce::AudioProcessorValueTreeState& state;
        Knob time, pitch, drive, reverb;
        MixDie mix;
        FeedbackLever feedback;
        PatternMenu mixPattern, timePattern, pitchPattern, feedbackPattern, drivePattern, reverbPattern;
        juce::ComboBox presets;
        juce::TextButton save { "Save current" };
        juce::Array<juce::File> userPresets;
        std::unique_ptr<juce::FileChooser> chooser;
        juce::ScopedMessageBox message;
    };

    PluginProcessor& owner;
    theme::LookAndFeel lookAndFeel;
    Table table;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
}
