#pragma once

#include "DelayLine.h"

#include <array>

namespace revrev
{
// Plays the most recent slice of audio backwards, or the sound forwards after a predelay. Reading faster or slower shifts the pitch, like tape.
class Reverser
{
public:
    static constexpr double fadeSeconds = 0.02; // how long slices crossfade

    void prepare (double sampleRate, double maxSliceSeconds, double maxSpeed);
    void clear() noexcept;

    // Starts a new slice at the current sample. A change of length or interval only ever takes effect here.
    void startSlice (double lengthInSamples, double octaves) noexcept;

    // The same, but forwards. At the original pitch, one slice carries on seamlessly from the one before.
    void startForwards (double lengthInSamples, double octaves, double predelayInSamples) noexcept;

    // bend moves the pitch between the original (0) and the slice's own interval (1).
    std::array<float, 2> process (float left, float right, float bend) noexcept;

private:
    struct Head
    {
        double age = 0.0, octaves = 0.0;
        bool backwards = true, active = false;

        void advance (float bend) noexcept;
    };

    void queue (double age, double lengthInSamples, double octaves, bool backwards) noexcept;
    std::array<float, 2> read (const Head&) const noexcept;

    std::array<DelayLine, 2> lines;
    Head current, previous, queued;
    double sampleRate = 44100.0;
    int fadeLength = 1, queuedFadeLength = 1, fadePosition = 0;
};
}
