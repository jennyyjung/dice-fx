#pragma once

#include "BeatClock.h"
#include "Drive.h"
#include "Order.h"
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
    Order order = standardOrder;

    // Only for rendering a sound that has been turned around, see ReverseRender.
    bool wetOnly = false;     // leaves out the dry sound. The Dry/Wet pattern still moves the effect
    bool mirrorBars = false;  // reads the patterns from the end of the bar to its start
    double sliceShift = 0.0;  // moves the slices, but not the patterns, by this many quarter notes

    JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wfloat-equal") // the smallest change counts
    bool operator== (const Settings&) const = default;
    JUCE_END_IGNORE_WARNINGS_GCC_LIKE
};

// Each control follows its own pattern: the knob sets the peak, and the pattern moves it below that.
// Input -> the modules, in the chosen order -> Dry/Wet -> SafetyStage
class ReverseDelay
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void process (juce::AudioBuffer<float>&, const Settings&, juce::AudioPlayHead*) noexcept;

    // How long the sound takes to fall by 60 dB after the input stops. Safe to call from any thread.
    double getTailSeconds (const Settings&) const noexcept;

    // The most by which Pitch holds back the sound on its way into Time. Nothing unless Pitch comes before Time.
    static double getPitchLagSeconds (const Settings&, double secondsPerQuarter) noexcept;

    double getBpm() const noexcept { return 60.0 / lastSecondsPerQuarter.load (std::memory_order_relaxed); }

    // Where the patterns are in the bar, from 0 to 1. Safe to call from any thread.
    float getBarPosition() const noexcept { return barPosition.load (std::memory_order_relaxed); }

private:
    enum Lane { mixLane, pitchLane, feedbackLane, driveLane, reverbLane, seamLane, numLanes };

    struct Control
    {
        juce::SmoothedValue<float> knob;
        PatternPlayer pattern;
    };

    void clear() noexcept;
    void processChunk (float* const* channels, int numChannels, int numSamples, const Settings&) noexcept;
    void fillLanes (int numSamples, const Settings&) noexcept;
    void playTime (int numSamples, const Settings&) noexcept;
    void shiftPitch (int numSamples, const Settings&) noexcept;
    void addRepeats (int numSamples, const Settings&) noexcept;
    void addReverb (int numSamples) noexcept;
    int samplesUntilSeamTurns (const Order& wanted) noexcept;
    void fillSeam (int numSamples) noexcept;
    void fadeAtSeam (int numSamples) noexcept;
    static double sliceQuarters (double wanted, double secondsPerQuarter) noexcept;

    BeatClock clock;
    Reverser reverser, shifter; // the second one plays forwards, and is only used while Pitch isn't part of Time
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

    double lastGrain = 0.0, lastGrainLength = 0.0;
    bool shifting = false;

    // A new order starts in a moment of silence between the modules, so that no delay ever records a jump.
    Order order = standardOrder;
    int seamFade = 1, seamPosition = 2; // fades out up to seamFade, then in again up to twice that
};
}
