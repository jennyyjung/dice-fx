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

extern const std::array<FactoryPreset, 11> factoryPresets; // the first one is Init

// Message thread only.
namespace presets
{
// Names a new plugin, whose parameters already are at Init.
void startAtInit (juce::AudioProcessorValueTreeState&);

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
