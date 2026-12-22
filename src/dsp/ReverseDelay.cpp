#include "ReverseDelay.h"

namespace dicefx
{
namespace
{
constexpr double maxSliceSeconds = 6.0;
constexpr double maxSpeed = 2.0;
constexpr double rampSeconds = 0.03;
}

void ReverseDelay::prepare (double sampleRate, int maxBlockSize)
{
    clock.prepare (sampleRate);
    reverser.prepare (sampleRate, maxSliceSeconds, maxSpeed);
    repeats.prepare (sampleRate, maxSliceSeconds);
    drive.prepare (sampleRate, maxBlockSize);
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    safety.prepare (sampleRate);
    wet.setSize (2, maxBlockSize);
    mix.reset (sampleRate, rampSeconds);
    feedback.reset (sampleRate, rampSeconds);
    lastLength = 0.0;
    started = false;
    fresh = true;
}

void ReverseDelay::clear() noexcept
{
    reverser.clear();
    repeats.clear();
    drive.clear();
    reverb.reset();
    started = false;
}

// At very slow tempos a slice is halved until it fits the buffer, which keeps it on the beat.
double ReverseDelay::sliceQuarters (double wanted) const noexcept
{
    while (wanted * clock.getSecondsPerQuarter() > maxSliceSeconds)
        wanted *= 0.5;

    return wanted;
}

void ReverseDelay::process (juce::AudioBuffer<float>& buffer, const Settings& settings, juce::AudioPlayHead* playHead) noexcept
{
    const auto numChannels = juce::jmin (2, buffer.getNumChannels());

    if (numChannels == 0 || wet.getNumSamples() == 0)
        return;

    clock.beginBlock (playHead);
    mix.setTargetValue (settings.mix);
    feedback.setTargetValue (settings.feedback);
    drive.setAmount (settings.drive);

    juce::Reverb::Parameters room;
    room.roomSize = 0.45f + 0.45f * settings.reverb;
    room.damping = 0.45f;
    room.wetLevel = 0.45f * settings.reverb;
    room.dryLevel = 0.5f * (1.0f - 0.6f * settings.reverb);
    reverb.setParameters (room);

    if (fresh)
    {
        mix.setCurrentAndTargetValue (settings.mix);
        feedback.setCurrentAndTargetValue (settings.feedback);
        fresh = false;
    }

    for (int start = 0; start < buffer.getNumSamples(); start += wet.getNumSamples())
    {
        std::array<float*, 2> channels {};

        for (int c = 0; c < numChannels; ++c)
            channels[static_cast<size_t> (c)] = buffer.getWritePointer (c, start);

        processChunk (channels.data(), numChannels, juce::jmin (wet.getNumSamples(), buffer.getNumSamples() - start), settings);
    }
}

void ReverseDelay::processChunk (float* const* channels, int numChannels, int numSamples, const Settings& settings) noexcept
{
    const auto length = sliceQuarters (settings.quarterNotes);
    const auto lengthInSamples = length * clock.getSecondsPerQuarter() * clock.getSampleRate();
    const auto speed = std::exp2 (settings.semitones / 12.0);
    const auto clean = [] (float x) { return std::isfinite (x) ? x : 0.0f; };

    auto* wetLeft = wet.getWritePointer (0);
    auto* wetRight = wet.getWritePointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        // Slices start on the host's own grid, so they stay on the beat whatever the buffer size.
        const auto slice = std::floor (clock.getQuarter() / length + 1.0e-6);

        if (! started || ! juce::exactlyEqual (slice, lastSlice) || ! juce::exactlyEqual (length, lastLength))
        {
            reverser.startSlice (lengthInSamples, speed);
            started = true;
            lastSlice = slice;
            lastLength = length;
        }

        repeats.setDelay (lengthInSamples);

        const auto left = clean (channels[0][i]);
        const auto right = numChannels > 1 ? clean (channels[1][i]) : left;
        const auto output = repeats.process (reverser.process (left, right), feedback.getNextValue());
        wetLeft[i] = output[0];
        wetRight[i] = output[1];
        clock.advance();
    }

    drive.process (juce::dsp::AudioBlock<float> (wet).getSubBlock (0, static_cast<size_t> (numSamples)));
    reverb.processStereo (wetLeft, wetRight, numSamples);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto amount = mix.getNextValue();

        // At 0 the input is left exactly as it is.
        if (amount <= 0.0f)
            continue;

        const auto angle = amount * juce::MathConstants<float>::halfPi;
        const auto dryGain = amount >= 1.0f ? 0.0f : std::cos (angle);
        const auto wetGain = std::sin (angle);

        for (int c = 0; c < numChannels; ++c)
            channels[c][i] = dryGain * channels[c][i] + wetGain * wet.getSample (c, i);
    }

    if (! safety.process (channels, numChannels, numSamples))
        clear();
}
}
