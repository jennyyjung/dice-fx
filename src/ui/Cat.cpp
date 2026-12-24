#include "Cat.h"

#include "Theme.h"

#include <array>

namespace revrev::cat
{
namespace
{
juce::Path svg (const char* path) { return juce::Drawable::parseSVGPath (path); }

// Draws a shape made for the left side on both sides.
void fillBothSides (juce::Graphics& g, const juce::Path& path, juce::AffineTransform place)
{
    g.fillPath (path, place);
    g.fillPath (path, juce::AffineTransform::scale (-1.0f, 1.0f).followedBy (place));
}

struct Toe
{
    float x, y, degrees;
};

constexpr std::array<Toe, 4> toes { { { -33.0f, -12.0f, -18.0f }, { -12.0f, -30.0f, -6.0f }, { 12.0f, -30.0f, 6.0f }, { 33.0f, -12.0f, 18.0f } } };

juce::Path ellipse (float x, float y, float radiusX, float radiusY)
{
    juce::Path path;
    path.addEllipse (x - radiusX, y - radiusY, radiusX * 2.0f, radiusY * 2.0f);
    return path;
}
}

void drawHead (juce::Graphics& g, juce::Point<float> centre, float scale)
{
    static const auto ear = svg ("M-74,-14 C-84,-60 -78,-98 -66,-100 C-54,-100 -28,-78 -14,-58 Z");
    static const auto innerEar = svg ("M-66,-34 C-71,-60 -69,-82 -63,-83 C-56,-83 -42,-70 -34,-60 Z");
    static const auto head = svg ("M-78,8 C-82,-40 -45,-66 0,-66 C45,-66 82,-40 78,8 L90,16 L80,24 L86,34 L73,36 C60,60 32,68 0,68 "
                                  "C-32,68 -60,60 -73,36 L-86,34 L-80,24 L-90,16 Z");
    static const auto mask = svg ("M-9,-65 C-48,-66 -80,-40 -77,8 C-70,32 -40,34 -22,20 C-9,8 -7,-30 -9,-65 Z");
    static const auto nose = svg ("M-7,18 Q0,15 7,18 Q5,26 0,27 Q-5,26 -7,18 Z");
    static const auto mouth = svg ("M-13,29 Q-7,38 0,30 Q7,38 13,29");

    const auto place = juce::AffineTransform::scale (scale).translated (centre);

    g.setColour (theme::fur);
    fillBothSides (g, ear, place);
    g.setColour (theme::powder);
    fillBothSides (g, innerEar, place);
    g.setColour (theme::white);
    g.fillPath (head, place);
    g.setColour (theme::mask);
    fillBothSides (g, mask, place);
    g.setColour (theme::powder);
    fillBothSides (g, ellipse (-56.0f, 30.0f, 12.0f, 7.0f), place);

    g.setColour (theme::eyes);
    fillBothSides (g, ellipse (-36.0f, 4.0f, 14.0f, 16.0f), place);
    g.setColour (theme::ink);
    fillBothSides (g, ellipse (-36.0f, 5.0f, 9.5f, 12.5f), place);

    // Both eyes catch the light from the same side.
    g.setColour (theme::white);
    for (const auto x : { -36.0f, 36.0f })
    {
        g.fillPath (ellipse (x - 4.0f, -2.0f, 4.6f, 4.6f), place);
        g.fillPath (ellipse (x + 4.0f, 10.0f, 2.2f, 2.2f), place);
    }

    g.setColour (theme::ink);
    g.strokePath (mouth, { 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }, place);
    g.setColour (theme::nose);
    g.fillPath (nose, place);
}

void drawCloud (juce::Graphics& g, juce::Point<float> centre, float scale)
{
    static const auto shape = []
    {
        juce::Path path;
        path.addRoundedRectangle (-60.0f, -2.0f, 120.0f, 32.0f, 16.0f);
        path.addPath (ellipse (-30.0f, -2.0f, 21.0f, 20.0f));
        path.addPath (ellipse (4.0f, -10.0f, 27.0f, 26.0f));
        path.addPath (ellipse (34.0f, 4.0f, 18.0f, 17.0f));
        return path;
    }();
    static const auto shade = svg ("M-60,14 C-46,24 -30,16 -16,20 C0,26 18,14 34,20 C46,24 54,20 60,14 V30 H-60 Z");

    const auto place = juce::AffineTransform::scale (scale).translated (centre);
    g.setColour (theme::outline);
    g.strokePath (shape, { 5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }, place);
    g.setColour (theme::white);
    g.fillPath (shape, place);

    const juce::Graphics::ScopedSaveState saved (g);
    auto outline = shape;
    outline.applyTransform (place);
    g.reduceClipRegion (outline);
    g.setColour (theme::paleSky);
    g.fillPath (shade, place);
}

void drawPaw (juce::Graphics& g, juce::Point<float> centre, float scale, float armBottom, bool highlighted)
{
    static const auto palm = svg ("M-40,8 C-40,-22 40,-22 40,8 C40,34 30,46 0,46 C-30,46 -40,34 -40,8 Z");
    static const auto cuff = svg ("M-30,20 V64 L-20,54 L-10,66 L0,55 L10,66 L20,54 L30,64 V20 Z");
    static const auto shape = []
    {
        auto path = palm;
        for (const auto& toe : toes)
            path.addPath (ellipse (toe.x, toe.y, 15.0f, 18.0f));
        path.addPath (ellipse (0.0f, -12.0f, 28.0f, 12.0f)); // closes the gaps between toes and palm
        return path;
    }();
    static const auto pads = []
    {
        auto path = svg ("M0,-4 C10,-4 14,6 21,12 C28,20 22,31 12,29 C6,27 -6,27 -12,29 C-22,31 -28,20 -21,12 C-14,6 -10,-4 0,-4 Z");
        for (const auto& toe : toes)
            path.addPath (ellipse (toe.x, toe.y, 7.5f, 10.0f), juce::AffineTransform::rotation (juce::degreesToRadians (toe.degrees), toe.x, toe.y));
        return path;
    }();

    const auto place = juce::AffineTransform::scale (scale).translated (centre);
    const auto armTop = centre.y + 20.0f * scale;

    if (armBottom > armTop)
    {
        g.setColour (theme::fur);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (centre.x - 30.0f * scale, armTop, centre.x + 30.0f * scale, armBottom));
    }

    g.setColour (theme::white);
    g.fillPath (cuff, place);
    g.setColour (highlighted ? theme::sky : theme::outline);
    g.strokePath (shape, { 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }, place);
    g.setColour (theme::white);
    g.fillPath (shape, place);
    g.setColour (highlighted ? theme::nose : theme::powder);
    g.fillPath (pads, place);
}
}
