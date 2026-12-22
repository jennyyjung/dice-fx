#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace dicefx
{
// Tracks the position in quarter notes. Follows the host while it plays, and runs freely when it doesn't.
class BeatClock
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        quarter = 0.0;
        bpm = 120.0;
    }

    void beginBlock (juce::AudioPlayHead* playHead) noexcept
    {
        if (playHead == nullptr)
            return;

        const auto position = playHead->getPosition();

        if (! position.hasValue())
            return;

        if (const auto hostBpm = position->getBpm(); hostBpm.hasValue() && *hostBpm > 0.0)
            bpm = juce::jlimit (20.0, 999.0, *hostBpm);

        if (const auto ppq = position->getPpqPosition(); position->getIsPlaying() && ppq.hasValue() && std::isfinite (*ppq))
            quarter = *ppq;
    }

    void advance() noexcept { quarter += bpm / (60.0 * sampleRate); }
    double getQuarter() const noexcept { return quarter; }
    double getSecondsPerQuarter() const noexcept { return 60.0 / bpm; }
    double getSampleRate() const noexcept { return sampleRate; }

private:
    double sampleRate = 44100.0, quarter = 0.0, bpm = 120.0;
};
}
