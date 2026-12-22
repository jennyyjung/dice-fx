#include "PluginEditor.h"

#include "../presets/Presets.h"

namespace dicefx
{
namespace
{
constexpr int minWidth = 640;
constexpr int maxWidth = 1920;
constexpr int firstUserId = 1000;
}

PluginEditor::Table::Table (PluginProcessor& processor)
    : state (processor.parameters),
      time (state, ParamID::time, ParamID::timeOn, theme::chipBlue, "Forwards"),
      pitch (state, ParamID::pitch, ParamID::pitchOn, theme::chipOrange),
      drive (state, ParamID::drive, ParamID::driveOn, theme::chipBlack),
      reverb (state, ParamID::reverb, ParamID::reverbOn, theme::chipPurple),
      mix (state, ParamID::mix, ParamID::mixOn),
      feedback (state, ParamID::feedback, ParamID::feedbackOn),
      mixPattern (state, ParamID::mixPattern, ParamID::mixOn, [&processor] { return processor.getBarPosition(); }),
      timePattern (state, ParamID::timePattern, ParamID::timeOn, [&processor] { return processor.getBarPosition(); }),
      pitchPattern (state, ParamID::pitchPattern, ParamID::pitchOn, [&processor] { return processor.getBarPosition(); }),
      feedbackPattern (state, ParamID::feedbackPattern, ParamID::feedbackOn, [&processor] { return processor.getBarPosition(); }),
      drivePattern (state, ParamID::drivePattern, ParamID::driveOn, [&processor] { return processor.getBarPosition(); }),
      reverbPattern (state, ParamID::reverbPattern, ParamID::reverbOn, [&processor] { return processor.getBarPosition(); })
{
    presets.setTextWhenNothingSelected ("Presets");
    presets.setTitle ("Presets");
    presets.onChange = [this] { choosePreset(); };
    save.onClick = [this] { savePreset(); };

    for (auto* child : std::initializer_list<juce::Component*> { &presets, &save, &time, &timePattern, &pitch, &pitchPattern, &mix, &mixPattern,
                                                                  &feedback, &feedbackPattern, &drive, &drivePattern, &reverb, &reverbPattern })
        addAndMakeVisible (child);

    fillPresetList();
    showPresetName();
    startTimerHz (5); // the host can replace the state at any time
    setOpaque (true);
}

void PluginEditor::Table::fillPresetList()
{
    userPresets = presets::findUserPresets();
    presets.clear (juce::dontSendNotification);
    presets.addSectionHeading ("Factory");

    for (size_t i = 0; i < factoryPresets.size(); ++i)
        presets.addItem (factoryPresets[i].name, static_cast<int> (i) + 1);

    if (! userPresets.isEmpty())
        presets.addSectionHeading ("Yours");

    for (int i = 0; i < userPresets.size(); ++i)
        presets.addItem (userPresets[i].getFileNameWithoutExtension(), firstUserId + i);
}

void PluginEditor::Table::showPresetName()
{
    if (const auto name = presets::currentName (state); presets.getText() != name && ! presets.isPopupActive())
        presets.setText (name, juce::dontSendNotification);
}

void PluginEditor::Table::choosePreset()
{
    const auto id = presets.getSelectedId();

    if (id >= firstUserId)
    {
        if (! presets::load (state, userPresets[id - firstUserId]))
            message = juce::NativeMessageBox::showScopedAsync (juce::MessageBoxOptions()
                                                   .withIconType (juce::MessageBoxIconType::WarningIcon)
                                                   .withTitle ("Can't load this preset")
                                                   .withMessage ("The file is missing or damaged. Your current sound hasn't changed.")
                                                   .withButton ("OK", 0),
                                               [] (int) {});
    }
    else if (id > 0)
    {
        presets::applyFactory (state, factoryPresets[static_cast<size_t> (id - 1)]);
    }

    showPresetName();
}

void PluginEditor::Table::savePreset()
{
    const auto folder = presets::userFolder();
    folder.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Save preset", folder.getChildFile ("My preset.dicefx"), "*.dicefx");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe = juce::Component::SafePointer (this)] (const juce::FileChooser& result)
                          {
                              const auto file = result.getResult();

                              if (safe == nullptr || file == juce::File())
                                  return;

                              if (presets::save (safe->state, file.withFileExtension ("dicefx")))
                                  safe->fillPresetList();

                              safe->showPresetName();
                          });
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

    constexpr int width = 200, knobHeight = 166, menuHeight = 36, left = 52, right = designWidth - left - width, middle = designWidth / 2;
    const auto place = [] (juce::Component& control, juce::Component& menu, int x, int y)
    {
        control.setBounds (x, y, width, knobHeight);
        menu.setBounds (x, y + knobHeight + 2, width, menuHeight);
    };

    place (time, timePattern, left, 84);
    place (pitch, pitchPattern, left, 302);
    place (drive, drivePattern, right, 84);
    place (reverb, reverbPattern, right, 302);

    mix.setBounds (middle - 150, 82, 300, 284);
    mixPattern.setBounds (middle - width / 2, 368, width, menuHeight);
    feedback.setBounds (middle - 224, 418, 426, 44);
    feedbackPattern.setBounds (middle - width / 2, 470, width, menuHeight);
}

PluginEditor::PluginEditor (PluginProcessor& processorToEdit)
    : AudioProcessorEditor (processorToEdit), owner (processorToEdit), table (processorToEdit)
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
