#pragma once

#include "../Parameters.h"
#include "../dsp/Patterns.h"

namespace revrev
{
struct FactoryPreset
{
    const char* name;
    float mix;
    int time; // index into divisions
    int semitones;
    float feedback, drive, reverb;
    PatternChoice patterns {};
};

extern const std::array<FactoryPreset, 10> factoryPresets;

// Message thread only.
namespace presets
{
void applyFactory (juce::AudioProcessorValueTreeState&, const FactoryPreset&);

juce::File userFolder();
juce::Array<juce::File> findPresets (const juce::File& folder);
juce::Array<juce::File> findUserPresets();
bool save (juce::AudioProcessorValueTreeState&, const juce::File&);

// Leaves everything as it was if the file is damaged.
bool load (juce::AudioProcessorValueTreeState&, const juce::File&);

juce::String currentName (const juce::AudioProcessorValueTreeState&);
}
}
