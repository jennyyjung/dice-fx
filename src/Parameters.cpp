#include "Parameters.h"

namespace dicefx
{
namespace
{
std::unique_ptr<juce::AudioParameterFloat> makeUnitParameter (const char* id, const juce::String& name, float defaultValue)
{
    const auto toText = [] (float value, int) { return juce::String (juce::roundToInt (value * 100.0f)) + "%"; };
    const auto fromText = [] (const juce::String& text) { return juce::jlimit (0.0f, 1.0f, text.getFloatValue() / 100.0f); };

    return std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { id, 1 },
        name,
        juce::NormalisableRange { 0.0f, 1.0f },
        defaultValue,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (toText).withValueFromStringFunction (fromText));
}
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    return { makeUnitParameter (ParamID::stutter, "Stutter", 0.0f),
             makeUnitParameter (ParamID::filter, "Filter", 0.0f),
             makeUnitParameter (ParamID::grit, "Grit", 0.0f),
             makeUnitParameter (ParamID::space, "Space", 0.0f),
             makeUnitParameter (ParamID::weird, "Weirdness", 0.25f) };
}
}
