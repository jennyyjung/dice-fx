#include "PluginEditor.h"

#include "../presets/Presets.h"
#include "Cat.h"

namespace revrev
{
namespace
{
constexpr int minWidth = 640;
constexpr int maxWidth = 1920;
constexpr int firstUserId = 1000;
}

PluginEditor::Chain::Module::Module (PluginProcessor& processor, const char* parameterID, const char* switchID, const char* patternID, const char* textWhenOff)
    : paw (processor.parameters, parameterID, switchID, textWhenOff),
      pattern (processor.parameters, patternID, switchID, [&processor] { return processor.getBarPosition(); })
{
}

PluginEditor::Chain::Chain (PluginProcessor& processor)
    : state (processor.parameters),
      modules { { { processor, ParamID::time, ParamID::timeOn, ParamID::timePattern, "Predelay" },
                  { processor, ParamID::pitch, ParamID::pitchOn, ParamID::pitchPattern },
                  { processor, ParamID::feedback, ParamID::feedbackOn, ParamID::feedbackPattern },
                  { processor, ParamID::drive, ParamID::driveOn, ParamID::drivePattern },
                  { processor, ParamID::reverb, ParamID::reverbOn, ParamID::reverbPattern },
                  { processor, ParamID::mix, nullptr, ParamID::mixPattern } } },
      bounce (processor.bounce)
{
    presets.setTextWhenNothingSelected ("Presets");
    presets.setTitle ("Presets");
    presets.onChange = [this] { choosePreset(); };
    save.onClick = [this] { savePreset(); };

    addAndMakeVisible (presets);
    addAndMakeVisible (save);
    addAndMakeVisible (bounce);

    for (auto& module : modules)
    {
        addAndMakeVisible (module.paw);
        addAndMakeVisible (module.pattern);
        module.paw.addMouseListener (this, true);
        module.pattern.addMouseListener (this, true);
    }

    onBeforeSolo.fill (true);
    fillPresetList();
    showPresetName();
    sway.startTimerHz (20);
    startTimerHz (5); // the host can replace the state at any time
    setOpaque (true);
}

void PluginEditor::Chain::mouseDown (const juce::MouseEvent& event)
{
    if (! event.mods.isPopupMenu())
        return;

    // The switches are in the order of the cards. Dry/Wet comes last and has none, so there is nothing to solo.
    for (size_t i = 0; i < ParamID::switches.size(); ++i)
        if (cardBounds (static_cast<int> (i)).contains (event.getEventRelativeTo (this).getPosition()))
            solo (i);
}

void PluginEditor::Chain::solo (size_t switchIndex)
{
    std::array<bool, ParamID::switches.size()> on {}, only {};
    only[switchIndex] = true;

    for (size_t i = 0; i < on.size(); ++i)
        on[i] = state.getRawParameterValue (ParamID::switches[i])->load() >= 0.5f;

    // Going from one solo to the next keeps what was on before the first.
    if (std::count (on.begin(), on.end(), true) > 1)
        onBeforeSolo = on;

    const auto& wanted = on == only ? onBeforeSolo : only;

    for (size_t i = 0; i < on.size(); ++i)
    {
        if (on[i] == wanted[i])
            continue;

        auto* parameter = state.getParameter (ParamID::switches[i]);
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (wanted[i] ? 1.0f : 0.0f);
        parameter->endChangeGesture();
    }
}

void PluginEditor::Chain::fillPresetList()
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

void PluginEditor::Chain::showPresetName()
{
    if (const auto name = presets::currentName (state); presets.getText() != name && ! presets.isPopupActive())
        presets.setText (name, juce::dontSendNotification);
}

void PluginEditor::Chain::choosePreset()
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

void PluginEditor::Chain::savePreset()
{
    const auto folder = presets::userFolder();
    folder.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Save preset", folder.getChildFile ("My preset.revrev"), "*.revrev");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe = juce::Component::SafePointer (this)] (const juce::FileChooser& result)
                          {
                              const auto file = result.getResult();

                              if (safe == nullptr || file == juce::File())
                                  return;

                              if (presets::save (safe->state, file.withFileExtension ("revrev")))
                                  safe->fillPresetList();

                              safe->showPresetName();
                          });
}

const std::array<PluginEditor::Chain::Cloud, 5> PluginEditor::Chain::clouds { {
    { 258.0f, 50.0f, 0.95f, 11.0f },
    { 545.0f, 42.0f, 0.8f, 9.0f },
    { 112.0f, 94.0f, 0.5f, 13.0f },
    { 510.0f, 95.0f, 0.42f, 12.0f },
    { 806.0f, 91.0f, 0.55f, 10.0f },
} };

juce::Point<float> PluginEditor::Chain::Cloud::position() const
{
    const auto phase = juce::MathConstants<double>::twoPi * (juce::Time::getMillisecondCounterHiRes() / 1000.0 / secondsPerSway) + static_cast<double> (x);
    return { x + 6.0f * static_cast<float> (std::sin (phase)), y + 2.5f * static_cast<float> (std::sin (phase * 0.7)) };
}

juce::Rectangle<int> PluginEditor::Chain::Cloud::reach() const
{
    return juce::Rectangle<float> (126.0f * scale + 14.0f, 74.0f * scale + 8.0f).withCentre ({ x, y - 3.0f * scale }).getSmallestIntegerContainer();
}

juce::Rectangle<int> PluginEditor::Chain::cardBounds (int index)
{
    constexpr int margin = 26, gap = 10, top = 117, width = 143, height = 404;
    return { margin + index * (width + gap), top, width, height };
}

void PluginEditor::Chain::paint (juce::Graphics& g)
{
    g.fillAll (theme::background);

    for (const auto& cloud : clouds)
        if (g.getClipBounds().intersects (cloud.reach()))
            cat::drawCloud (g, cloud.position(), cloud.scale);

    g.setColour (theme::deepSky);
    g.setFont (theme::display (46.0f));
    g.drawText ("RevRev", juce::Rectangle<int> (26, 10, 240, 62), juce::Justification::centredLeft, false);

    // The cat peeks over the third card, which hides its chin.
    if (const juce::Rectangle<int> head (330, 0, 154, 117); g.getClipBounds().intersects (head))
        cat::drawHead (g, { static_cast<float> (cardBounds (2).getCentreX()), 81.0f }, 0.75f);

    g.setColour (theme::white);
    for (int i = 0; i < static_cast<int> (modules.size()); ++i)
        g.fillRoundedRectangle (cardBounds (i).toFloat(), 24.0f);
}

void PluginEditor::Chain::resized()
{
    save.setBounds (812, 26, 122, 38);
    presets.setBounds (618, 26, 184, 38);
    bounce.setBounds (26, 531, 908, 158);

    for (int i = 0; i < static_cast<int> (modules.size()); ++i)
    {
        constexpr int padding = 13, menuHeight = 70;
        auto card = cardBounds (i).withTrimmedTop (8).withTrimmedBottom (8);
        auto& [paw, pattern] = modules[static_cast<size_t> (i)];
        pattern.setBounds (card.removeFromBottom (menuHeight).reduced (padding - PatternMenu::inset, 0));
        paw.setBounds (card.withTrimmedBottom (4).reduced (padding, 0));
    }
}

PluginEditor::PluginEditor (PluginProcessor& processorToEdit)
    : AudioProcessorEditor (processorToEdit), owner (processorToEdit), chain (processorToEdit)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (chain);
    chain.setBounds (0, 0, designWidth, designHeight);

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
    chain.setTransform (juce::AffineTransform::scale (static_cast<float> (getWidth()) / designWidth,
                                                      static_cast<float> (getHeight()) / designHeight));
    owner.editorWidth = getWidth();
}
}
