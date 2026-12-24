#pragma once

#include "../dsp/SafetyStage.h"
#include "ReverseRender.h"

namespace revrev
{
// Plays a bounce once through the plugin's output, in place of the track. Leaves the output untouched when it isn't playing.
class PreviewPlayer
{
public:
    void prepare (double sampleRate);

    // Message thread.
    void setSound (std::shared_ptr<const Reverse>); // while playing, this crossfades from the previous version
    void collectGarbage();
    void start();
    void stop() noexcept { playing = false; }
    void setBoth (bool shouldAddOriginal) noexcept { both = shouldAddOriginal; }
    bool isPlaying() const noexcept { return playing.load (std::memory_order_relaxed); }
    bool isBoth() const noexcept { return both.load (std::memory_order_relaxed); }
    double getSeconds() const noexcept { return shownSeconds.load (std::memory_order_relaxed); }

    // Audio thread. Never waits, allocates or frees memory.
    void process (juce::AudioBuffer<float>& output) noexcept;

private:
    static float read (const Reverse&, int channel, double position, float originalGain) noexcept;

    juce::SpinLock lock; // the audio thread only ever tries it
    std::shared_ptr<const Reverse> pending, current, fading, retired;
    bool hasPending = false, rewind = false;

    std::atomic<bool> playing { false }, both { false };
    std::atomic<double> shownSeconds { 0.0 };
    juce::SmoothedValue<float> gain, originalGain, swap;
    SafetyStage safety;
    double outputRate = 44100.0, position = 0.0, fadingPosition = 0.0;
};
}
