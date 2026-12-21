#include "PluginEditor.h"

namespace dicefx
{
namespace
{
constexpr int minWidth = 640;
constexpr int maxWidth = 1920;
}

PluginEditor::Table::Table (juce::AudioProcessorValueTreeState& state)
    : stutter (state, ParamID::stutter, theme::chipBlue),
      filter (state, ParamID::filter, theme::chipOrange),
      grit (state, ParamID::grit, theme::chipBlack),
      space (state, ParamID::space, theme::chipPurple),
      lever (state, ParamID::weird)
{
    presets.setTextWhenNothingSelected ("Presets");
    presets.setTextWhenNoChoicesAvailable ("Presets");
    presets.setTitle ("Presets");

    // Rolling arrives in milestone 3 and presets in milestone 4.
    die.setEnabled (false);
    presets.setEnabled (false);
    save.setEnabled (false);

    for (auto* child : std::initializer_list<juce::Component*> { &presets, &save, &stutter, &filter, &die, &lever, &grit, &space })
        addAndMakeVisible (child);

    setOpaque (true);
}

void PluginEditor::Table::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setGradientFill ({ theme::felt, bounds.getCentre(), theme::feltEdge, bounds.getTopLeft(), true });
    g.fillAll();

    g.setColour (theme::printDim);
    g.drawRoundedRectangle (bounds.reduced (12.0f), 26.0f, 2.0f);

    g.setColour (theme::print);
    g.setFont (theme::display (30.0f));
    g.drawText ("Dice FX", juce::Rectangle<int> (40, 26, 220, 40), juce::Justification::centredLeft);
}

void PluginEditor::Table::resized()
{
    presets.setBounds (286, 28, 250, 36);
    save.setBounds (548, 28, 126, 36);

    constexpr int knobWidth = 200, knobHeight = 206, left = 52, top = 88, bottom = 306;
    constexpr int right = designWidth - left - knobWidth;
    stutter.setBounds (left, top, knobWidth, knobHeight);
    filter.setBounds (left, bottom, knobWidth, knobHeight);
    grit.setBounds (right, top, knobWidth, knobHeight);
    space.setBounds (right, bottom, knobWidth, knobHeight);

    die.setBounds (designWidth / 2 - 150, 96, 300, 300);
    lever.setBounds (designWidth / 2 - 200, 436, 400, 48);
}

PluginEditor::PluginEditor (PluginProcessor& processorToEdit)
    : AudioProcessorEditor (processorToEdit), owner (processorToEdit), table (processorToEdit.parameters)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (table);
    table.setBounds (0, 0, designWidth, designHeight);

    const auto heightFor = [] (int width) { return width * designHeight / designWidth; };
    const auto width = juce::jlimit (minWidth, maxWidth, owner.editorWidth.load());

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (designWidth) / designHeight);
    setResizeLimits (minWidth, heightFor (minWidth), maxWidth, heightFor (maxWidth));
    setSize (width, heightFor (width));
}

PluginEditor::~PluginEditor() { setLookAndFeel (nullptr); }

void PluginEditor::resized()
{
    table.setTransform (juce::AffineTransform::scale (static_cast<float> (getWidth()) / designWidth,
                                                      static_cast<float> (getHeight()) / designHeight));
    owner.editorWidth = getWidth();
}
}
