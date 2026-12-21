#include "Die.h"

#include "Theme.h"

#include <vector>

namespace dicefx
{
namespace
{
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
}

Die::Die() : juce::Button ("Roll") { setTitle ("Roll the die"); }

juce::Path Die::silhouette() const
{
    const Cube cube (getLocalBounds().toFloat().reduced (10.0f));
    juce::Path path;
    path.startNewSubPath (cube.at (-1, -1, 0));

    for (const auto& corner : { cube.at (0, -1, 0), cube.at (0, -1, -1), cube.at (0, 0, -1), cube.at (-1, 0, -1), cube.at (-1, 0, 0) })
        path.lineTo (corner);

    path.closeSubPath();
    return path.createPathWithRoundedCorners (cube.edge * 0.14f);
}

bool Die::hitTest (int x, int y) { return silhouette().contains (static_cast<float> (x), static_cast<float> (y)); }

void Die::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const Cube cube (getLocalBounds().toFloat().reduced (10.0f));
    const auto outline = silhouette();

    juce::DropShadow (juce::Colours::black.withAlpha (0.45f), 22, { 0, 10 }).drawForPath (g, outline);

    const auto base = theme::dieRed.brighter (highlighted && isEnabled() && ! down ? 0.12f : 0.0f);
    const std::array shades { base.brighter (0.22f), base, theme::dieDark };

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
        g.setColour (theme::ivory.withMultipliedBrightness (i == 2 ? 0.88f : 1.0f));
        g.fillPath (pips);
    }

    if (hasKeyboardFocus (true))
    {
        g.setColour (theme::ivory);
        g.strokePath (outline, juce::PathStrokeType (2.0f));
    }
}
}
