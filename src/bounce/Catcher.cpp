#include "Catcher.h"

namespace revrev
{
namespace
{
constexpr float soundLevel = 0.003f;   // about -50 dBFS
constexpr float silenceLevel = 0.001f; // -60 dBFS
}

void Catcher::arm (double newSampleRate, double maxSeconds)
{
    juce::AudioBuffer<float> fresh (2, static_cast<int> (newSampleRate * maxSeconds));
    fresh.clear(); // touches the memory now, instead of on the audio thread

    const juce::SpinLock::ScopedLockType scoped (lock);
    std::swap (audio, fresh);
    sampleRate = newSampleRate;
    recorded = 0;
    firstBlock = true;
    waitForBar = hostPlayed = false;
    state.store (State::waiting, std::memory_order_release);
}

void Catcher::stop()
{
    const juce::SpinLock::ScopedLockType scoped (lock);

    if (state == State::waiting)
        state = State::idle;
    else if (state == State::recording)
        state = State::finished;
}

juce::AudioBuffer<float> Catcher::take()
{
    juce::AudioBuffer<float> result;

    {
        const juce::SpinLock::ScopedLockType scoped (lock);
        std::swap (result, audio);
        state = State::idle;
    }

    auto length = juce::jmin (recorded.load(), result.getNumSamples());

    while (length > 0 && result.getMagnitude (length - 1, 1) <= silenceLevel)
        --length;

    result.setSize (2, length, true);
    return result;
}

int Catcher::findStart (const juce::AudioBuffer<float>& input, bool playing, juce::Optional<double> quarter, double bpm) noexcept
{
    const auto numSamples = input.getNumSamples();

    if (firstBlock)
    {
        waitForBar = playing && quarter.hasValue() && input.getMagnitude (0, numSamples) > soundLevel;
        firstBlock = false;
    }

    if (waitForBar && playing && quarter.hasValue())
    {
        const auto quartersLeft = std::ceil (*quarter / 4.0 - 1.0e-6) * 4.0 - *quarter;
        const auto start = juce::jmax (0.0, std::round (quartersLeft * 60.0 * sampleRate / bpm));
        return start < numSamples ? static_cast<int> (start) : -1;
    }

    waitForBar = false;

    for (int i = 0; i < numSamples; ++i)
        for (int c = 0; c < input.getNumChannels(); ++c)
            if (std::abs (input.getSample (c, i)) > soundLevel)
                return i;

    return -1;
}

void Catcher::capture (const juce::AudioBuffer<float>& input, juce::AudioPlayHead* playHead) noexcept
{
    const auto current = getState();

    if ((current != State::waiting && current != State::recording) || input.getNumChannels() == 0 || input.getNumSamples() == 0)
        return;

    const juce::SpinLock::ScopedTryLockType scoped (lock);

    if (! scoped.isLocked() || (state != State::waiting && state != State::recording))
        return;

    const auto position = playHead != nullptr ? playHead->getPosition() : juce::Optional<juce::AudioPlayHead::PositionInfo>();
    const auto playing = position.hasValue() && position->getIsPlaying();
    int start = 0;

    if (state == State::waiting)
    {
        const auto bpm = position.hasValue() ? position->getBpm().orFallback (120.0) : 120.0;
        start = findStart (input, playing, position.hasValue() ? position->getPpqPosition() : juce::Optional<double>(), juce::jmax (1.0, bpm));

        if (start < 0)
            return;

        state.store (State::recording, std::memory_order_release);
    }
    else if (hostPlayed && ! playing)
    {
        state.store (State::finished, std::memory_order_release);
        return;
    }

    hostPlayed = hostPlayed || playing;
    const auto used = recorded.load (std::memory_order_relaxed);
    const auto length = juce::jmin (input.getNumSamples() - start, audio.getNumSamples() - used);

    for (int c = 0; c < 2; ++c)
        audio.copyFrom (c, used, input, juce::jmin (c, input.getNumChannels() - 1), start, length);

    recorded.store (used + length, std::memory_order_relaxed);

    if (used + length == audio.getNumSamples())
        state.store (State::finished, std::memory_order_release);
}
}
