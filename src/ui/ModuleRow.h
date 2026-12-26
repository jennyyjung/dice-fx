#pragma once

#include "../dsp/Order.h"
#include "ModuleCard.h"

namespace revrev
{
// The chain of modules. Drag a block by its name, value or edge to change the order in which the sound passes through them.
// The held block stays under the mouse, the others make way at once, and letting go changes the sound. Dry/Wet stays at the end.
// A right click anywhere on a module solos it, and another brings the rest back.
class ModuleRow final : public juce::Component
{
public:
    explicit ModuleRow (PluginProcessor&);

    void paint (juce::Graphics&) override;

    // These arrive from every part of every block.
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    // Moves everything on by this much time. The window calls it for every frame of the screen.
    void advance (double seconds);

    static constexpr int cardWidth = 143, cardHeight = 404, gap = 10;
    static constexpr int marginX = 26, marginY = 20; // the vertical one leaves room for a raised block and its shadow
    static constexpr int height = cardHeight + 2 * marginY;
    static juce::Rectangle<int> slotBounds (int slot);

private:
    // Glides to its target and can be sent somewhere else on the way without a jolt.
    struct Spring
    {
        void advance (float target, float seconds) noexcept;

        float position = 0.0f, speed = 0.0f;
    };

    struct Shadow final : juce::Component
    {
        void paint (juce::Graphics&) override;

        juce::Image image;
        float strength = 0.0f;
    };

    static constexpr int none = -1;
    static constexpr size_t numMovable = std::tuple_size_v<Order>;

    int cardUnder (const juce::MouseEvent&) const;
    int slotOf (int card) const;
    void pickUp (int card, float mouseX);
    void moveToSlot (int slot);
    void place (int card);
    void orderChanged (int number);
    void solo (size_t card);

    juce::AudioProcessorValueTreeState& state;
    std::array<Shadow, numMovable> shadows;
    std::array<ModuleCard, numMovable + 1> cards; // in the order of the switches, then Dry/Wet
    std::array<Spring, numMovable> across, lift;
    std::array<bool, numMovable> onBeforeSolo;
    Order order = standardOrder, orderBeforeDrag = standardOrder;
    int pressed = none, held = none, lastHeld = none;
    float grabbedAt = 0.0f;
    bool moving = false;
    juce::ParameterAttachment orderAttachment;
    double lastFrame = 0.0;
    juce::VBlankAttachment frames { this, [this] (double now) { advance (now - std::exchange (lastFrame, now)); } };
};
}
