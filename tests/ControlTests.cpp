#include "PluginProcessor.h"
#include "ui/PluginEditor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

using namespace dicefx;

namespace
{
void collectSliders (juce::Component& parent, std::vector<juce::Slider*>& found)
{
    for (auto* child : parent.getChildren())
    {
        if (auto* slider = dynamic_cast<juce::Slider*> (child))
            found.push_back (slider);

        collectSliders (*child, found);
    }
}

juce::MouseEvent mouseAt (juce::Component& target, juce::Point<float> position, juce::Point<float> start)
{
    const auto now = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), position, juce::ModifierKeys::leftButtonModifier,
             juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation, juce::MouseInputSource::defaultRotation,
             juce::MouseInputSource::defaultTiltX, juce::MouseInputSource::defaultTiltY, &target, &target, now, start, now, 1, position != start };
}

struct Player
{
    explicit Player (PluginProcessor& p) : processor (p)
    {
        processor.setRateAndBufferSizeDetails (48000.0, 256);
        processor.prepareToPlay (48000.0, 256);
    }

    // Plays a steady tone and returns the left output.
    std::vector<float> run (int blocks, const std::function<void (int)>& beforeBlock = {})
    {
        std::vector<float> output;
        juce::AudioBuffer<float> block (2, 256);
        juce::MidiBuffer midi;

        for (int b = 0; b < blocks; ++b)
        {
            if (beforeBlock)
                beforeBlock (b);

            for (int i = 0; i < 256; ++i, ++sample)
                for (int c = 0; c < 2; ++c)
                    block.setSample (c, i, 0.4f * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * 200.0 * sample / 48000.0)));

            processor.processBlock (block, midi);
            output.insert (output.end(), block.getReadPointer (0), block.getReadPointer (0) + 256);
        }

        return output;
    }

    PluginProcessor& processor;
    int sample = 0;
};
}

TEST_CASE ("every control can be grabbed at its middle and dragged both ways")
{
    PluginProcessor processor;
    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    const auto width = GENERATE (640, 960, 1920);
    editor->setSize (width, width * 9 / 16);
    editor->setVisible (true);

    std::vector<juce::Slider*> sliders;
    collectSliders (*editor, sliders);
    REQUIRE (sliders.size() == ParamID::all.size());

    for (auto* slider : sliders)
    {
        CAPTURE (width, slider->getTitle());
        const auto centre = slider->getLocalBounds().toFloat().getCentre();
        CHECK (editor->getComponentAt (editor->getLocalPoint (slider, centre)) == slider);

        slider->setValue (slider->proportionOfLengthToValue (0.5), juce::sendNotificationSync);
        const auto middle = slider->getValue();
        const auto start = slider->isHorizontal() ? juce::Point<float> (static_cast<float> (slider->getPositionOfValue (middle)), centre.y) : centre;

        const auto drag = [&] (juce::Point<float> offset)
        {
            slider->mouseDown (mouseAt (*slider, start, start));
            slider->mouseDrag (mouseAt (*slider, start + offset * 0.5f, start));
            slider->mouseDrag (mouseAt (*slider, start + offset, start));
            slider->mouseUp (mouseAt (*slider, start + offset, start));
            return slider->getValue();
        };

        CHECK (drag ({ 60.0f, -60.0f }) > middle);
        slider->setValue (middle, juce::sendNotificationSync);
        CHECK (drag ({ -60.0f, 60.0f }) < middle);
    }
}

TEST_CASE ("every control changes the sound")
{
    const auto index = GENERATE (0, 1, 2, 3, 4, 5);
    PluginProcessor low, high;
    low.getParameters()[index]->setValueNotifyingHost (0.1f);
    high.getParameters()[index]->setValueNotifyingHost (0.9f);
    const auto a = Player (low).run (750), b = Player (high).run (750);

    auto difference = 0.0;
    for (size_t i = 48000; i < a.size(); ++i)
        difference += std::pow (static_cast<double> (a[i] - b[i]), 2.0);

    CAPTURE (index);
    CHECK (std::sqrt (difference / static_cast<double> (a.size() - 48000)) > 0.02);
}

TEST_CASE ("turning a control while playing doesn't click")
{
    const auto index = GENERATE (0, 1, 2, 3, 4, 5);

    // The sharpest bend in the waveform. A click bends far more sharply than the sound around it.
    const auto sharpestBend = [index] (const std::function<float (int)>& position)
    {
        PluginProcessor processor;
        processor.parameters.getParameter (ParamID::mix)->setValueNotifyingHost (1.0f);
        processor.parameters.getParameter (ParamID::reverb)->setValueNotifyingHost (0.0f);
        auto* parameter = processor.getParameters()[index];
        Player player (processor);
        player.run (375, [&] (int) { parameter->setValueNotifyingHost (position (0)); });
        const auto output = player.run (1500, [&] (int b) { parameter->setValueNotifyingHost (position (b)); });

        auto sharpest = 0.0f;
        for (size_t i = 2; i < output.size(); ++i)
            sharpest = juce::jmax (sharpest, std::abs (output[i] - 2.0f * output[i - 1] + output[i - 2]));

        return sharpest;
    };

    auto still = 0.0f;
    for (const auto fixed : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
        still = juce::jmax (still, sharpestBend ([=] (int) { return fixed; }));

    const auto moving = sharpestBend ([] (int b) { return 0.5f + 0.5f * std::sin (static_cast<float> (b) * 0.05f); });

    CAPTURE (index, still, moving);
    CHECK (moving < still * 1.5f);
}
