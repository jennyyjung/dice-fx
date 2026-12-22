#pragma once

#include "BeatClock.h"
#include "Drive.h"
#include "Repeats.h"
#include "Reverser.h"
#include "SafetyStage.h"

namespace dicefx
{
struct Settings
{
    float mix = 0.5f;
    double quarterNotes = 1.0;
    int semitones = 0;
    float feedback = 0.0f, drive = 0.0f, reverb = 0.0f;
};

// Input -> Reverser (with pitch) -> Repeats -> Drive -> Reverb -> Dry/Wet -> SafetyStage
class ReverseDelay
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void process (juce::AudioBuffer<float>&, const Settings&, juce::AudioPlayHead*) noexcept;

    // How long the sound takes to fall by 60 dB after the input stops. Safe to call from any thread.
    double getTailSeconds (const Settings&) const noexcept;

private:
    void clear() noexcept;
    void processChunk (float* const* channels, int numChannels, int numSamples, const Settings&) noexcept;
    static double sliceQuarters (double wanted, double secondsPerQuarter) noexcept;

    BeatClock clock;
    Reverser reverser;
    Repeats repeats;
    Drive drive;
    juce::Reverb reverb;
    SafetyStage safety;

    juce::AudioBuffer<float> wet;
    juce::SmoothedValue<float> mix, feedback;
    std::atomic<double> lastSecondsPerQuarter { 0.5 };
    double lastLength = 0.0, lastSlice = 0.0;
    bool started = false, fresh = true;
};
}
