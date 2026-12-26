#include "PluginProcessor.h"
#include "presets/Presets.h"
#include "ui/PluginEditor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

using namespace revrev;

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

juce::MouseEvent mouseAt (juce::Component& target, juce::Point<float> position, juce::Point<float> start,
                          juce::ModifierKeys keys = juce::ModifierKeys::leftButtonModifier)
{
    const auto now = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), position, keys,
             juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation, juce::MouseInputSource::defaultRotation,
             juce::MouseInputSource::defaultTiltX, juce::MouseInputSource::defaultTiltY, &target, &target, now, start, now, 1, position != start };
}

// Init passes the track through, which would hide what a test listens for.
void makeAudible (PluginProcessor& processor)
{
    for (const auto& [id, value] : { std::pair { ParamID::mix, 0.5f }, { ParamID::feedback, 0.35f }, { ParamID::reverb, 0.2f } })
        processor.parameters.getParameter (id)->setValueNotifyingHost (value);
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
    editor->setSize (width, width * PluginEditor::designHeight / PluginEditor::designWidth);
    editor->setVisible (true);

    std::vector<juce::Slider*> sliders;
    collectSliders (*editor, sliders);
    REQUIRE (sliders.size() == ParamID::knobs.size());

    for (auto* slider : sliders)
    {
        CAPTURE (width, slider->getTitle());
        const auto centre = slider->getLocalBounds().toFloat().getCentre();
        CHECK (editor->getComponentAt (editor->getLocalPoint (slider, centre)) == slider);

        slider->setValue (slider->proportionOfLengthToValue (0.5), juce::sendNotificationSync);
        const auto middle = slider->getValue();
        const juce::Point<float> start { centre.x, static_cast<float> (slider->getPositionOfValue (middle)) };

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

TEST_CASE ("the paws follow the mouse, and come when you press their lane")
{
    PluginProcessor processor;
    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    std::vector<juce::Slider*> sliders;
    collectSliders (*editor, sliders);

    for (auto* slider : sliders)
    {
        CAPTURE (slider->getTitle());
        const auto x = slider->getLocalBounds().toFloat().getCentreX();
        const auto at = [&] (double proportion) { return juce::Point<float> { x, static_cast<float> (slider->getPositionOfValue (slider->proportionOfLengthToValue (proportion))) }; };
        const auto step = juce::jmax (0.02, slider->getInterval() / (slider->getMaximum() - slider->getMinimum()));
        const auto isAt = [&] (double proportion) { return std::abs (slider->valueToProportionOfLength (slider->getValue()) - proportion) <= step; };

        // Higher means more.
        CHECK (at (1.0).y < at (0.0).y);

        slider->setValue (slider->getMinimum(), juce::sendNotificationSync);
        slider->mouseDown (mouseAt (*slider, at (1.0), at (1.0)));
        CHECK (isAt (1.0));
        slider->mouseUp (mouseAt (*slider, at (1.0), at (1.0)));

        // Grabbed off centre, dragged half way down.
        const auto grab = at (1.0).translated (10.0f, 15.0f), release = at (0.5).translated (10.0f, 15.0f);
        slider->mouseDown (mouseAt (*slider, grab, grab));
        CHECK (isAt (1.0));
        slider->mouseDrag (mouseAt (*slider, release, grab));
        CHECK (isAt (0.5));
        slider->mouseUp (mouseAt (*slider, release, grab));
    }

    // The order the sound passes through them.
    std::vector<juce::String> order;
    std::sort (sliders.begin(), sliders.end(), [&] (auto* a, auto* b) { return editor->getLocalPoint (a, juce::Point<int>()).x < editor->getLocalPoint (b, juce::Point<int>()).x; });
    for (auto* slider : sliders)
        order.push_back (slider->getTitle());
    CHECK (order == std::vector<juce::String> { "Time", "Pitch", "Feedback", "Drive", "Reverb", "Dry/Wet" });
}

TEST_CASE ("every control changes the sound")
{
    const auto index = GENERATE (0, 1, 2, 3, 4, 5);
    PluginProcessor low, high;
    makeAudible (low);
    makeAudible (high);
    low.getParameters()[index]->setValueNotifyingHost (0.1f);
    high.getParameters()[index]->setValueNotifyingHost (0.9f);
    const auto a = Player (low).run (750), b = Player (high).run (750);

    auto difference = 0.0;
    for (size_t i = 48000; i < a.size(); ++i)
        difference += std::pow (static_cast<double> (a[i] - b[i]), 2.0);

    CAPTURE (index);
    CHECK (std::sqrt (difference / static_cast<double> (a.size() - 48000)) > 0.02);
}

TEST_CASE ("switching a module off is the same as turning it to nothing")
{
    // Pitch, Feedback, Drive and Reverb. Time is different: it plays forwards, which has its own test.
    const auto index = GENERATE (2, 3, 4, 5);
    PluginProcessor off, atNothing;

    for (auto* processor : { &off, &atNothing })
        for (const auto* id : ParamID::knobs)
            processor->parameters.getParameter (id)->setValueNotifyingHost (0.7f);

    off.parameters.getParameter (ParamID::switches[static_cast<size_t> (index - 1)])->setValueNotifyingHost (0.0f);
    atNothing.parameters.getParameter (ParamID::knobs[static_cast<size_t> (index)])->setValueNotifyingHost (index == 2 ? 0.5f : 0.0f);
    const auto a = Player (off).run (375), b = Player (atNothing).run (375);

    auto worst = 0.0f;
    for (size_t i = 0; i < a.size(); ++i)
        worst = juce::jmax (worst, std::abs (a[i] - b[i]));

    CAPTURE (index, worst);
    CHECK (worst < 1.0e-6f);
}

TEST_CASE ("with Time off, its paw and its pattern change nothing")
{
    std::vector<std::vector<float>> results;

    for (const auto position : { 0.0f, 0.5f, 1.0f })
    {
        PluginProcessor processor;
        makeAudible (processor);
        processor.parameters.getParameter (ParamID::feedback)->setValueNotifyingHost (0.8f);
        processor.parameters.getParameter (ParamID::pitch)->setValueNotifyingHost (0.7f);
        processor.parameters.getParameter (ParamID::timeOn)->setValueNotifyingHost (0.0f);
        processor.parameters.getParameter (ParamID::time)->setValueNotifyingHost (position);
        processor.parameters.getParameter (ParamID::timePattern)->setValueNotifyingHost (position);
        results.push_back (Player (processor).run (750));
    }

    CHECK (results[0] == results[1]);
    CHECK (results[0] == results[2]);
}

TEST_CASE ("turning or switching a control while playing doesn't click")
{
    // The knobs, then the switches.
    const auto index = GENERATE (0, 1, 2, 3, 4, 5, 12, 13, 14, 15, 16);

    // The sharpest bend in the waveform. A click bends far more sharply than the sound around it.
    const auto sharpestBend = [index] (const std::function<float (int)>& position)
    {
        PluginProcessor processor;
        makeAudible (processor);
        processor.parameters.getParameter (ParamID::mix)->setValueNotifyingHost (1.0f);
        processor.parameters.getParameter (ParamID::reverb)->setValueNotifyingHost (index == 16 ? 0.5f : 0.0f);
        processor.parameters.getParameter (ParamID::drive)->setValueNotifyingHost (index == 15 ? 0.3f : 0.0f);
        processor.parameters.getParameter (ParamID::pitch)->setValueNotifyingHost (index == 13 ? 0.8f : 0.5f);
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
    // A switch fades within 20 to 30 ms, which bends the wave a little at both ends. A bare cut would bend it by up to 0.4.
    CHECK (moving < (index < 12 ? still * 1.5f : 0.003f));
}

TEST_CASE ("every pattern menu can be clicked, and picks its pattern")
{
    PluginProcessor processor;
    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    const auto width = GENERATE (640, 960, 1920);
    editor->setSize (width, width * PluginEditor::designHeight / PluginEditor::designWidth);
    editor->setVisible (true);

    std::vector<PatternMenu*> menus;
    auto& chain = *editor->getChildComponent (0);
    for (auto* child : chain.getChildren())
        if (auto* menu = dynamic_cast<PatternMenu*> (child))
            menus.push_back (menu);

    REQUIRE (menus.size() == ParamID::patterns.size());

    for (auto* menu : menus)
    {
        CAPTURE (width, menu->getTitle());
        const auto* hit = editor->getComponentAt (editor->getLocalPoint (menu, menu->getLocalBounds().toFloat().getCentre()));
        CHECK ((hit == menu || menu->isParentOf (hit)));
        CHECK (menu->getNumItems() == static_cast<int> (patterns.size()));

        for (auto* other : chain.getChildren())
            if (other != menu)
                CHECK_FALSE (other->getBounds().intersects (menu->getBounds()));
    }

    for (const auto* id : ParamID::patterns)
    {
        const auto* parameter = processor.parameters.getParameter (id);
        const auto menu = std::find_if (menus.begin(), menus.end(), [&] (auto* m) { return m->getTitle() == parameter->getName (32); });
        REQUIRE (menu != menus.end());
        (*menu)->setSelectedItemIndex (5, juce::sendNotificationSync);
        CHECK (juce::roundToInt (processor.parameters.getRawParameterValue (id)->load()) == 5);
    }
}

TEST_CASE ("one click switches a module off, and the next switches it back on")
{
    PluginProcessor processor;
    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    editor->setVisible (true);
    const auto isOn = [&] (const char* id) { return processor.parameters.getRawParameterValue (id)->load() > 0.5f; };

    std::vector<juce::Slider*> sliders;
    collectSliders (*editor, sliders);

    // Dry/Wet, the first one, has no switch.
    for (size_t i = 1; i < ParamID::knobs.size(); ++i)
    {
        const auto name = processor.parameters.getParameter (ParamID::knobs[i])->getName (32);
        const auto* id = ParamID::switches[i - 1];
        CAPTURE (name);
        const auto slider = std::find_if (sliders.begin(), sliders.end(), [&] (auto* s) { return s->getTitle() == name; });
        REQUIRE (slider != sliders.end());
        auto& module = *(*slider)->getParentComponent();

        // The button, and the name above the paw. A click on the paw itself must not switch anything.
        PowerButton* power = nullptr;
        for (auto* child : module.getChildren())
            if (auto* found = dynamic_cast<PowerButton*> (child))
                power = found;
        REQUIRE (power != nullptr);
        CHECK (editor->getComponentAt (editor->getLocalPoint (power, power->getLocalBounds().toFloat().getCentre())) == power);

        const juce::Point<float> onName { 20.0f, 16.0f };
        CHECK (editor->getComponentAt (editor->getLocalPoint (&module, onName)) == &module);
        const auto value = (*slider)->getValue();
        for (const auto expected : { false, true })
        {
            module.mouseDown (mouseAt (module, onName, onName));
            module.mouseUp (mouseAt (module, onName, onName));
            CHECK (isOn (id) == expected);
        }
        CHECK (juce::exactlyEqual (value, (*slider)->getValue()));

        module.mouseDown (mouseAt (module, onName, onName));
        module.mouseUp (mouseAt (module, onName.translated (0.0f, 40.0f), onName));
        CHECK (isOn (id));

        // Off the middle of the paw, so a paw that jumps to the mouse would show.
        const juce::Point<float> onPaw { (*slider)->getLocalBounds().toFloat().getCentreX(), static_cast<float> ((*slider)->getPositionOfValue (value)) + 20.0f };
        (*slider)->mouseDown (mouseAt (**slider, onPaw, onPaw));
        (*slider)->mouseUp (mouseAt (**slider, onPaw, onPaw));
        CHECK (isOn (id));
        CHECK (juce::exactlyEqual (value, (*slider)->getValue()));

        power->flip();
        CHECK_FALSE (isOn (id));
        power->flip();
        CHECK (isOn (id));
    }
}

TEST_CASE ("chevrons step through every menu and wrap around, and the rest of the menu opens the list")
{
    PluginProcessor processor;
    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    editor->setVisible (true);
    int menus = 0;

    for (auto* child : editor->getChildComponent (0)->getChildren())
    {
        auto* menu = dynamic_cast<StepBox*> (child);
        if (menu == nullptr)
            continue;

        ++menus;
        CAPTURE (menu->getTitle());
        juce::Button *previous = nullptr, *next = nullptr;
        for (auto* part : menu->getChildren())
            if (auto* button = dynamic_cast<juce::Button*> (part))
                (button->getTitle() == "Next" ? next : previous) = button;
        REQUIRE ((previous != nullptr && next != nullptr));

        const auto at = [&] (int x) { return editor->getComponentAt (editor->getLocalPoint (menu, juce::Point<int> (x, menu->row().getCentreY()))); };
        CHECK (at (10) == previous);
        CHECK (at (menu->getWidth() - 10) == next);
        for (const auto x : { StepBox::chevronWidth + 5, menu->getWidth() / 2, menu->getWidth() - StepBox::chevronWidth - 5 })
            CHECK ((at (x) == menu || dynamic_cast<juce::Label*> (at (x)) != nullptr));

        menu->setSelectedItemIndex (0, juce::sendNotificationSync);
        const auto count = menu->getNumItems();
        for (int i = 1; i <= count; ++i)
        {
            next->onClick();
            CHECK (menu->getSelectedItemIndex() == i % count);
        }
        previous->onClick();
        CHECK (menu->getSelectedItemIndex() == count - 1);
    }

    CHECK (menus == 7);
}

TEST_CASE ("the preset chevrons load the preset")
{
    PluginProcessor processor;
    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

    for (auto* child : editor->getChildComponent (0)->getChildren())
        if (auto* menu = dynamic_cast<StepBox*> (child); menu != nullptr && menu->getTitle() == "Presets")
            for (auto* part : menu->getChildren())
                if (auto* button = dynamic_cast<juce::Button*> (part); button != nullptr && button->getTitle() == "Next")
                {
                    // A new plugin sits at the first one, Init.
                    CHECK (menu->getText() == factoryPresets[0].name);

                    for (size_t i = 1; i < factoryPresets.size(); ++i)
                    {
                        button->onClick();
                        CHECK (presets::currentName (processor.parameters) == factoryPresets[i].name);
                    }
                }
}

TEST_CASE ("a new plugin is at Init, and lets the track through untouched")
{
    PluginProcessor fresh, chosen;
    presets::applyFactory (chosen.parameters, factoryPresets[2]);
    presets::applyFactory (chosen.parameters, factoryPresets[0]);
    CHECK (presets::currentName (fresh.parameters) == "Init");

    for (int i = 0; i < fresh.getParameters().size(); ++i)
        CHECK (juce::exactlyEqual (fresh.getParameters()[i]->getValue(), chosen.getParameters()[i]->getValue()));

    const auto value = [&] (const char* id) { return fresh.parameters.getRawParameterValue (id)->load(); };
    for (const auto* id : { ParamID::mix, ParamID::pitch, ParamID::feedback, ParamID::drive, ParamID::reverb })
        CHECK (juce::exactlyEqual (value (id), 0.0f));
    CHECK (juce::String (divisions[static_cast<size_t> (value (ParamID::time))].name) == "1/4");

    const auto output = Player (fresh).run (20);
    auto worst = 0.0;
    for (size_t i = 0; i < output.size(); ++i)
        worst = juce::jmax (worst, std::abs (output[i] - 0.4 * std::sin (juce::MathConstants<double>::twoPi * 200.0 * static_cast<double> (i) / 48000.0)));
    CHECK (worst < 1.0e-6);
}

TEST_CASE ("a right click anywhere on a module solos it, and another brings the rest back")
{
    PluginProcessor processor;
    presets::applyFactory (processor.parameters, factoryPresets[1]);
    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    editor->setVisible (true);
    auto& chain = *editor->getChildComponent (0);

    const auto on = [&]
    {
        juce::String result;
        for (const auto* id : ParamID::switches)
            result << (processor.parameters.getRawParameterValue (id)->load() > 0.5f ? '1' : '0');
        return result;
    };

    juce::Array<float> before;
    for (const auto* id : ParamID::knobs)
        before.add (processor.parameters.getRawParameterValue (id)->load());

    // On a Mac, Control and a click is a right click too.
    const auto keys = GENERATE (static_cast<int> (juce::ModifierKeys::rightButtonModifier),
                                static_cast<int> (juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::popupMenuClickModifier));

    // Clicks what is really there, and passes it on to the window like JUCE does.
    const auto rightClick = [&] (int card, int x, int y)
    {
        const auto place = juce::Point<int> { 26 + card * 153 + x, 117 + y };
        auto* target = chain.getComponentAt (place);
        REQUIRE (target != nullptr);
        const auto local = target->getLocalPoint (&chain, place).toFloat();
        const auto event = mouseAt (*target, local, local, keys);
        target->mouseDown (event);
        if (target != &chain)
            chain.mouseDown (event);
        target->mouseUp (event);
    };

    // The name, the switch, the paw's lane, the value, the curve, a chevron, and the edge of the card.
    for (const auto& [x, y] : { std::pair { 30, 25 }, { 118, 27 }, { 70, 80 }, { 70, 310 }, { 70, 345 }, { 20, 380 }, { 4, 200 } })
    {
        CAPTURE (x, y);
        rightClick (4, x, y);
        CHECK (on() == "00001");
        rightClick (1, x, y);
        CHECK (on() == "01000");
        rightClick (1, x, y);
        CHECK (on() == "11111");
        rightClick (5, x, y); // Dry/Wet has no switch
        CHECK (on() == "11111");
    }

    // A module that was off before goes back to off.
    processor.parameters.getParameter (ParamID::driveOn)->setValueNotifyingHost (0.0f);
    rightClick (3, 30, 25);
    CHECK (on() == "00010");
    rightClick (3, 30, 25);
    CHECK (on() == "11101");

    for (int i = 0; i < before.size(); ++i)
        CHECK (juce::exactlyEqual (before[i], processor.parameters.getRawParameterValue (ParamID::knobs[static_cast<size_t> (i)])->load()));
    for (const auto* id : { ParamID::timePattern, ParamID::pitchPattern, ParamID::drivePattern })
        CHECK (juce::roundToInt (processor.parameters.getRawParameterValue (id)->load()) == 0);
}
