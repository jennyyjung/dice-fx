#pragma once

#include "../dsp/ReverseDelay.h"

#include <memory>
#include <vector>

namespace revrev
{
// The original sound, always in stereo.
struct Clip
{
    juce::String name;
    double sampleRate = 44100.0;
    juce::AudioBuffer<float> audio;
    std::vector<float> peaks;
    bool wasCut = false; // the file was longer than a bounce can be
};

// The reverse reverb of a clip. It starts a whole number of bars before the clip does, and lasts a whole number of bars.
struct Reverse
{
    std::shared_ptr<const Clip> source;
    juce::AudioBuffer<float> audio;
    std::vector<float> peaks;
    double bpm = 120.0;
    int leadBars = 0, totalBars = 0;
    int leadSamples = 0; // where the original starts
};

inline constexpr int peaksPerSecond = 100;
std::vector<float> findPeaks (const juce::AudioBuffer<float>&, double sampleRate);

// Turns the clip around, plays it through the effect and turns the result around again, so every swell leads into its sound.
// Returns nothing if shouldStop became true.
std::shared_ptr<const Reverse> renderReverse (std::shared_ptr<const Clip>, Settings, double bpm, const std::atomic<bool>& shouldStop);
}
