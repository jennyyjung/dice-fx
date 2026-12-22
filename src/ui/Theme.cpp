#include "Theme.h"

#include "StepBox.h"

#include <BinaryData.h>

namespace revrev::theme
{
namespace
{
juce::Font makeFont (const char* data, int size)
{
    return juce::Font { juce::FontOptions { juce::Typeface::createSystemTypefaceFor (data, static_cast<size_t> (size)) } };
}

void drawPill (juce::Graphics& g, juce::Rectangle<float> bounds, bool highlighted, bool focused)
{
    const auto radius = bounds.getHeight() * 0.5f;
    g.setColour (highlighted ? blush : white);
    g.fillRoundedRectangle (bounds, radius);

    if (focused)
    {
        g.setColour (deepPink);
        g.drawRoundedRectangle (bounds.reduced (1.0f), radius, 2.0f);
    }
}
}

juce::Font display (float height)
{
    static const auto font = makeFont (BinaryData::CherryBombOneRegular_ttf, BinaryData::CherryBombOneRegular_ttfSize);
    return font.withPointHeight (height);
}

juce::Font label (float height)
{
    static const auto font = makeFont (BinaryData::MPLUSRounded1cBold_ttf, BinaryData::MPLUSRounded1cBold_ttfSize);
    return font.withPointHeight (height);
}

juce::Font strong (float height)
{
    static const auto font = makeFont (BinaryData::MPLUSRounded1cExtraBold_ttf, BinaryData::MPLUSRounded1cExtraBold_ttfSize);
    return font.withPointHeight (height);
}

LookAndFeel::LookAndFeel()
{
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, ink);
    setColour (juce::PopupMenu::backgroundColourId, white);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::headerTextColourId, deepPink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, background);
    setColour (juce::PopupMenu::highlightedTextColourId, ink);
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox&) { return strong (15.0f); }
juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int) { return label (14.0f); }
juce::Font LookAndFeel::getPopupMenuFont() { return label (14.0f); }

void LookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    drawPill (g, juce::Rectangle<int> (width, height).toFloat(), box.isMouseOver (true) && box.isEnabled(), box.hasKeyboardFocus (true));
}

void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& text)
{
    const auto* stepBox = dynamic_cast<StepBox*> (&box);
    text.setBounds ((stepBox != nullptr ? stepBox->row() : box.getLocalBounds()).reduced (StepBox::chevronWidth, 0));
    text.setFont (stepBox != nullptr ? stepBox->font() : getComboBoxFont (box));
    text.setBorderSize ({});
}

void LookAndFeel::drawComboBoxTextWhenNothingSelected (juce::Graphics& g, juce::ComboBox& box, juce::Label& text)
{
    g.setColour (grey);
    g.setFont (text.getFont());
    g.drawText (box.getTextWhenNothingSelected(), text.getBounds(), juce::Justification::centred);
}

// The standard menu squeezes icons into a small square. Pattern curves need the width to be readable.
void LookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                                     bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcut,
                                     const juce::Drawable* icon, const juce::Colour* colour)
{
    if (icon == nullptr)
        return LookAndFeel_V4::drawPopupMenuItem (g, area, isSeparator, isActive, isHighlighted, isTicked, hasSubMenu, text, shortcut, icon, colour);

    if (isHighlighted || isTicked)
    {
        g.setColour (isHighlighted ? background : blush);
        g.fillRect (area);
    }

    auto content = area.reduced (12, 5);
    const auto curve = content.removeFromRight (juce::jmax (40, content.getWidth() * 45 / 100)).toFloat();
    icon->drawWithin (g, curve, juce::RectanglePlacement::stretchToFit, 1.0f);
    g.setColour (isTicked ? deepPink : ink);
    g.setFont (getPopupMenuFont());
    g.drawText (text, content, juce::Justification::centredLeft);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool highlighted, bool)
{
    drawPill (g, button.getLocalBounds().toFloat(), highlighted && button.isEnabled(), button.hasKeyboardFocus (true));
}
}
