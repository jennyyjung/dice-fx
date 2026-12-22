#include "SafetyStage.h"

#include <cmath>

namespace revrev
{
namespace
{
constexpr float absurdLevel = 100.0f; // +40 dBFS
constexpr float negligibleReduction = 1.0e-4f;
}

void SafetyStage::prepare (double sampleRate) noexcept
{
    const auto coefficient = [sampleRate] (double seconds) { return static_cast<float> (1.0 - std::exp (-1.0 / (seconds * sampleRate))); };

    attack = coefficient (0.001);
    release = coefficient (0.1);
    holdLength = static_cast<int> (0.02 * sampleRate);
    muteStep = static_cast<float> (1.0 / (0.02 * sampleRate));
    reduction = 0.0f;
    holdRemaining = 0;
    muteGain = 1.0f;
}

float SafetyStage::nextLimiterGain (float peak) noexcept
{
    const auto wanted = peak > clip.threshold ? 20.0f * std::log10 (peak / clip.threshold) : 0.0f;

    if (wanted > 0.0f && wanted >= reduction)
    {
        reduction += attack * (wanted - reduction);
        holdRemaining = holdLength;
    }
    else if (holdRemaining > 0)
    {
        --holdRemaining;
    }
    else if (reduction > 0.0f)
    {
        reduction += release * (wanted - reduction);

        if (reduction < negligibleReduction)
            reduction = 0.0f;
    }

    return reduction > 0.0f ? std::pow (10.0f, -reduction / 20.0f) : 1.0f;
}

bool SafetyStage::process (float* const* channels, int numChannels, int numSamples) noexcept
{
    auto healthy = true;

    for (int i = 0; i < numSamples; ++i)
    {
        auto peak = 0.0f;
        auto valid = true;

        for (int c = 0; c < numChannels; ++c)
        {
            const auto magnitude = std::abs (channels[c][i]);
            valid = valid && std::isfinite (magnitude) && magnitude < absurdLevel;
            peak = std::max (peak, magnitude);
        }

        if (! valid)
        {
            healthy = false;
            muteGain = 0.0f;
            reduction = 0.0f;

            for (int c = 0; c < numChannels; ++c)
                channels[c][i] = 0.0f;

            continue;
        }

        const auto gain = nextLimiterGain (peak) * muteGain;
        muteGain = std::min (1.0f, muteGain + muteStep);

        for (int c = 0; c < numChannels; ++c)
            channels[c][i] = clip (gain * channels[c][i]);
    }

    return healthy;
}
}
