#include "Theme.h"

#include <BinaryData.h>

namespace dicefx::theme
{
namespace
{
juce::Font makeFont (const char* data, int size, float height)
{
    return juce::Font { juce::FontOptions { juce::Typeface::createSystemTypefaceFor (data, static_cast<size_t> (size)) }.withHeight (height) };
}

void drawPrintedBox (juce::Graphics& g, juce::Rectangle<float> bounds, bool highlighted)
{
    g.setColour (feltEdge.withAlpha (highlighted ? 0.8f : 0.5f));
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (highlighted ? print : printDim);
    g.drawRoundedRectangle (bounds.reduced (0.75f), 6.0f, 1.5f);
}
}

juce::Font display (float height)
{
    static const auto font = makeFont (BinaryData::AlfaSlabOneRegular_ttf, BinaryData::AlfaSlabOneRegular_ttfSize, 16.0f);
    return font.withHeight (height);
}

juce::Font label (float height)
{
    static const auto font = makeFont (BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize, 16.0f);
    return font.withHeight (height);
}

LookAndFeel::LookAndFeel()
{
    setColour (juce::ComboBox::textColourId, print);
    setColour (juce::TextButton::textColourOffId, print);
    setColour (juce::TextButton::textColourOnId, print);
    setColour (juce::PopupMenu::backgroundColourId, feltEdge);
    setColour (juce::PopupMenu::textColourId, print);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, felt);
    setColour (juce::PopupMenu::highlightedTextColourId, ivory);
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox&) { return label (20.0f); }
juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int) { return label (20.0f); }
juce::Font LookAndFeel::getPopupMenuFont() { return label (20.0f); }

void LookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<int> (width, height).toFloat();
    drawPrintedBox (g, bounds, box.isMouseOver (true) && box.isEnabled());

    const auto arrow = bounds.withLeft (bounds.getRight() - 28.0f).withSizeKeepingCentre (10.0f, 6.0f);
    juce::Path path;
    path.addTriangle (arrow.getTopLeft(), arrow.getTopRight(), { arrow.getCentreX(), arrow.getBottom() });
    g.setColour (print.withMultipliedAlpha (box.isEnabled() ? 1.0f : 0.5f));
    g.fillPath (path);
}

void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& text)
{
    text.setBounds (box.getLocalBounds().withTrimmedLeft (8).withTrimmedRight (32));
    text.setFont (getComboBoxFont (box));
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool highlighted, bool)
{
    drawPrintedBox (g, button.getLocalBounds().toFloat(), highlighted && button.isEnabled());
}
}
