#pragma once

#include "PatternMenu.h"
#include "PawSlider.h"

namespace revrev
{
class PluginProcessor;

// One white block of the chain, with a paw and its pattern menu. A block with a switch can be moved, and shows a grip.
class ModuleCard final : public juce::Component
{
public:
    ModuleCard (PluginProcessor&, const char* parameterID, const char* switchID, const char* patternID, const juce::String& textWhenOff = "Off");

    void paint (juce::Graphics&) override;
    void resized() override;

    // True for the parts that don't do anything else when dragged: the name, the value and the edges.
    bool isHandle (const juce::Component* part) const { return movable && (part == this || part == &paw); }
    void setGripLit (bool);

    static constexpr float cornerRadius = 24.0f;

private:
    const bool movable;
    bool gripLit = false;
    PawSlider paw;
    PatternMenu pattern;
};
}
