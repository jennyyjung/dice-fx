#pragma once

#include <bit>
#include <cstdint>
#include <vector>

namespace dicefx
{
// A power-of-two ring buffer. Clearing only forgets the contents, so it is instant and safe on the audio thread.
class DelayLine
{
public:
    void prepare (int minimumSamples)
    {
        data.assign (std::bit_ceil (static_cast<uint32_t> (minimumSamples) + 4u), 0.0f);
        clear();
    }

    void clear() noexcept { valid = 0; }

    void push (float sample) noexcept
    {
        position = (position + 1) & mask();
        data[position] = sample;

        if (valid < data.size())
            ++valid;
    }

    // Age 0 is the newest sample.
    float at (int64_t age) const noexcept
    {
        if (age < 0 || age >= static_cast<int64_t> (valid))
            return 0.0f;

        return data[(position - static_cast<uint32_t> (age)) & mask()];
    }

    // Four-point Hermite interpolation. Needs an age of at least 1.
    float at (double age) const noexcept
    {
        const auto whole = static_cast<int64_t> (age);
        const auto t = static_cast<float> (age - static_cast<double> (whole));
        const auto a = at (whole - 1), b = at (whole), c = at (whole + 1), d = at (whole + 2);

        if (t <= 0.0f)
            return b;

        const auto c1 = 0.5f * (c - a);
        const auto c2 = a - 2.5f * b + 2.0f * c - 0.5f * d;
        const auto c3 = 0.5f * (d - a) + 1.5f * (b - c);
        return ((c3 * t + c2) * t + c1) * t + b;
    }

private:
    uint32_t mask() const noexcept { return static_cast<uint32_t> (data.size()) - 1u; }

    std::vector<float> data = std::vector<float> (8, 0.0f);
    uint32_t position = 0;
    size_t valid = 0;
};
}
