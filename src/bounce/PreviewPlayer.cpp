#include "PreviewPlayer.h"

namespace revrev
{
namespace
{
constexpr double fadeSeconds = 0.01;

float sampleAt (const juce::AudioBuffer<float>& audio, int channel, int index) noexcept
{
    return index >= 0 && index < audio.getNumSamples() ? audio.getReadPointer (channel)[index] : 0.0f;
}

// Cubic interpolation. Exact when the position is a whole sample.
float interpolate (const juce::AudioBuffer<float>& audio, int channel, double position) noexcept
{
    const auto index = static_cast<int> (std::floor (position));
    const auto t = static_cast<float> (position - index);
    const auto a = sampleAt (audio, channel, index - 1), b = sampleAt (audio, channel, index);
    const auto c = sampleAt (audio, channel, index + 1), d = sampleAt (audio, channel, index + 2);
    return b + 0.5f * t * (c - a + t * (2.0f * a - 5.0f * b + 4.0f * c - d + t * (3.0f * (b - c) + d - a)));
}
}

void PreviewPlayer::prepare (double sampleRate)
{
    outputRate = sampleRate;
    safety.prepare (sampleRate);
    gain.reset (sampleRate, fadeSeconds);
    originalGain.reset (sampleRate, fadeSeconds);
    swap.reset (sampleRate, fadeSeconds);
    gain.setCurrentAndTargetValue (0.0f);
    originalGain.setCurrentAndTargetValue (isBoth() ? 1.0f : 0.0f);
    swap.setCurrentAndTargetValue (1.0f);
}

void PreviewPlayer::setSound (std::shared_ptr<const Reverse> sound)
{
    const juce::SpinLock::ScopedLockType scoped (lock);
    std::swap (pending, sound);
    hasPending = true;
}

void PreviewPlayer::collectGarbage()
{
    std::shared_ptr<const Reverse> garbage;
    const juce::SpinLock::ScopedLockType scoped (lock);
    std::swap (garbage, retired);
}

void PreviewPlayer::start()
{
    const juce::SpinLock::ScopedLockType scoped (lock);
    rewind = true;
    playing = true;
}

float PreviewPlayer::read (const Reverse& sound, int channel, double position, float originalGain) noexcept
{
    const auto reverse = interpolate (sound.audio, channel, position);
    return originalGain > 0.0f ? reverse + originalGain * interpolate (sound.source->audio, channel, position - sound.leadSamples) : reverse;
}

void PreviewPlayer::process (juce::AudioBuffer<float>& output) noexcept
{
    const juce::SpinLock::ScopedTryLockType scoped (lock);

    if (! scoped.isLocked())
        return;

    if (hasPending && fading == nullptr && retired == nullptr)
    {
        const auto sameClip = current != nullptr && pending != nullptr && current->source == pending->source;
        std::swap (fading, current);
        std::swap (current, pending);
        hasPending = false;
        fadingPosition = position;

        // The lead can change length, so keep the place relative to the original.
        position = sameClip ? juce::jmax (0.0, position + current->leadSamples - fading->leadSamples) : 0.0;
        swap.setCurrentAndTargetValue (0.0f);
        swap.setTargetValue (1.0f);
    }

    if (rewind)
    {
        position = 0.0;
        rewind = false;
    }

    gain.setTargetValue (playing && current != nullptr ? 1.0f : 0.0f);
    originalGain.setTargetValue (both ? 1.0f : 0.0f);

    if (gain.isSmoothing() || gain.getTargetValue() > 0.0f)
    {
        const auto channels = juce::jmin (2, output.getNumChannels());
        const auto step = current != nullptr ? current->source->sampleRate / outputRate : 1.0;
        const auto fadingStep = fading != nullptr ? fading->source->sampleRate / outputRate : 1.0;

        for (int i = 0; i < output.getNumSamples(); ++i)
        {
            const auto level = gain.getNextValue(), withOriginal = originalGain.getNextValue(), fresh = swap.getNextValue();
            std::array<float, 2> sound {};

            for (int c = 0; c < 2; ++c)
            {
                auto& value = sound[static_cast<size_t> (c)];

                if (current != nullptr)
                    value = fresh * read (*current, c, position, withOriginal);

                if (fading != nullptr && fresh < 1.0f)
                    value += (1.0f - fresh) * read (*fading, c, fadingPosition, withOriginal);
            }

            if (channels == 1)
                sound[0] = 0.5f * (sound[0] + sound[1]);

            for (int c = 0; c < channels; ++c)
                output.setSample (c, i, (1.0f - level) * output.getSample (c, i) + level * sound[static_cast<size_t> (c)]);

            position += step;
            fadingPosition += fadingStep;
        }

        if (current != nullptr)
        {
            shownSeconds = position / current->source->sampleRate;

            if (position >= current->audio.getNumSamples())
                playing = false;
        }

        // Adding the original to its swell can go over full scale.
        juce::ignoreUnused (safety.process (output.getArrayOfWritePointers(), channels, output.getNumSamples()));
    }
    else
    {
        swap.setCurrentAndTargetValue (1.0f);
        originalGain.setCurrentAndTargetValue (originalGain.getTargetValue());
    }

    if (fading != nullptr && ! swap.isSmoothing() && retired == nullptr)
        std::swap (retired, fading);
}
}
