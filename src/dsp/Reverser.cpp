#include "Reverser.h"

#include <cmath>

namespace revrev
{
namespace
{
constexpr double startAge = 1.0; // leaves room for the interpolator
}

void Reverser::prepare (double newSampleRate, double maxSliceSeconds, double maxSpeed)
{
    sampleRate = newSampleRate;

    // While a slice plays, the write position moves away from it as fast as the read position does.
    const auto reach = (maxSliceSeconds + 2.0 * fadeSeconds) * (1.0 + maxSpeed);

    for (auto& line : lines)
        line.prepare (static_cast<int> (reach * sampleRate) + 8);

    clear();
}

void Reverser::clear() noexcept
{
    for (auto& line : lines)
        line.clear();

    current = previous = queued = {};
    fadePosition = fadeLength = 1;
}

void Reverser::queue (double age, double lengthInSamples, double octaves, bool backwards) noexcept
{
    queued = { startAge + age, octaves, backwards, true };
    queuedFadeLength = std::max (1, static_cast<int> (std::min (fadeSeconds * sampleRate, lengthInSamples * 0.25)));
}

void Reverser::startSlice (double lengthInSamples, double octaves) noexcept { queue (0.0, lengthInSamples, octaves, true); }

void Reverser::startForwards (double lengthInSamples, double octaves, double predelayInSamples) noexcept
{
    // A raised pitch catches up with the present, so it starts further back. That includes the crossfades.
    const auto catchUp = std::max (0.0, std::exp2 (octaves) - 1.0) * (lengthInSamples + 2.0 * fadeSeconds * sampleRate);
    queue (predelayInSamples + catchUp, lengthInSamples, octaves, false);
}

void Reverser::Head::advance (float bend) noexcept
{
    const auto speed = std::exp2 (octaves * bend);
    age = backwards ? age + 1.0 + speed : std::max (startAge, age + 1.0 - speed);
}

std::array<float, 2> Reverser::read (const Head& head) const noexcept
{
    if (! head.active)
        return {};

    return { lines[0].at (head.age), lines[1].at (head.age) };
}

std::array<float, 2> Reverser::process (float left, float right, float bend) noexcept
{
    lines[0].push (left);
    lines[1].push (right);

    // A slice that arrives during a crossfade waits for it to finish, so no head is ever cut off.
    if (queued.active && fadePosition >= fadeLength)
    {
        previous = current;
        current = queued;
        queued.active = false;
        fadeLength = queuedFadeLength;
        fadePosition = 0;
    }

    auto output = read (current);

    if (fadePosition < fadeLength)
    {
        const auto fadeIn = static_cast<float> (++fadePosition) / static_cast<float> (fadeLength);
        const auto old = read (previous);

        for (size_t c = 0; c < 2; ++c)
            output[c] = fadeIn * output[c] + (1.0f - fadeIn) * old[c];

        previous.advance (bend);
    }

    current.advance (bend);
    return output;
}
}
