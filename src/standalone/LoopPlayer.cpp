#include "LoopPlayer.h"

namespace revrev
{
namespace
{
constexpr int readAheadSamples = 65536;
constexpr double tempo = 120.0;
}

LoopPlayer::LoopPlayer (juce::AudioProcessor& processorToUse, juce::TimeSliceThread* readAheadThread)
    : processor (processorToUse), thread (readAheadThread)
{
    formats.registerBasicFormats();
    processor.setPlayHead (this);
}

LoopPlayer::~LoopPlayer()
{
    transport.setSource (nullptr);
    processor.setPlayHead (nullptr);
}

bool LoopPlayer::load (const juce::File& file)
{
    auto* reader = formats.createReaderFor (file);

    if (reader == nullptr)
        return false;

    const auto fileRate = reader->sampleRate;
    auto source = std::make_unique<juce::AudioFormatReaderSource> (reader, true);
    source->setLooping (true);

    transport.stop();
    transport.setSource (source.get(), thread != nullptr ? readAheadSamples : 0, thread, fileRate, 2);
    fileSource = std::move (source);
    return true;
}

void LoopPlayer::play() { transport.start(); }
void LoopPlayer::stop() { transport.stop(); }

void LoopPlayer::prepareToPlay (int blockSize, double sampleRate)
{
    currentSampleRate = sampleRate;
    transport.prepareToPlay (blockSize, sampleRate);
    processor.setPlayConfigDetails (2, 2, sampleRate, blockSize);
    processor.prepareToPlay (sampleRate, blockSize);
}

void LoopPlayer::releaseResources()
{
    transport.releaseResources();
    processor.releaseResources();
}

void LoopPlayer::getNextAudioBlock (const juce::AudioSourceChannelInfo& info)
{
    transport.getNextAudioBlock (info);

    std::array<float*, 2> channels {};
    const auto numChannels = juce::jmin (2, info.buffer->getNumChannels());

    for (int i = 0; i < numChannels; ++i)
        channels[static_cast<size_t> (i)] = info.buffer->getWritePointer (i, info.startSample);

    if (numChannels == 2)
    {
        juce::AudioBuffer<float> view (channels.data(), numChannels, info.numSamples);
        const juce::ScopedLock lock (processor.getCallbackLock());
        midi.clear();
        processor.processBlock (view, midi);
    }

    if (transport.isPlaying())
        position += info.numSamples;
}

juce::Optional<juce::AudioPlayHead::PositionInfo> LoopPlayer::getPosition() const
{
    const auto seconds = static_cast<double> (position) / currentSampleRate;

    PositionInfo info;
    info.setBpm (tempo);
    info.setTimeSignature (TimeSignature { 4, 4 });
    info.setTimeInSamples (position);
    info.setTimeInSeconds (seconds);
    info.setPpqPosition (seconds * tempo / 60.0);
    info.setIsPlaying (transport.isPlaying());
    return info;
}
}
