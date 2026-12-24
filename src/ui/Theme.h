#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace revrev::theme
{
// A white ragdoll cat in a blue sky: white, blues and warm greys. Whatever is lit, playing or under the mouse is the stronger blue.
inline const juce::Colour background { 0xffc6e4f6 };
inline const juce::Colour mist       { 0xffe9f4fb };
inline const juce::Colour tick       { 0xffa8cde4 };
inline const juce::Colour powder     { 0xff9dcdec };
inline const juce::Colour nose       { 0xff4a9bd1 };
inline const juce::Colour paleSky    { 0xffdcf0fb };
inline const juce::Colour sky        { 0xff86cdf4 };
inline const juce::Colour deepSky    { 0xff2f90d0 };
inline const juce::Colour white      { 0xffffffff };
inline const juce::Colour outline    { 0xffd3e0e9 };
inline const juce::Colour mask       { 0xffcfc7ce };
inline const juce::Colour fur        { 0xffb9b0b8 };
inline const juce::Colour grey       { 0xff6b636b };
inline const juce::Colour ink        { 0xff4a434c };
inline const juce::Colour eyes       { 0xff7fb2e0 };

// Heights are the size of the letters, as in a design tool.
juce::Font display (float height);
juce::Font label (float height);
juce::Font strong (float height);

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();

    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getPopupMenuFont() override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawComboBoxTextWhenNothingSelected (juce::Graphics&, juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&, const juce::String&,
                            const juce::Drawable*, const juce::Colour*) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
};
}
