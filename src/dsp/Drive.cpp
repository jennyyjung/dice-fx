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

void Drive::prepare (double sampleRate, int maxBlockSize)
{
    oversampling.initProcessing (static_cast<size_t> (maxBlockSize));
    oversampling.reset();
    smoothed.reset (sampleRate, 0.03);
    smoothed.setCurrentAndTargetValue (smoothed.getTargetValue());
}

void Drive::process (juce::dsp::AudioBlock<float> block) noexcept
{
    auto up = oversampling.processSamplesUp (block);
    constexpr size_t factor = 1u << stages;
    Shape shape (smoothed.getCurrentValue());

    for (size_t i = 0; i < block.getNumSamples(); ++i)
    {
        if (smoothed.isSmoothing())
            shape = Shape (smoothed.getNextValue());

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
