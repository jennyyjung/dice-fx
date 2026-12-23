#include "Repeats.h"

#include <numbers>

namespace revrev
{
namespace
{
constexpr double fadeSeconds = 0.02;
constexpr double toneHz = 7000.0;
constexpr double dcHz = 30.0;
}

void Repeats::prepare (double sampleRate, double maxDelaySeconds)
{
    for (auto& channel : channels)
        channel.line.prepare (static_cast<int> (maxDelaySeconds * sampleRate) + 8);

    fadeLength = std::max (1, static_cast<int> (fadeSeconds * sampleRate));
    lowCoefficient = static_cast<float> (1.0 - std::exp (-2.0 * std::numbers::pi * toneHz / sampleRate));
    dcCoefficient = static_cast<float> (std::exp (-2.0 * std::numbers::pi * dcHz / sampleRate));
    clear();
}

void Repeats::clear() noexcept
{
    for (auto& channel : channels)
    {
        channel.line.clear();
        channel.low = channel.dcInput = channel.dcOutput = 0.0f;
    }

    fadePosition = fadeLength;
}

void Repeats::setDelay (double delayInSamples) noexcept
{
    const auto target = std::max (1.0, std::floor (delayInSamples) - 1.0);

    if (std::abs (target - delay) < 1.0 || fadePosition < fadeLength)
        return;

    previousDelay = delay;
    delay = target;
    fadePosition = previousDelay > 0.0 ? 0 : fadeLength;
}

float Repeats::protect (Channel& channel, float x) const noexcept
{
    channel.low += lowCoefficient * (x - channel.low);

    const auto gain = 0.5f * (1.0f + dcCoefficient);
    channel.dcOutput = gain * (channel.low - channel.dcInput) + dcCoefficient * channel.dcOutput;
    channel.dcInput = channel.low;

    return clip (channel.dcOutput);
}

std::array<float, 2> Repeats::process (std::array<float, 2> input, float feedback) noexcept
{
    const auto fading = fadePosition < fadeLength;
    const auto fadeIn = fading ? static_cast<float> (++fadePosition) / static_cast<float> (fadeLength) : 1.0f;

    for (size_t c = 0; c < 2; ++c)
    {
        auto& channel = channels[c];
        auto echo = channel.line.at (static_cast<int64_t> (delay));

        if (fading)
            echo = fadeIn * echo + (1.0f - fadeIn) * channel.line.at (static_cast<int64_t> (previousDelay));

        input[c] += feedback * protect (channel, echo);
        channel.line.push (input[c]);
    }

    return input;
}
}
