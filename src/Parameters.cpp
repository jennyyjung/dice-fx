#include "Parameters.h"

#include "dsp/Order.h"
#include "dsp/Patterns.h"

namespace revrev
{
namespace
{
constexpr int version = 1;
constexpr int patternVersion = 2; // these arrived later, which Audio Units need to know
constexpr int switchVersion = 3;
constexpr int orderVersion = 4;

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

std::unique_ptr<juce::RangedAudioParameter> makePattern (const char* id, const juce::String& name)
{
    juce::StringArray names;

    for (const auto& pattern : patterns)
        names.add (pattern.name);

    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, patternVersion }, name, names, 0);
}

std::unique_ptr<juce::RangedAudioParameter> makeSwitch (const char* id, const juce::String& name)
{
    return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, switchVersion }, name, true);
}

juce::String describeOrder (int number)
{
    constexpr std::array names { "Time", "Pitch", "Feedback", "Drive", "Reverb" };
    juce::StringArray result;

    for (const auto module : orderFromNumber (number))
        result.add (names[static_cast<size_t> (module)]);

    return result.joinIntoString (" > ");
}

std::unique_ptr<juce::RangedAudioParameter> makeOrder()
{
    juce::StringArray names;

    for (int number = 0; number < numOrders; ++number)
        names.add (describeOrder (number));

    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamID::order, orderVersion }, "Order", names, 0);
}
}

// The defaults are the Init preset. A new RevRev leaves the track as it is until Dry/Wet goes up.
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    return { makePercent (ParamID::mix, "Dry/Wet", 1.0f, 0.0f),
             makeTime(),
             makePitch(),
             makePercent (ParamID::feedback, "Feedback", maxFeedback, 0.0f),
             makePercent (ParamID::drive, "Drive", 1.0f, 0.0f),
             makePercent (ParamID::reverb, "Reverb", 1.0f, 0.0f),
             makePattern (ParamID::mixPattern, "Dry/Wet pattern"),
             makePattern (ParamID::timePattern, "Time pattern"),
             makePattern (ParamID::pitchPattern, "Pitch pattern"),
             makePattern (ParamID::feedbackPattern, "Feedback pattern"),
             makePattern (ParamID::drivePattern, "Drive pattern"),
             makePattern (ParamID::reverbPattern, "Reverb pattern"),
             makeSwitch (ParamID::timeOn, "Time on"),
             makeSwitch (ParamID::pitchOn, "Pitch on"),
             makeSwitch (ParamID::feedbackOn, "Feedback on"),
             makeSwitch (ParamID::driveOn, "Drive on"),
             makeSwitch (ParamID::reverbOn, "Reverb on"),
             makeOrder() };
}
}
