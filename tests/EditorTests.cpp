#include "presets/Presets.h"
#include "ui/PluginEditor.h"

#include <catch2/catch_test_macros.hpp>

using namespace dicefx;

TEST_CASE ("the window keeps its 16:9 shape and its size")
{
    PluginProcessor processor;

    {
        const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
        CHECK (editor->getWidth() == 960);
        CHECK (editor->getHeight() == 540);
        CHECK (editor->isResizable());
        editor->setBoundsConstrained ({ 0, 0, 1280, 500 });
        CHECK (std::abs (editor->getWidth() * 9 - editor->getHeight() * 16) <= 16);
        editor->setSize (1280, 720);
    }

    const std::unique_ptr<juce::AudioProcessorEditor> reopened (processor.createEditor());
    CHECK (reopened->getWidth() == 1280);
}

TEST_CASE ("render the window to a picture", "[.screenshot]")
{
    PluginProcessor processor;
    presets::applyFactory (processor.parameters, factoryPresets[0]);

    processor.parameters.getParameter (ParamID::feedbackOn)->setValueNotifyingHost (0.0f);
    processor.parameters.getParameter (ParamID::driveOn)->setValueNotifyingHost (0.0f);

    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
    juce::FileOutputStream stream (juce::File::getCurrentWorkingDirectory().getChildFile ("dice-fx.png"));
    REQUIRE (stream.openedOk());
    stream.setPosition (0);
    stream.truncate();
    REQUIRE (juce::PNGImageFormat().writeImageToStream (image, stream));
}
