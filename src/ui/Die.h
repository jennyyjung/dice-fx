#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace dicefx
{
class Die final : public juce::Button
{
public:
    Die();
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    bool hitTest (int x, int y) override;

private:
    juce::Path silhouette() const;
    std::array<int, 3> faces { 5, 3, 6 };
};
}
