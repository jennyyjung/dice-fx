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
    class Chain final : public juce::Component,
                        public juce::FileDragAndDropTarget,
                        public juce::TextDragAndDropTarget,
                        private juce::Timer
    {
    public:
        explicit Chain (PluginProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;

        // A right click anywhere on a module solos it, and another brings the rest back.
        void mouseDown (const juce::MouseEvent&) override;

        // A sound can be dropped anywhere on the window.
        bool isInterestedInFileDrag (const juce::StringArray& files) override { return bounce.canTake (files); }
        void fileDragEnter (const juce::StringArray&, int, int) override { bounce.setDropping (true); }
        void fileDragExit (const juce::StringArray&) override { bounce.setDropping (false); }
        void filesDropped (const juce::StringArray& files, int, int) override { bounce.take (files); }
        bool isInterestedInTextDrag (const juce::String& text) override { return bounce.canTake (BouncePanel::filesInText (text)); }
        void textDragEnter (const juce::String&, int, int) override { bounce.setDropping (true); }
        void textDragExit (const juce::String&) override { bounce.setDropping (false); }
        void textDropped (const juce::String& text, int, int) override { bounce.take (BouncePanel::filesInText (text)); }

    private:
        static juce::Rectangle<int> cardBounds (int index);

        // The clouds sway around their places, which keep clear of the logo and the menus.
        struct Cloud
        {
            float x, y, scale, secondsPerSway;

            juce::Point<float> position() const;
            juce::Rectangle<int> reach() const; // everywhere it can get to
        };

        static const std::array<Cloud, 5> clouds;
        juce::TimedCallback sway { [this] { for (const auto& cloud : clouds) repaint (cloud.reach()); } };
        void timerCallback() override { showPresetName(); }
        void showPresetName();
        void fillPresetList();
        void choosePreset();
        void savePreset();
        void solo (size_t switchIndex);

        juce::AudioProcessorValueTreeState& state;

        // A paw and its pattern menu, in the order the sound passes through them.
        struct Module
        {
            Module (PluginProcessor&, const char* parameterID, const char* switchID, const char* patternID, const char* textWhenOff = "Off");

            PawSlider paw;
            PatternMenu pattern;
        };

        std::array<Module, 6> modules;
        std::array<bool, ParamID::switches.size()> onBeforeSolo;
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
