#include "MixDie.h"

#include "Theme.h"

#include <array>
#include <vector>

namespace dicefx
{
namespace
{
constexpr float startAngle = -0.75f * juce::MathConstants<float>::pi;
constexpr float endAngle = 0.75f * juce::MathConstants<float>::pi;
constexpr int captionHeight = 34;
constexpr float cos30 = 0.8660254f;

struct Cube
{
    explicit Cube (juce::Rectangle<float> bounds)
        : edge (juce::jmin (bounds.getHeight() / 2.0f, bounds.getWidth() / (2.0f * cos30))), centre (bounds.getCentre()) {}

    juce::Point<float> at (float right, float left, float up) const
    {
        return { centre.x + (right - left) * cos30 * edge, centre.y + ((right + left) * 0.5f - up) * edge };
    }

    // Maps the unit square onto the top, left or right face. The shared near corner sits at the centre.
    juce::AffineTransform face (int index) const
    {
        const auto map = [] (juce::Point<float> o, juce::Point<float> x, juce::Point<float> y)
        { return juce::AffineTransform::fromTargetPoints (o.x, o.y, x.x, x.y, y.x, y.y); };

        if (index == 0) return map (at (-1, -1, 0), at (0, -1, 0), at (-1, 0, 0));
        if (index == 1) return map (at (-1, 0, 0), at (0, 0, 0), at (-1, 0, -1));
        return map (at (0, 0, 0), at (0, -1, 0), at (0, 0, -1));
    }

    float edge;
    juce::Point<float> centre;
};

std::vector<juce::Point<float>> pipPositions (int value)
{
    constexpr float lo = 0.25f, mid = 0.5f, hi = 0.75f;
    std::vector<juce::Point<float>> pips;

    if (value % 2 == 1) pips.push_back ({ mid, mid });
    if (value >= 2) { pips.push_back ({ lo, lo }); pips.push_back ({ hi, hi }); }
    if (value >= 4) { pips.push_back ({ hi, lo }); pips.push_back ({ lo, hi }); }
    if (value == 6) { pips.push_back ({ lo, mid }); pips.push_back ({ hi, mid }); }

    return pips;
}

juce::Path makeSilhouette (const Cube& cube)
{
    juce::Path path;
    path.startNewSubPath (cube.at (-1, -1, 0));

    for (const auto& corner : { cube.at (0, -1, 0), cube.at (0, -1, -1), cube.at (0, 0, -1), cube.at (-1, 0, -1), cube.at (-1, 0, 0) })
        path.lineTo (corner);

    path.closeSubPath();
    return path.createPathWithRoundedCorners (cube.edge * 0.14f);
}

void drawDie (juce::Graphics& g, const Cube& cube, const std::array<int, 3>& faces, bool on, bool highlighted)
{
    const auto outline = makeSilhouette (cube);
    juce::DropShadow (juce::Colours::black.withAlpha (0.45f), 18, { 0, 8 }).drawForPath (g, outline);
    const auto base = theme::tone (theme::dieRed.brighter (highlighted ? 0.12f : 0.0f), on);
    const std::array shades { base.brighter (0.22f), base, theme::tone (theme::dieDark, on) };

    {
        const juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (outline);

        for (int i = 0; i < 3; ++i)
        {
            const auto transform = cube.face (i);
            juce::Path square;
            square.addRectangle (-0.01f, -0.01f, 1.02f, 1.02f);
            square.applyTransform (transform);

            const auto shade = shades[static_cast<size_t> (i)];
            const auto box = square.getBounds();
            g.setGradientFill ({ shade.brighter (0.12f), box.getTopLeft(), shade.darker (0.12f), box.getBottomRight(), false });
            g.fillPath (square);
        }

        juce::Path edges;
        for (const auto& corner : { cube.at (-1, 0, 0), cube.at (0, -1, 0), cube.at (0, 0, -1) })
            edges.addLineSegment ({ cube.centre, corner }, 2.5f);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.fillPath (edges);
    }

    for (int i = 0; i < 3; ++i)
    {
        juce::Path pips;
        for (const auto& pip : pipPositions (faces[static_cast<size_t> (i)]))
            pips.addEllipse (juce::Rectangle<float> (0.19f, 0.19f).withCentre (pip));
        pips.applyTransform (cube.face (i));
        g.setColour (theme::tone (theme::ivory, on).withMultipliedBrightness (i == 2 ? 0.88f : 1.0f));
        g.fillPath (pips);
    }
}
}

MixDie::DieSlider::DieSlider()
{
    setSliderStyle (RotaryHorizontalVerticalDrag);
    setTextBoxStyle (NoTextBox, true, 0, 0);
    setMouseDragSensitivity (260);
}

bool MixDie::DieSlider::hitTest (int x, int y)
{
    const auto centre = getLocalBounds().toFloat().getCentre();
    return centre.getDistanceFrom ({ static_cast<float> (x), static_cast<float> (y) }) <= static_cast<float> (getHeight()) * 0.5f;
}

void MixDie::DieSlider::mouseUp (const juce::MouseEvent& event)
{
    Slider::mouseUp (event);

    if (event.mods.isLeftButtonDown() && ! event.mouseWasDraggedSinceMouseDown())
        onClick();
}

void MixDie::DieSlider::paint (juce::Graphics& g)
{
    const auto position = static_cast<float> (valueToProportionOfLength (getValue()));
    const auto bounds = getLocalBounds().toFloat();
    const auto centre = bounds.getCentre();
    const auto radius = bounds.getHeight() * 0.5f - 6.0f;

    const juce::PathStrokeType stroke (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path track, value;
    track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, juce::jmap (position, startAngle, endAngle), true);
    g.setColour (theme::feltEdge);
    g.strokePath (track, stroke);

    if (position > 0.0f)
    {
        g.setColour (theme::tone (theme::brass, on));
        g.strokePath (value, stroke);
    }

    const auto top = 1 + juce::jmin (5, static_cast<int> (position * 6.0f));
    // Opposite faces of a real die add up to seven, so no visible pair may.
    constexpr std::array<std::array<int, 2>, 6> sides { { { 2, 3 }, { 3, 1 }, { 6, 2 }, { 5, 1 }, { 1, 3 }, { 4, 5 } } };
    const auto [leftFace, rightFace] = sides[static_cast<size_t> (top - 1)];
    drawDie (g, Cube (bounds.reduced (34.0f)), { top, leftFace, rightFace }, on, isMouseOverOrDragging());

    if (hasKeyboardFocus (true))
    {
        g.setColour (theme::ivory);
        g.drawEllipse (juce::Rectangle<float> (radius * 2.0f - 14.0f, radius * 2.0f - 14.0f).withCentre (centre), 1.5f);
    }
}

MixDie::MixDie (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID, const juce::String& switchID)
    : name (state.getParameter (parameterID)->getName (32)), attachment (state, parameterID, die),
      power (state, switchID, [this] { showPower(); })
{
    die.setTitle (name);
    die.setDoubleClickReturnValue (true, static_cast<double> (state.getParameter (parameterID)->getDefaultValue()));
    die.onValueChange = [this] { repaint(); };
    die.onClick = [this] { power.flip(); };
    addAndMakeVisible (die);
    addAndMakeVisible (power);
    showPower();
}

void MixDie::showPower()
{
    die.on = power.isOn();
    repaint();
}

void MixDie::mouseUp (const juce::MouseEvent& event)
{
    if (event.mods.isLeftButtonDown() && ! event.mouseWasDraggedSinceMouseDown())
        power.flip();
}

void MixDie::resized()
{
    auto area = getLocalBounds();
    power.setBounds (area.removeFromBottom (captionHeight).withTrimmedLeft (48).removeFromLeft (captionHeight));
    die.setBounds (area.withSizeKeepingCentre (area.getHeight(), area.getHeight()));
}

void MixDie::paint (juce::Graphics& g)
{
    theme::drawCaption (g, getLocalBounds().removeFromBottom (captionHeight), name, power.isOn() ? die.getTextFromValue (die.getValue()) : "Off", theme::display (22.0f));
}
}
