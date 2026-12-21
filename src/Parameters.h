#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>

namespace dicefx
{
// Saved Live sets refer to these IDs. Never rename or reorder them.
namespace ParamID
{
inline constexpr auto stutter = "stutter";
inline constexpr auto filter  = "filter";
inline constexpr auto grit    = "grit";
inline constexpr auto space   = "space";
inline constexpr auto weird   = "weird";

inline constexpr std::array all { stutter, filter, grit, space, weird };
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
}
