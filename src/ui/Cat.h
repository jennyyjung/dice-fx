#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace revrev::cat
{
// The ragdoll's head, front on. It is about 180 wide and 170 tall at scale 1.
void drawHead (juce::Graphics&, juce::Point<float> centre, float scale);

// A paw with its pads towards you, about 96 across at scale 1. The arm below it runs down to armBottom.
void drawPaw (juce::Graphics&, juce::Point<float> centre, float scale, float armBottom, bool highlighted);
}
