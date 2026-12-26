#include "AllocationDetector.h"
#include "PluginProcessor.h"
#include "presets/Presets.h"
#include "ui/PluginEditor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <set>

using namespace revrev;

namespace
{
constexpr double rate = 48000.0;
constexpr int beat = 24000; // at 120 BPM

// The first letters of the modules, such as TPFDR.
constexpr Order spell (const char (&letters)[6])
{
    Order order {};
    for (size_t i = 0; i < order.size(); ++i)
        order[i] = letters[i] == 'T' ? Module::time : letters[i] == 'P' ? Module::pitch : letters[i] == 'F' ? Module::feedback : letters[i] == 'D' ? Module::drive : Module::reverb;

    return order;
}

using Sound = std::function<float (int)>;

Sound sine (double frequency, float level = 0.3f)
{
    return [=] (int i) { return level * juce::jmin (1.0f, static_cast<float> (i) / 48000.0f) * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * frequency * i / rate)); };
}

// Plays without a host, so the clock runs freely at 120 BPM. beforeBlock can change the settings on the way.
std::vector<float> play (Settings settings, double seconds, const Sound& sound, int blockSize = 256, const std::function<void (Settings&, int)>& beforeBlock = {})
{
    ReverseDelay engine;
    engine.prepare (rate, blockSize);
    std::vector<float> output;
    juce::AudioBuffer<float> block (2, blockSize);

    for (int start = 0; start < static_cast<int> (seconds * rate); start += blockSize)
    {
        if (beforeBlock)
            beforeBlock (settings, start);

        for (int i = 0; i < blockSize; ++i)
            for (int c = 0; c < 2; ++c)
                block.setSample (c, i, sound (start + i));

        engine.process (block, settings, nullptr);
        output.insert (output.end(), block.getReadPointer (0), block.getReadPointer (0) + blockSize);
    }

    return output;
}

float sharpestBend (const std::vector<float>& audio, size_t from)
{
    auto sharpest = 0.0f;
    for (auto i = from; i < audio.size(); ++i)
        sharpest = juce::jmax (sharpest, std::abs (audio[i] - 2.0f * audio[i - 1] + audio[i - 2]));

    return sharpest;
}

double difference (const std::vector<float>& a, const std::vector<float>& b, size_t from)
{
    auto sum = 0.0;
    for (auto i = from; i < a.size(); ++i)
        sum += std::pow (static_cast<double> (a[i] - b[i]), 2.0);

    return std::sqrt (sum / static_cast<double> (a.size() - from));
}

// A window whose blocks can be dragged like a mouse would, one frame at a time.
struct Window
{
    Window()
    {
        editor->setVisible (true);

        for (auto* child : editor->getChildComponent (0)->getChildren())
            if (auto* found = dynamic_cast<ModuleRow*> (child))
                row = found;

        REQUIRE (row != nullptr);
        for (auto* child : row->getChildren())
            if (auto* card = dynamic_cast<ModuleCard*> (child))
                cards.push_back (card); // before any drag they are in the order of their switches
    }

    float x (size_t card) const { return row->getLocalPoint (cards[card], juce::Point<float>()).x; }
    float y (size_t card) const { return row->getLocalPoint (cards[card], juce::Point<float>()).y; }
    static float slot (int index) { return static_cast<float> (ModuleRow::slotBounds (index).getX()); }
    int order() const { return juce::roundToInt (processor.parameters.getRawParameterValue (ParamID::order)->load()); }

    juce::MouseEvent mouseAt (float mouseX) const
    {
        const auto now = juce::Time::getCurrentTime();
        const juce::Point<float> position { mouseX, startY }, start { startX, startY };
        return { juce::Desktop::getInstance().getMainMouseSource(), part->getLocalPoint (row, position), juce::ModifierKeys::leftButtonModifier,
                 juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation, juce::MouseInputSource::defaultRotation,
                 juce::MouseInputSource::defaultTiltX, juce::MouseInputSource::defaultTiltY, part, part, now, part->getLocalPoint (row, start), now, 1, position != start };
    }

    // Presses whatever is at this point of a card.
    void press (size_t card, float dx = 30.0f, float dy = 25.0f)
    {
        startX = x (card) + dx;
        startY = y (card) + dy;
        part = row->getComponentAt (juce::Point<float> (startX, startY));
        REQUIRE (part != nullptr);
        send ([] (auto& target, const auto& event) { target.mouseDown (event); }, startX);
    }

    void moveTo (float mouseX) { send ([] (auto& target, const auto& event) { target.mouseDrag (event); }, mouseX); }
    void release (float mouseX) { send ([] (auto& target, const auto& event) { target.mouseUp (event); }, mouseX); }

    void drag (size_t card, float distance, float dx = 30.0f, float dy = 25.0f)
    {
        press (card, dx, dy);
        constexpr int steps = 20;

        for (int i = 1; i <= steps; ++i)
        {
            moveTo (startX + distance * static_cast<float> (i) / steps);
            row->advance (1.0 / 60.0);
        }

        release (startX + distance);
    }

    void settle()
    {
        for (int i = 0; i < 120; ++i)
            row->advance (1.0 / 60.0);
    }

    template <typename Send>
    void send (Send&& call, float mouseX)
    {
        const auto event = mouseAt (mouseX);
        call (*part, event);
        call (*row, event);
    }

    PluginProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor { processor.createEditor() };
    ModuleRow* row = nullptr;
    std::vector<ModuleCard*> cards;
    juce::Component* part = nullptr;
    float startX = 0.0f, startY = 0.0f;
};
}

TEST_CASE ("every order has its own number")
{
    static_assert (orderFromNumber (0) == standardOrder);
    static_assert (orderFromNumber (numOrders - 1) == spell ("RDFPT"));

    std::set<Order> seen;
    for (int number = 0; number < numOrders; ++number)
    {
        const auto order = orderFromNumber (number);
        CHECK (numberFromOrder (order) == number);
        CHECK (seen.insert (order).second);
        CHECK (std::set<Module> (order.begin(), order.end()).size() == order.size());
    }
}

TEST_CASE ("swapping any two neighbours changes the sound")
{
    // With both on Steady, it makes no difference which of Feedback and Reverb comes first.
    const Settings settings { .mix = 1.0f, .quarterNotes = 1.0, .semitones = 7, .feedback = 0.6f, .drive = 0.6f, .reverb = 0.6f, .patterns = { .reverb = 5 } };
    const auto first = GENERATE (range (0, 4));
    const auto sound = [tone = sine (300.0)] (int i) { return tone (i) * (i % beat < beat / 3 ? 1.0f : 0.1f); };

    for (const auto number : { 0, 37, 119 })
    {
        auto a = settings, b = settings;
        a.order = b.order = orderFromNumber (number);
        std::swap (b.order[static_cast<size_t> (first)], b.order[static_cast<size_t> (first) + 1]);
        CAPTURE (number, first);
        CHECK (difference (play (a, 4.0, sound), play (b, 4.0, sound), 96000) > 0.004);
    }
}

TEST_CASE ("in every order the sound is safe, has no DC and dies away")
{
    const auto number = GENERATE (range (0, numOrders));
    const Settings settings { .mix = 1.0f, .quarterNotes = 0.25, .semitones = 12, .feedback = maxFeedback, .drive = 1.0f, .reverb = 1.0f, .order = orderFromNumber (number) };
    const auto audio = play (settings, 12.0, [tone = sine (200.0, 1.0f)] (int i) { return i < 96000 ? tone (i) : 0.0f; }, 1024);

    auto peak = 0.0f, late = 0.0f;
    auto sum = 0.0;
    for (size_t i = 0; i < audio.size(); ++i)
    {
        REQUIRE (std::isfinite (audio[i]));
        peak = juce::jmax (peak, std::abs (audio[i]));
        sum += static_cast<double> (audio[i]);
        if (i >= audio.size() - 24000)
            late = juce::jmax (late, std::abs (audio[i]));
    }

    CAPTURE (number, peak, late);
    CHECK (peak > 0.1f);
    CHECK (peak <= 0.8912510f);
    CHECK (late < 0.01f);
    CHECK (std::abs (sum / static_cast<double> (audio.size())) < 0.005);
}

TEST_CASE ("no order depends on the buffer size")
{
    const auto number = GENERATE (3, 24, 47, 66, 95, 119);
    const Settings settings { .mix = 0.7f, .quarterNotes = 0.5, .semitones = 7, .feedback = 0.6f, .drive = 0.4f, .reverb = 0.5f,
                              .patterns = { .pitch = 7, .drive = 1 }, .order = orderFromNumber (number) };
    const auto a = play (settings, 3.0, sine (300.0), 480), b = play (settings, 3.0, sine (300.0), 1200);

    auto worst = 0.0f;
    for (size_t i = 0; i < a.size(); ++i)
        worst = juce::jmax (worst, std::abs (a[i] - b[i]));

    CAPTURE (number, worst);
    CHECK (worst < 1.0e-3f);
}

TEST_CASE ("Pitch keeps its interval wherever it is")
{
    const auto semitones = GENERATE (-12, -5, 0, 7, 12);
    const auto order = GENERATE (spell ("PTFDR"), spell ("TFDRP"));
    const auto audio = play ({ .mix = 1.0f, .quarterNotes = 2.0, .semitones = semitones, .order = order }, 5.0, sine (400.0));

    // The strongest frequency nearby, over two seconds. Joining the pieces adds others, but they are weaker.
    const auto strengthAt = [&] (double frequency)
    {
        auto real = 0.0, imaginary = 0.0;
        for (int i = 0; i < 96000; ++i)
        {
            const auto angle = juce::MathConstants<double>::twoPi * frequency * i / rate;
            const double x = audio[static_cast<size_t> (120000 + i)] * (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / 96000.0));
            real += x * std::cos (angle);
            imaginary += x * std::sin (angle);
        }
        return std::hypot (real, imaginary);
    };

    // The pieces repeat 16 times a second, so the energy sits within 16 Hz of the wanted pitch.
    const auto expected = 400.0 * std::exp2 (semitones / 12.0);
    auto close = 0.0, away = 0.0;
    for (double frequency = 150.0; frequency < 1000.0; frequency += 2.0)
        (std::abs (frequency - expected) <= 17.0 ? close : away) = juce::jmax (std::abs (frequency - expected) <= 17.0 ? close : away, strengthAt (frequency));

    CAPTURE (semitones, close, away);
    CHECK (close > 1.5 * away);
}

TEST_CASE ("moving a module while playing doesn't click, and allocates nothing")
{
    const auto from = GENERATE (0, 24, 119, 57);
    const auto to = GENERATE (0, 6, 96, 118);
    const auto semitones = GENERATE (0, -7);
    CAPTURE (from, to, semitones);

    // Quiet and shifted down, because a loud or a high tone bends sharply by itself. Drive and Reverb blur what a click would look like, so they stay at 0. The signal still goes through them.
    Settings settings { .mix = 1.0f, .quarterNotes = 0.5, .semitones = semitones, .feedback = 0.5f, .order = orderFromNumber (from) };

    const auto moving = play (settings, 6.0, sine (200.0, 0.1f), 256, [&] (Settings& now, int start)
                              { now.order = orderFromNumber (start / 256 / 40 % 2 == 0 ? from : to); });
    CHECK (sharpestBend (moving, 24000) < 0.001f);

    PluginProcessor processor;
    processor.setRateAndBufferSizeDetails (rate, 256);
    processor.prepareToPlay (rate, 256);
    processor.parameters.getParameter (ParamID::mix)->setValueNotifyingHost (1.0f);
    auto* parameter = processor.parameters.getParameter (ParamID::order);
    juce::AudioBuffer<float> block (2, 256);
    juce::MidiBuffer midi;
    int allocations = 0;

    for (int b = 0; b < 40; ++b)
    {
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (static_cast<float> (b / 10 % 2 == 0 ? from : to)));
        block.clear();
        const AllocationDetector detector;
        processor.processBlock (block, midi);
        allocations += detector.count();
    }

    CHECK (allocations == 0);
}

TEST_CASE ("after a move, the sound is that of the new order")
{
    const Settings settings { .mix = 1.0f, .quarterNotes = 0.25, .semitones = 5, .feedback = 0.3f, .drive = 0.5f, .reverb = 0.2f };
    const auto order = orderFromNumber (GENERATE (24, 65, 119));

    // Moved early on, while it is still silent, so that nothing lingers from the old order.
    const auto sound = [tone = sine (300.0)] (int i) { return i < 24000 ? 0.0f : tone (i - 24000); };
    auto fixed = settings;
    fixed.order = order;
    const auto expected = play (fixed, 3.0, sound);
    const auto moved = play (settings, 3.0, sound, 256, [&] (Settings& now, int start) { if (start >= 2560) now.order = order; });
    CHECK (difference (expected, moved, 0) < 1.0e-4);
}

TEST_CASE ("Pitch is heard at once when it moves next to Time in the middle of a slice")
{
    // One-bar slices start at 2 and 4 seconds. The move comes at 2.5.
    const auto audio = play ({ .mix = 1.0f, .quarterNotes = 4.0, .semitones = 12, .order = spell ("TFDRP") }, 3.5, sine (200.0), 256,
                             [] (Settings& now, int start) { if (start >= 120000) now.order = standardOrder; });

    int crossings = 0;
    for (size_t i = 124800; i < 148800; ++i)
        crossings += (audio[i] < 0.0f) != (audio[i + 1] < 0.0f) ? 1 : 0;

    CHECK (std::abs (crossings - 400) <= 4); // half a second at 400 Hz
}

TEST_CASE ("a bounce follows the order, and Pitch before Time leaves no ticks")
{
    const auto semitones = GENERATE (-12, 0, 12);
    CAPTURE (semitones);
    const std::atomic<bool> keepGoing { false };
    auto clip = std::make_shared<Clip>();
    clip->sampleRate = rate;
    clip->audio.setSize (2, 4 * beat);
    for (int i = 0; i < 4 * beat; ++i)
        for (int c = 0; c < 2; ++c)
            clip->audio.setSample (c, i, i % beat < 3000 ? 0.4f * std::exp (static_cast<float> (-(i % beat)) / 1500.0f) * static_cast<float> (std::cos (0.03 * (i % beat))) : 0.0f);

    Settings settings { .mix = 1.0f, .quarterNotes = 1.0, .semitones = semitones, .order = spell ("PTFDR") };
    const auto reverse = renderReverse (clip, settings, 120.0, keepGoing);

    // Every swell sits at the end of its beat, and the middle of each beat is silent.
    for (int quarter = -1; quarter < 3; ++quarter)
    {
        CAPTURE (quarter);
        const auto start = reverse->leadSamples + quarter * beat;
        CHECK (reverse->audio.getMagnitude (start + 1000, beat / 2) < 0.002f);
        CHECK (reverse->audio.getMagnitude (start + beat / 2, beat / 2) > 0.1f);
    }

    settings.order = standardOrder;
    settings.reverb = settings.feedback = 0.5f;
    const auto standard = renderReverse (clip, settings, 120.0, keepGoing);
    settings.order = spell ("RFTPD");
    const auto reordered = renderReverse (clip, settings, 120.0, keepGoing);
    const auto length = juce::jmin (standard->audio.getNumSamples(), reordered->audio.getNumSamples());
    const std::vector<float> a (standard->audio.getReadPointer (0), standard->audio.getReadPointer (0) + length);
    const std::vector<float> b (reordered->audio.getReadPointer (0), reordered->audio.getReadPointer (0) + length);
    CHECK (difference (a, b, 0) > 0.005);
}

TEST_CASE ("dragging a block moves its module, and the others make way")
{
    Window window;
    const auto pitchOfSlots = Window::slot (1) - Window::slot (0);

    // By the name, by the value below the paw, and by the edge.
    const auto [dx, dy] = GENERATE (std::pair { 30.0f, 25.0f }, std::pair { 70.0f, 312.0f }, std::pair { 5.0f, 200.0f });
    window.press (4, dx, dy); // Reverb
    window.moveTo (window.startX - 5.0f);

    // It is under the mouse in every single frame, without lagging or jumping.
    for (float distance = 5.0f; distance <= 4.0f * pitchOfSlots; distance += 9.0f)
    {
        window.moveTo (window.startX - distance);
        window.row->advance (1.0 / 60.0);
        REQUIRE (std::abs (window.x (4) - (Window::slot (4) - distance + 5.0f)) < 0.01f);
    }

    CHECK (window.order() == 0); // nothing changes until it is let go
    CHECK (window.y (4) < window.y (5));
    window.release (window.startX - 4.0f * pitchOfSlots);
    CHECK (orderFromNumber (window.order()) == spell ("RTPFD"));

    window.settle();
    CHECK (juce::exactlyEqual (window.x (4), Window::slot (0)));
    CHECK (juce::exactlyEqual (window.y (4), window.y (5)));
    for (size_t card = 0; card < 4; ++card)
        CHECK (juce::exactlyEqual (window.x (card), Window::slot (static_cast<int> (card) + 1)));

    // No module was switched off by the drag.
    for (const auto* id : ParamID::switches)
        CHECK (window.processor.parameters.getRawParameterValue (id)->load() > 0.5f);

    // Another window on the same plugin shows the same order.
    const std::unique_ptr<juce::AudioProcessorEditor> second (window.processor.createEditor());
    std::vector<std::pair<int, juce::String>> names;
    const std::function<void (juce::Component&)> collect = [&] (juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
        {
            if (auto* slider = dynamic_cast<juce::Slider*> (child))
                names.emplace_back (second->getLocalPoint (slider, juce::Point<int>()).x, slider->getTitle());
            collect (*child);
        }
    };
    collect (*second);
    std::sort (names.begin(), names.end());
    juce::StringArray shown;
    for (const auto& [x, name] : names)
        shown.add (name);
    CHECK (shown == juce::StringArray { "Reverb", "Time", "Pitch", "Feedback", "Drive", "Dry/Wet" });
}

TEST_CASE ("Dry/Wet stays at the end")
{
    Window window;
    window.drag (5, -400.0f);
    window.settle();
    CHECK (window.order() == 0);
    CHECK (juce::exactlyEqual (window.x (5), Window::slot (5)));

    // Nothing can be dragged past it, or out of the window.
    window.press (0);
    window.moveTo (window.startX + 5.0f);
    window.moveTo (window.startX + 5000.0f);
    CHECK (window.x (0) < Window::slot (4) + 15.0f);
    window.release (window.startX + 5000.0f);
    window.settle();
    CHECK (orderFromNumber (window.order()) == spell ("PFDRT"));
    CHECK (juce::exactlyEqual (window.x (0), Window::slot (4)));
    CHECK (juce::exactlyEqual (window.x (5), Window::slot (5)));

    window.press (1);
    window.moveTo (window.startX - 5000.0f);
    CHECK (window.x (1) > Window::slot (0) - 15.0f);
    window.release (window.startX - 5000.0f);
}

TEST_CASE ("a paw, a menu, a click and a short drag move no block")
{
    Window window;
    window.drag (1, 300.0f, 70.0f, 200.0f); // the paw's lane
    window.drag (1, 300.0f, 70.0f, 350.0f); // the pattern's curve
    window.drag (1, 40.0f);
    window.settle();
    CHECK (window.order() == 0);
    for (size_t card = 0; card < 6; ++card)
        CHECK (juce::exactlyEqual (window.x (card), Window::slot (static_cast<int> (card))));

    window.press (1);
    window.release (window.startX);
    CHECK (window.processor.parameters.getRawParameterValue (ParamID::pitchOn)->load() < 0.5f);
    CHECK (window.order() == 0);
}

TEST_CASE ("blocks never jump, even when plans change halfway or a frame is late")
{
    Window window;
    const auto step = GENERATE (1.0 / 144.0, 1.0 / 60.0, 1.0 / 30.0, 0.5);
    CAPTURE (step);
    window.press (0);
    window.moveTo (window.startX + 5.0f);
    std::array<float, 6> before {};
    auto fastest = 0.0f;

    for (int i = 0; i < 200; ++i)
    {
        for (size_t card = 1; card < 6; ++card)
            before[card] = window.x (card);

        // Back and forth over the first three slots, turning round every few frames.
        window.moveTo (window.startX + 153.0f + 153.0f * std::sin (static_cast<float> (i) * 0.35f));
        window.row->advance (step);

        for (size_t card = 1; card < 6; ++card)
            fastest = juce::jmax (fastest, std::abs (window.x (card) - before[card]));
    }

    // A whole slot is 153 wide. A spring moves at most stiffness / e of the way per second.
    CHECK (fastest <= 153.0f * 24.0f / juce::MathConstants<float>::euler * static_cast<float> (juce::jmin (0.05, step)) * 1.5f);

    // Another block can be picked up while the first is still on its way.
    window.moveTo (window.startX);
    window.release (window.startX);
    window.row->advance (step);
    window.press (3);
    window.moveTo (window.startX + 5.0f);
    CHECK (window.y (3) <= window.y (5));
    window.release (window.startX + 5.0f);
    window.settle();
    CHECK (window.order() == 0);
}

TEST_CASE ("presets and the host move the blocks too")
{
    Window window;
    auto* parameter = window.processor.parameters.getParameter (ParamID::order);
    parameter->setValueNotifyingHost (1.0f);
    window.settle();
    for (size_t card = 0; card < 5; ++card)
        CHECK (juce::exactlyEqual (window.x (card), Window::slot (4 - static_cast<int> (card))));

    // During a drag the hand wins, and a drag that goes nowhere accepts what the host did.
    window.press (0);
    window.moveTo (window.startX - 20.0f);
    parameter->setValueNotifyingHost (parameter->convertTo0to1 (1.0f));
    CHECK (juce::exactlyEqual (window.x (0), Window::slot (4)));
    window.release (window.startX - 20.0f);
    window.settle();
    CHECK (window.order() == 1);
    CHECK (juce::exactlyEqual (window.x (0), Window::slot (0)));

    presets::applyFactory (window.processor.parameters, factoryPresets[1]);
    window.settle();
    CHECK (window.order() == 0);
    for (size_t card = 0; card < 5; ++card)
        CHECK (juce::exactlyEqual (window.x (card), Window::slot (static_cast<int> (card))));
}

TEST_CASE ("letting go of a dragged block changes the sound of the plugin")
{
    // Drive after Reverb distorts the room as well. Everything goes through the window and the plugin, as in a DAW.
    const auto listen = [] (float distance)
    {
        Window window;
        auto& processor = window.processor;
        for (const auto* id : { ParamID::mix, ParamID::drive, ParamID::reverb })
            processor.parameters.getParameter (id)->setValueNotifyingHost (1.0f);

        window.drag (3, distance); // Drive
        processor.setRateAndBufferSizeDetails (rate, 256);
        processor.prepareToPlay (rate, 256);
        std::vector<float> output;
        juce::AudioBuffer<float> block (2, 256);
        juce::MidiBuffer midi;
        const auto tone = sine (300.0);

        for (int start = 0; start < 4 * static_cast<int> (rate); start += 256)
        {
            for (int i = 0; i < 256; ++i)
                for (int c = 0; c < 2; ++c)
                    block.setSample (c, i, (start + i) % beat < beat / 4 ? tone (start + i) : 0.0f);

            processor.processBlock (block, midi);
            output.insert (output.end(), block.getReadPointer (0), block.getReadPointer (0) + 256);
        }

        return std::pair { window.order(), output };
    };

    const auto [before, standard] = listen (0.0f);
    const auto [after, moved] = listen (Window::slot (1) - Window::slot (0));
    CHECK (orderFromNumber (before) == standardOrder);
    CHECK (orderFromNumber (after) == spell ("TPFRD"));
    CHECK (difference (standard, moved, 96000) > 0.02);
}
