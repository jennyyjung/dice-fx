#pragma once

#include <array>

namespace revrev
{
// A shape that repeats every bar of 4/4. It moves a control between nothing (0) and where its knob is set (1).
struct Pattern
{
    const char* name;
    float (*shape) (double bar); // bar runs from 0 to 1
};

// Saved Live sets refer to these by position. Only ever add new ones at the end.
extern const std::array<Pattern, 15> patterns;

// Which pattern each module follows, as an index into patterns. 0 leaves the knob alone.
struct PatternChoice
{
    int mix = 0, time = 0, pitch = 0, feedback = 0, drive = 0, reverb = 0;
    bool operator== (const PatternChoice&) const = default;
};

// Plays one pattern, with its corners rounded over a few milliseconds so that steps don't click.
class PatternPlayer
{
public:
    void prepare (double sampleRate) noexcept;
    void snapTo (float value) noexcept { first = second = value; }

    float next (float target) noexcept
    {
        first += coefficient * (target - first);
        second += coefficient * (first - second);
        return second;
    }

private:
    float coefficient = 1.0f, first = 1.0f, second = 1.0f;
};
}
