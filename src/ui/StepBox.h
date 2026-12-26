#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace revrev
{
// A menu with a chevron at each end that steps through the options, round and round. Clicking anywhere else opens the full list.
class StepBox : public juce::ComboBox
{
public:
    StepBox();
    void resized() override;

    // Where the chevrons and the text go, and how the text looks.
    virtual juce::Rectangle<int> row() const { return getLocalBounds(); }
    virtual juce::Font font() const;

    static constexpr int chevronWidth = 30;

private:
    class Chevron final : public juce::Button
    {
    public:
        Chevron (const juce::String& title, bool pointsRight);
        void paintButton (juce::Graphics&, bool highlighted, bool down) override;
        void mouseDown (const juce::MouseEvent&) override;

    private:
        bool right;
    };

    void step (int direction);

    Chevron previous { "Previous", false }, next { "Next", true };
};
}
