#include "SoundFile.h"

#include <juce_audio_formats/juce_audio_formats.h>

namespace revrev
{
namespace
{
constexpr int attempts = 10, millisecondsBetween = 300;
constexpr double newForSeconds = 60.0;

// A WAV that is still being written, or was never closed, has the wrong sizes in it. JUCE then finds no sound at all.
// This makes a correct copy of its start in memory, from what is really in the file.
std::unique_ptr<juce::InputStream> repairWav (const juce::File& file, double maxSeconds)
{
    const auto isTag = [] (const char* found, const char* wanted) { return std::memcmp (found, wanted, 4) == 0; };
    const auto input = file.createInputStream();
    char tag[4] {};

    if (input == nullptr || input->read (tag, 4) != 4 || ! (isTag (tag, "RIFF") || isTag (tag, "RF64")))
        return {};

    input->skipNextBytes (4);

    if (input->read (tag, 4) != 4 || ! isTag (tag, "WAVE"))
        return {};

    juce::MemoryBlock format;

    while (input->read (tag, 4) == 4)
    {
        const auto length = static_cast<juce::int64> (static_cast<juce::uint32> (input->readInt()));
        const auto available = input->getNumBytesRemaining();

        if (isTag (tag, "data"))
        {
            if (format.getSize() < 16)
                return {};

            const auto* values = static_cast<const char*> (format.getData());
            const auto bytesPerSecond = juce::ByteOrder::littleEndianInt (values + 8);
            const auto bytesPerFrame = juce::ByteOrder::littleEndianShort (values + 12);

            if (bytesPerSecond == 0 || bytesPerFrame == 0)
                return {};

            const auto stated = length > 0 && length <= available ? length : available;
            auto wanted = juce::jmin (stated, static_cast<juce::int64> ((maxSeconds + 1.0) * bytesPerSecond));
            wanted -= wanted % bytesPerFrame;

            if (wanted <= 0)
                return {};

            juce::MemoryBlock whole;
            juce::MemoryOutputStream output (whole, false);
            output.write ("RIFF", 4);
            output.writeInt (static_cast<int> (20 + static_cast<juce::int64> (format.getSize()) + wanted));
            output.write ("WAVEfmt ", 8);
            output.writeInt (static_cast<int> (format.getSize()));
            output.write (format.getData(), format.getSize());
            output.write ("data", 4);
            output.writeInt (static_cast<int> (wanted));
            output.writeFromInputStream (*input, wanted);
            output.flush();
            return std::make_unique<juce::MemoryInputStream> (std::move (whole));
        }

        if (length > available)
            return {};

        const auto next = input->getPosition() + length + (length & 1);

        if (isTag (tag, "fmt ") && length <= 64)
            input->readIntoMemoryBlock (format, static_cast<juce::pointer_sized_int> (length));

        input->setPosition (next);
    }

    return {};
}

std::shared_ptr<const Clip> toClip (juce::AudioFormatReader* reader, const juce::String& name, double maxSeconds)
{
    if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
        return {};

    auto clip = std::make_shared<Clip>();
    const auto length = static_cast<int> (juce::jmin (static_cast<double> (reader->lengthInSamples), maxSeconds * reader->sampleRate));
    clip->name = name;
    clip->sampleRate = reader->sampleRate;
    clip->audio.setSize (2, length);
    clip->wasCut = length < reader->lengthInSamples;

    if (! reader->read (&clip->audio, 0, length, 0, true, true))
        return {};

    if (reader->numChannels == 1)
        clip->audio.copyFrom (1, 0, clip->audio, 0, 0, length);

    clip->peaks = findPeaks (clip->audio, clip->sampleRate);
    return clip;
}
}

juce::File soundFor (const juce::File& file)
{
    return file.hasFileExtension ("asd") ? file.withFileExtension ({}) : file;
}

SoundFile readSound (const juce::File& file, double maxSeconds, const std::function<bool()>& shouldStop)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const auto name = file.getFileNameWithoutExtension();
    const auto isNew = (juce::Time::getCurrentTime() - file.getLastModificationTime()).inSeconds() < newForSeconds;
    juce::int64 lastSize = -1;

    for (int attempt = 0; attempt < attempts && ! shouldStop(); ++attempt)
    {
        if (attempt > 0)
            juce::Thread::sleep (millisecondsBetween);

        if (auto clip = toClip (std::unique_ptr<juce::AudioFormatReader> (formats.createReaderFor (file)).get(), name, maxSeconds))
            return { std::move (clip), {} };

        // The contents can be another format than the name says.
        if (auto stream = file.createInputStream())
            if (auto clip = toClip (std::unique_ptr<juce::AudioFormatReader> (formats.createReaderFor (std::move (stream))).get(), name, maxSeconds))
                return { std::move (clip), {} };

        // While it still grows, a repaired copy would miss the end of the sound.
        const auto size = file.getSize();

        if (! isNew || size == lastSize)
            if (auto stream = repairWav (file, maxSeconds))
                if (auto clip = toClip (std::unique_ptr<juce::AudioFormatReader> (formats.createReaderFor (std::move (stream))).get(), name, maxSeconds))
                    return { std::move (clip), {} };

        lastSize = size;

        if (! isNew)
            break;
    }

    if (! file.existsAsFile())
        return { {}, "That file has moved. Save your Live set and try again." };

    if (file.createInputStream() == nullptr)
        return { {}, "Another app has that file locked. Try again in a moment." };

    if (file.getSize() == 0)
        return { {}, "That file is still empty. Save your Live set and try again." };

    return { {}, "Can't read that " + file.getFileExtension().trimCharactersAtStart (".").toUpperCase() + " file. Try another WAV or AIFF." };
}
}
