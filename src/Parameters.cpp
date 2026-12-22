#include "Parameters.h"

namespace dicefx
{
namespace
{
constexpr int version = 1;

std::unique_ptr<juce::RangedAudioParameter> makePercent (const char* id, const juce::String& name, float maximum, float defaultValue)
{
    const auto toText = [] (float value, int) { return juce::String (juce::roundToInt (value * 100.0f)) + "%"; };
    const auto fromText = [] (const juce::String& text) { return text.getFloatValue() / 100.0f; };

    return std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { id, version },
        name,
        juce::NormalisableRange { 0.0f, maximum },
        defaultValue,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (toText).withValueFromStringFunction (fromText));
}

std::unique_ptr<juce::RangedAudioParameter> makeTime()
{
    juce::StringArray names;

    for (const auto& division : divisions)
        names.add (division.name);

    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamID::time, version }, "Time", names, 4);
}

std::unique_ptr<juce::RangedAudioParameter> makePitch()
{
    const auto toText = [] (int value, int) { return (value > 0 ? "+" : "") + juce::String (value) + " st"; };
    const auto fromText = [] (const juce::String& text) { return text.getIntValue(); };

    return std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { ParamID::pitch, version },
        "Pitch",
        -maxPitchSemitones,
        maxPitchSemitones,
        0,
        juce::AudioParameterIntAttributes().withStringFromValueFunction (toText).withValueFromStringFunction (fromText));
}
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    return { makePercent (ParamID::mix, "Dry/Wet", 1.0f, 0.5f),
             makeTime(),
             makePitch(),
             makePercent (ParamID::feedback, "Feedback", maxFeedback, 0.35f),
             makePercent (ParamID::drive, "Drive", 1.0f, 0.0f),
             makePercent (ParamID::reverb, "Reverb", 1.0f, 0.2f) };
}
}
