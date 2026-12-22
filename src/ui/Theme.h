#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace dicefx::theme
{
inline const juce::Colour felt      { 0xff14503c };
inline const juce::Colour feltEdge  { 0xff0a2f23 };
inline const juce::Colour print     { 0xfff3e6c4 };
inline const juce::Colour printDim  { 0x66f3e6c4 };
inline const juce::Colour ivory     { 0xfffbf6e9 };
inline const juce::Colour dieRed    { 0xffd4202f };
inline const juce::Colour dieDark   { 0xff8c0f1f };
inline const juce::Colour brass     { 0xffe0a93b };

inline const juce::Colour chipBlue   { 0xff2f63c9 };
inline const juce::Colour chipBlack  { 0xff24252b };
inline const juce::Colour chipOrange { 0xffe2702a };
inline const juce::Colour chipPurple { 0xff7a45b8 };

juce::Font display (float height);
juce::Font label (float height);

// A colour, or its grey version while a module is off.
juce::Colour tone (juce::Colour, bool on);

// A name with its value next to it, centred as a pair.
void drawCaption (juce::Graphics&, juce::Rectangle<int>, const juce::String& name, const juce::String& value, juce::Font nameFont);

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();

    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getPopupMenuFont() override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&, const juce::String&,
                            const juce::Drawable*, const juce::Colour*) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
};
}
