#pragma once

#include "ReverseRender.h"

#include <functional>

namespace revrev
{
struct SoundFile
{
    std::shared_ptr<const Clip> clip; // empty if there was a problem
    juce::String problem;
};

// Live keeps its analysis of "Kick.wav" next to it, as "Kick.wav.asd". Returns the sound that belongs to it.
juce::File soundFor (const juce::File&);

// Reads the start of a sound. DAWs may still be writing a file they have just made, so a new one gets a few seconds to become readable.
// Blocks, so it is not for the message thread.
SoundFile readSound (const juce::File&, double maxSeconds, const std::function<bool()>& shouldStop);
}
