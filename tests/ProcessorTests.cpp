#include "AllocationDetector.h"
#include "PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

using revrev::PluginProcessor;

namespace
{
juce::AudioBuffer<float> makeNoise (int channels, int samples)
{
    juce::Random random (42);
    juce::AudioBuffer<float> buffer (channels, samples);

    for (int c = 0; c < channels; ++c)
        for (int i = 0; i < samples; ++i)
            buffer.setSample (c, i, random.nextFloat() * 1.2f - 0.6f);

    return buffer;
}

bool identical (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < a.getNumChannels(); ++c)
        if (std::memcmp (a.getReadPointer (c), b.getReadPointer (c), sizeof (float) * static_cast<size_t> (a.getNumSamples())) != 0)
            return false;

    return true;
}
}

TEST_CASE ("the allocation detector works")
{
    const AllocationDetector detector;
    auto* volatile p = new int (1);
    delete p;
    REQUIRE (detector.count() == 2);
}

TEST_CASE ("with Dry/Wet at 0, output matches input and the callback never allocates")
{
    const auto sampleRate = GENERATE (44100.0, 48000.0, 96000.0);
    const auto blockSize = GENERATE (32, 64, 128, 256, 441, 512, 1024, 2048);
    const auto channels = GENERATE (1, 2);
    CAPTURE (sampleRate, blockSize, channels);

    PluginProcessor processor;

    // Everything else is turned up, so this also shows that nothing leaks into the dry signal.
    for (auto* parameter : processor.getParameters())
        parameter->setValueNotifyingHost (1.0f);

    processor.parameters.getParameter (revrev::ParamID::mix)->setValueNotifyingHost (0.0f);
    const auto layout = juce::AudioChannelSet::canonicalChannelSet (channels);
    REQUIRE (processor.setBusesLayout ({ { layout }, { layout } }));
    processor.setRateAndBufferSizeDetails (sampleRate, blockSize);
    processor.prepareToPlay (sampleRate, blockSize);
    REQUIRE (processor.getLatencySamples() == 0);

    const auto input = makeNoise (channels, blockSize * 20);
    auto output = input;
    juce::MidiBuffer midi;
    int allocations = 0;

    for (int start = 0; start < output.getNumSamples(); start += blockSize)
    {
        juce::AudioBuffer<float> block (output.getArrayOfWritePointers(), channels, start, blockSize);
        const AllocationDetector detector;
        processor.processBlock (block, midi);
        allocations += detector.count();
    }

    REQUIRE (identical (input, output));
    REQUIRE (allocations == 0);
}

TEST_CASE ("the host sees exactly eighteen parameters with fixed IDs")
{
    PluginProcessor processor;
    const auto& parameters = processor.getParameters();
    const juce::StringArray expected { "mix", "time", "pitch", "feedback", "drive", "reverb",
                                       "mixPattern", "timePattern", "pitchPattern", "feedbackPattern", "drivePattern", "reverbPattern",
                                       "timeOn", "pitchOn", "feedbackOn", "driveOn", "reverbOn", "order" };
    REQUIRE (parameters.size() == expected.size());

    for (int i = 0; i < parameters.size(); ++i)
    {
        const auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (parameters[i]);
        REQUIRE (parameter != nullptr);
        CHECK (parameter->getParameterID() == expected[i]);
        CHECK (parameter->isAutomatable());
    }

    CHECK (parameters[0]->getText (1.0f, 0) == "100%");
    CHECK (parameters[1]->getText (0.0f, 0) == "1/32");
    CHECK (parameters[2]->getText (1.0f, 0) == "+12 st");
    CHECK (parameters[3]->getText (1.0f, 0) == "85%");
    CHECK (parameters[17]->getText (0.0f, 0) == "Time > Pitch > Feedback > Drive > Reverb");
    CHECK (parameters[17]->getText (1.0f, 0) == "Reverb > Drive > Feedback > Pitch > Time");
}

TEST_CASE ("state survives a save and reload")
{
    PluginProcessor first, second;
    float value = 0.1f;

    for (auto* parameter : first.getParameters())
    {
        value = std::fmod (value + 0.13f, 1.0f);
        parameter->setValueNotifyingHost (parameter->isBoolean() ? std::round (value) : value);
    }

    first.editorWidth = 1280;

    juce::MemoryBlock state;
    first.getStateInformation (state);
    second.setStateInformation (state.getData(), static_cast<int> (state.getSize()));

    for (int i = 0; i < first.getParameters().size(); ++i)
        CHECK (std::abs (first.getParameters()[i]->getValue() - second.getParameters()[i]->getValue()) < 1.0e-6f);

    CHECK (second.editorWidth == 1280);
}

TEST_CASE ("a set saved before patterns, switches and moving existed opens steady, with everything on, in the standard order")
{
    PluginProcessor old, fresh;
    old.getParameters()[0]->setValueNotifyingHost (0.7f);

    auto state = old.parameters.copyState();
    for (const auto* id : revrev::ParamID::patterns)
        state.removeChild (state.getChildWithProperty ("id", id), nullptr);
    for (const auto* id : revrev::ParamID::switches)
        state.removeChild (state.getChildWithProperty ("id", id), nullptr);
    state.removeChild (state.getChildWithProperty ("id", revrev::ParamID::order), nullptr);
    REQUIRE (state.getNumChildren() == static_cast<int> (revrev::ParamID::knobs.size()));

    juce::MemoryBlock data;
    juce::AudioProcessor::copyXmlToBinary (*state.createXml(), data);

    for (const auto* id : revrev::ParamID::patterns)
        fresh.parameters.getParameter (id)->setValueNotifyingHost (1.0f);
    for (const auto* id : revrev::ParamID::switches)
        fresh.parameters.getParameter (id)->setValueNotifyingHost (0.0f);
    fresh.parameters.getParameter (revrev::ParamID::order)->setValueNotifyingHost (1.0f);
    fresh.setStateInformation (data.getData(), static_cast<int> (data.getSize()));

    CHECK (std::abs (fresh.getParameters()[0]->getValue() - 0.7f) < 1.0e-6f);
    for (const auto* id : revrev::ParamID::patterns)
        CHECK (juce::roundToInt (fresh.parameters.getRawParameterValue (id)->load()) == 0);
    for (const auto* id : revrev::ParamID::switches)
        CHECK (fresh.parameters.getRawParameterValue (id)->load() > 0.5f);
    CHECK (juce::roundToInt (fresh.parameters.getRawParameterValue (revrev::ParamID::order)->load()) == 0);
}

TEST_CASE ("a set saved under the name Dice FX still opens")
{
    PluginProcessor processor;
    juce::MemoryBlock data;
    juce::AudioProcessor::copyXmlToBinary (*juce::parseXML (R"(<DiceFX stateVersion="4"><PARAM id="mix" value="0.7"/><PARAM id="mixOn" value="0"/></DiceFX>)"), data);
    processor.setStateInformation (data.getData(), static_cast<int> (data.getSize()));
    CHECK (std::abs (processor.getParameters()[0]->getValue() - 0.7f) < 1.0e-6f);

    // Dry/Wet had a switch then. It is gone, so it can't keep the effect silent.
    processor.prepareToPlay (48000.0, 512);
    auto audio = makeNoise (2, 512);
    const auto input = audio;
    juce::MidiBuffer midi;
    processor.processBlock (audio, midi);
    CHECK_FALSE (identical (audio, input));
}

TEST_CASE ("damaged state is ignored")
{
    PluginProcessor processor;
    processor.getParameters()[0]->setValueNotifyingHost (0.7f);

    const juce::MemoryBlock junk ("not a preset", 12);
    processor.setStateInformation (junk.getData(), static_cast<int> (junk.getSize()));
    processor.setStateInformation (nullptr, 0);

    CHECK (std::abs (processor.getParameters()[0]->getValue() - 0.7f) < 1.0e-6f);
}
