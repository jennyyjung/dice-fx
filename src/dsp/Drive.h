#pragma once

#include <juce_dsp/juce_dsp.h>

namespace dicefx
{
// Warm saturation in the lower half of the range, hard distortion at the top. The level stays roughly constant.
// Runs at four times the sample rate to keep aliasing down. Its small delay only affects the wet signal.
class Drive
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void clear() noexcept { oversampling.reset(); }
    void setAmount (float amount) noexcept { smoothed.setTargetValue (amount); }
    void process (juce::dsp::AudioBlock<float> block) noexcept;

private:
    static constexpr int stages = 2;

    juce::dsp::Oversampling<float> oversampling { 2, stages, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
    juce::SmoothedValue<float> smoothed;
};
}
