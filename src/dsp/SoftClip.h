#pragma once

#include <algorithm>
#include <cmath>

namespace dicefx
{
// Passes anything below the threshold untouched, then bends smoothly towards the ceiling and never exceeds it.
struct SoftClip
{
    float threshold = 0.7943282f; // -2 dBFS
    float ceiling = 0.8912509f;   // -1 dBFS

    float operator() (float x) const noexcept
    {
        const auto magnitude = std::abs (x);

        if (magnitude <= threshold)
            return x;

        const auto range = ceiling - threshold;
        return std::copysign (std::min (ceiling, threshold + range * std::tanh ((magnitude - threshold) / range)), x);
    }
};
}
