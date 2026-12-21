#pragma once

#include "../PluginProcessor.h"
#include "Die.h"
#include "Knob.h"
#include "Theme.h"
#include "WeirdLever.h"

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
    class Table final : public juce::Component
    {
    public:
        explicit Table (juce::AudioProcessorValueTreeState&);
        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        Knob stutter, filter, grit, space;
        Die die;
        WeirdLever lever;
        juce::ComboBox presets;
        juce::TextButton save { "Save current" };
    };

    PluginProcessor& owner;
    theme::LookAndFeel lookAndFeel;
    Table table;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
}
