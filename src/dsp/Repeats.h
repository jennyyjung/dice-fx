#pragma once

#include "DelayLine.h"
#include "SoftClip.h"

#include <array>

namespace dicefx
{
// A feedback echo. The loop is darkened, stripped of DC and soft-clipped, so it can't run away.
class Repeats
{
public:
    void prepare (double sampleRate, double maxDelaySeconds);
    void clear() noexcept;

    // Moves to a new delay time with a short crossfade.
    void setDelay (double delayInSamples) noexcept;

    std::array<float, 2> process (std::array<float, 2> input, float feedback) noexcept;

private:
    struct Channel
    {
        DelayLine line;
        float low = 0.0f, dcInput = 0.0f, dcOutput = 0.0f;
    };

    float protect (Channel&, float) const noexcept;

    std::array<Channel, 2> channels;
    SoftClip clip;
    double delay = 0.0, previousDelay = 0.0;
    int fadeLength = 1, fadePosition = 1;
    float lowCoefficient = 1.0f, dcCoefficient = 0.0f;
};
}
