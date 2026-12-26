#pragma once

#include "BeatClock.h"
#include "Drive.h"
#include "Patterns.h"
#include "Repeats.h"
#include "Reverser.h"
#include "SafetyStage.h"

namespace revrev
{
struct Settings
{
    float mix = 0.5f;
    double quarterNotes = 1.0;
    int semitones = 0;
    float feedback = 0.0f, drive = 0.0f, reverb = 0.0f;
    PatternChoice patterns {};
    bool backwards = true; // off plays the sound forwards after a short predelay. quarterNotes then only sets the echoes
    bool pitchOn = true;   // off returns to the original pitch at once, without waiting for the next slice

    // Only for rendering a sound that has been turned around, see ReverseRender.
    bool wetOnly = false;     // leaves out the dry sound. The Dry/Wet pattern still moves the effect
    bool mirrorBars = false;  // reads the patterns from the end of the bar to its start
    double sliceShift = 0.0;  // moves the slices, but not the patterns, by this many quarter notes

    JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wfloat-equal") // the smallest change counts
    bool operator== (const Settings&) const = default;
    JUCE_END_IGNORE_WARNINGS_GCC_LIKE
};

// Each control follows its own pattern: the knob sets the peak, and the pattern moves it below that.
// Input -> Reverser (with pitch) -> Repeats -> Drive -> Reverb -> Dry/Wet -> SafetyStage
class ReverseDelay
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void process (juce::AudioBuffer<float>&, const Settings&, juce::AudioPlayHead*) noexcept;

    // How long the sound takes to fall by 60 dB after the input stops. Safe to call from any thread.
    double getTailSeconds (const Settings&) const noexcept;

    double getBpm() const noexcept { return 60.0 / lastSecondsPerQuarter.load (std::memory_order_relaxed); }

    // Where the patterns are in the bar, from 0 to 1. Safe to call from any thread.
    float getBarPosition() const noexcept { return barPosition.load (std::memory_order_relaxed); }

private:
    enum Lane { mixLane, driveLane, reverbLane, numLanes };

    struct Control
    {
        juce::SmoothedValue<float> knob;
        PatternPlayer pattern;
    };

    void clear() noexcept;
    void processChunk (float* const* channels, int numChannels, int numSamples, const Settings&) noexcept;
    void addReverb (int numSamples) noexcept;
    static double sliceQuarters (double wanted, double secondsPerQuarter) noexcept;

    BeatClock clock;
    Reverser reverser;
    Repeats repeats;
    Drive saturator;
    juce::Reverb room;
    SafetyStage safety;

    juce::AudioBuffer<float> wet, lanes, beforeReverb;
    Control mix, feedback, drive, reverb;
    PatternPlayer bend;
    std::atomic<float> barPosition { 0.0f };
    std::atomic<double> lastSecondsPerQuarter { 0.5 };
    double lastLength = 0.0, lastSlice = 0.0;
    bool started = false, fresh = true, lastBackwards = true;
};
}
