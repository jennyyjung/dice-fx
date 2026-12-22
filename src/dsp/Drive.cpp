#include "Drive.h"

namespace dicefx
{
namespace
{
constexpr float maxGainDecibels = 36.0f;
constexpr float referenceLevel = 0.13f;

struct Shape
{
    explicit Shape (float amount)
        : gain (juce::Decibels::decibelsToGain (amount * maxGainDecibels)),
          hardness (2.0f + 6.0f * amount * amount),
          blend (juce::jmin (1.0f, amount * 8.0f)),
          makeup (referenceLevel / curve (referenceLevel * gain))
    {
    }

    // Straight at low levels, flat at ±1. A higher hardness makes the corner sharper.
    float curve (float x) const noexcept { return x / std::pow (1.0f + std::pow (std::abs (x), hardness), 1.0f / hardness); }
    float operator() (float x) const noexcept { return x + blend * (makeup * curve (x * gain) - x); }

    float gain, hardness, blend, makeup;
};
}

void Drive::prepare (int maxBlockSize)
{
    oversampling.initProcessing (static_cast<size_t> (maxBlockSize));
    oversampling.reset();
}

void Drive::process (juce::dsp::AudioBlock<float> block, const float* amounts) noexcept
{
    auto up = oversampling.processSamplesUp (block);
    constexpr size_t factor = 1u << stages;
    auto amount = amounts[0];
    Shape shape (amount);

    for (size_t i = 0; i < block.getNumSamples(); ++i)
    {
        if (! juce::exactlyEqual (amounts[i], amount))
        {
            amount = amounts[i];
            shape = Shape (amount);
        }

        for (size_t c = 0; c < up.getNumChannels(); ++c)
        {
            auto* samples = up.getChannelPointer (c) + i * factor;

            for (size_t k = 0; k < factor; ++k)
                samples[k] = shape (samples[k]);
        }
    }

    oversampling.processSamplesDown (block);
}
}
