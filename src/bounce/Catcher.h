#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace revrev
{
// Records what comes into the plugin. It starts at the first sound, or on the next bar if the song was already sounding,
// and ends when the song stops, when stop is called or when it is full.
class Catcher
{
public:
    enum class State { idle, waiting, recording, finished };

    // Message thread.
    void arm (double sampleRate, double maxSeconds);
    void stop();
    juce::AudioBuffer<float> take(); // what was recorded, without the silence at its end. Call it once finished
    State getState() const noexcept { return state.load (std::memory_order_acquire); }
    double getSeconds() const noexcept { return recorded.load (std::memory_order_relaxed) / sampleRate; }
    double getSampleRate() const noexcept { return sampleRate; }

    // Audio thread. Never waits and never allocates.
    void capture (const juce::AudioBuffer<float>& input, juce::AudioPlayHead*) noexcept;

private:
    int findStart (const juce::AudioBuffer<float>&, bool playing, juce::Optional<double> quarter, double bpm) noexcept;

    juce::SpinLock lock; // the audio thread only ever tries it
    std::atomic<State> state { State::idle };
    std::atomic<int> recorded { 0 };
    juce::AudioBuffer<float> audio;
    double sampleRate = 44100.0;
    bool firstBlock = true, waitForBar = false, hostPlayed = false;
};
}
