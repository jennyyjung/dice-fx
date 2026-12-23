#pragma once

#include "SoftClip.h"

namespace revrev
{
// The seatbelt at the end of the chain: invalid-value guard, then limiter, then soft clipper.
// Adds no latency, and leaves anything below -2 dBFS untouched.
class SafetyStage
{
public:
    void prepare (double sampleRate) noexcept;

    // Returns false if it met NaN, infinity or an absurd level. The caller must then clear its effects.
    [[nodiscard]] bool process (float* const* channels, int numChannels, int numSamples) noexcept;

private:
    float nextLimiterGain (float peak) noexcept;

    SoftClip clip;
    float attack = 1.0f, release = 1.0f, reduction = 0.0f;
    float muteGain = 1.0f, muteStep = 1.0f;
    int holdLength = 0, holdRemaining = 0;
};
}
