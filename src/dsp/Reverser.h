#pragma once

#include "DelayLine.h"

#include <array>

namespace dicefx
{
// Plays the most recent slice of audio backwards. Reading faster or slower shifts the pitch, like tape.
class Reverser
{
public:
    void prepare (double sampleRate, double maxSliceSeconds, double maxSpeed);
    void clear() noexcept;

    // Starts a new slice at the current sample. A change of length or speed only ever takes effect here.
    void startSlice (double lengthInSamples, double speed) noexcept;

    std::array<float, 2> process (float left, float right) noexcept;

private:
    struct Head
    {
        double age = 0.0, speed = 1.0;
        bool active = false;
    };

    std::array<float, 2> read (const Head&) const noexcept;

    std::array<DelayLine, 2> lines;
    Head current, previous, queued;
    double sampleRate = 44100.0;
    int fadeLength = 1, queuedFadeLength = 1, fadePosition = 0;
};
}
