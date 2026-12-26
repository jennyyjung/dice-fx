#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>

namespace revrev
{
// Saved Live sets refer to these IDs. Never rename or reorder them.
namespace ParamID
{
inline constexpr auto mix      = "mix";
inline constexpr auto time     = "time";
inline constexpr auto pitch    = "pitch";
inline constexpr auto feedback = "feedback";
inline constexpr auto drive    = "drive";
inline constexpr auto reverb   = "reverb";

inline constexpr auto mixPattern      = "mixPattern";
inline constexpr auto timePattern     = "timePattern";
inline constexpr auto pitchPattern    = "pitchPattern";
inline constexpr auto feedbackPattern = "feedbackPattern";
inline constexpr auto drivePattern    = "drivePattern";
inline constexpr auto reverbPattern   = "reverbPattern";

inline constexpr std::array knobs { mix, time, pitch, feedback, drive, reverb };
inline constexpr std::array patterns { mixPattern, timePattern, pitchPattern, feedbackPattern, drivePattern, reverbPattern };

// Dry/Wet has none: its paw at 0 already means off. Sets saved up to version 0.5 may still contain "mixOn", so don't reuse that name.
inline constexpr auto timeOn     = "timeOn";
inline constexpr auto pitchOn    = "pitchOn";
inline constexpr auto feedbackOn = "feedbackOn";
inline constexpr auto driveOn    = "driveOn";
inline constexpr auto reverbOn   = "reverbOn";

// The modules' order as one number, see orderFromNumber. One parameter keeps a move in one piece, also for undo and automation.
inline constexpr auto order = "order";

inline constexpr std::array switches { timeOn, pitchOn, feedbackOn, driveOn, reverbOn };
}

struct Division
{
    const char* name;
    double quarterNotes;
};

inline constexpr std::array<Division, 7> divisions { {
    { "1/32", 0.125 },
    { "1/16", 0.25 },
    { "1/8", 0.5 },
    { "1/8 dotted", 0.75 },
    { "1/4", 1.0 },
    { "1/2", 2.0 },
    { "1 bar", 4.0 },
} };

// Sets the echoes while Time is off, so that its paw has no influence.
inline constexpr double quarterNotesWithoutTime = 1.0;

inline constexpr float maxFeedback = 0.85f;
inline constexpr int maxPitchSemitones = 12;

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
}
