#include "PluginProcessor.h"
#include "standalone/LoopPlayer.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

TEST_CASE ("a file loops without a gap")
{
    constexpr int length = 10007;
    constexpr double rate = 44100.0;
    const auto fileChannels = GENERATE (1, 2);

    const juce::TemporaryFile temp (".wav");
    juce::AudioBuffer<float> source (fileChannels, length);

    for (int c = 0; c < fileChannels; ++c)
        for (int i = 0; i < length; ++i)
            source.setSample (c, i, static_cast<float> (i + 1) / (length + 1.0f) * (c == 0 ? 0.5f : -0.5f));

    {
        std::unique_ptr<juce::OutputStream> stream = temp.getFile().createOutputStream();
        const auto writer = juce::WavAudioFormat().createWriterFor (
            stream, juce::AudioFormatWriterOptions {}.withSampleRate (rate).withNumChannels (fileChannels).withBitsPerSample (24));
        REQUIRE (writer != nullptr);
        REQUIRE (writer->writeFromAudioSampleBuffer (source, 0, length));
    }

    revrev::PluginProcessor processor;
    processor.parameters.getParameter (revrev::ParamID::mix)->setValueNotifyingHost (0.0f);
    revrev::LoopPlayer player (processor, nullptr);
    player.prepareToPlay (512, rate);
    REQUIRE (player.load (temp.getFile()));
    player.play();

    juce::AudioBuffer<float> block (2, 512);
    float worst = 0.0f;

    // The transport may fade in its first block, so checking starts at the second.
    for (int b = 0; b < 80; ++b)
    {
        player.getNextAudioBlock (juce::AudioSourceChannelInfo (block));

        for (int c = 0; b > 0 && c < 2; ++c)
            for (int i = 0; i < 512; ++i)
                worst = juce::jmax (worst, std::abs (block.getSample (c, i)
                                                     - source.getSample (juce::jmin (c, fileChannels - 1), (b * 512 + i) % length)));
    }

    CHECK (worst < 1.0e-6f);
}

TEST_CASE ("an unreadable file is refused")
{
    const juce::TemporaryFile temp (".wav");
    REQUIRE (temp.getFile().replaceWithText ("not audio"));
    revrev::PluginProcessor processor;
    revrev::LoopPlayer player (processor, nullptr);
    CHECK_FALSE (player.load (temp.getFile()));
}
