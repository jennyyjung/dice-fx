#include "PluginProcessor.h"
#include "presets/Presets.h"

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_formats/juce_audio_formats.h>

#include <iostream>

using namespace revrev;

// Renders every WAV in ./samples through every factory preset into ./renders. Run it with "[.render]".
TEST_CASE ("render the presets", "[.render]")
{
    const auto folder = juce::File::getCurrentWorkingDirectory();
    const auto target = folder.getChildFile ("renders");
    REQUIRE (target.createDirectory());

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    for (const auto& file : folder.getChildFile ("samples").findChildFiles (juce::File::findFiles, false, "*.wav"))
    {
        const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        REQUIRE (reader != nullptr);

        const auto length = static_cast<int> (reader->lengthInSamples);
        const auto total = length + static_cast<int> (reader->sampleRate * 4.0);
        constexpr int blockSize = 512;

        for (const auto& preset : factoryPresets)
        {
            juce::AudioBuffer<float> audio (2, total);
            audio.clear();
            reader->read (&audio, 0, length, 0, true, true);
            const auto dry = audio.getRMSLevel (0, 0, length);

            PluginProcessor processor;
            presets::applyFactory (processor.parameters, preset);
            processor.setRateAndBufferSizeDetails (reader->sampleRate, blockSize);
            processor.prepareToPlay (reader->sampleRate, blockSize);
            juce::MidiBuffer midi;

            for (int start = 0; start < total; start += blockSize)
            {
                juce::AudioBuffer<float> block (audio.getArrayOfWritePointers(), 2, start, juce::jmin (blockSize, total - start));
                processor.processBlock (block, midi);
            }

            std::cout << file.getFileNameWithoutExtension() << " | " << preset.name << " | level change "
                      << juce::Decibels::gainToDecibels (audio.getRMSLevel (0, 0, length) / dry) << " dB | peak "
                      << juce::Decibels::gainToDecibels (audio.getMagnitude (0, total)) << " dBFS\n";

            const auto output = target.getChildFile (file.getFileNameWithoutExtension() + " - " + preset.name + ".wav");
            output.deleteFile();
            std::unique_ptr<juce::OutputStream> stream = output.createOutputStream();
            const auto writer = juce::WavAudioFormat().createWriterFor (
                stream, juce::AudioFormatWriterOptions {}.withSampleRate (reader->sampleRate).withNumChannels (2).withBitsPerSample (24));
            REQUIRE (writer != nullptr);
            REQUIRE (writer->writeFromAudioSampleBuffer (audio, 0, total));
        }
    }
}
