#include "BouncePanel.h"

#include "../bounce/SoundFile.h"
#include "Theme.h"

namespace revrev
{
namespace
{
constexpr int rowHeight = 74, rowGap = 10;
constexpr int waveLeft = 158, waveWidth = 462, controlsLeft = 632, controlsWidth = 262;

juce::String inSeconds (double seconds) { return juce::String (seconds, 1) + " s"; }
juce::String inBars (int bars) { return juce::String (bars) + (bars == 1 ? " bar" : " bars"); }
}

void BouncePanel::Pill::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto radius = bounds.getHeight() * 0.5f;
    const auto lit = getToggleState();
    g.setColour (lit ? theme::sky : highlighted ? theme::paleSky : theme::mist);
    g.fillRoundedRectangle (bounds, radius);

    if (hasKeyboardFocus (true))
    {
        g.setColour (theme::deepSky);
        g.drawRoundedRectangle (bounds.reduced (1.0f), radius, 2.0f);
    }

    g.setColour (theme::ink);
    g.setFont (theme::label (13.0f));
    g.drawText (getButtonText(), getLocalBounds(), juce::Justification::centred, false);
}

void BouncePanel::PlayButton::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    const auto circle = getLocalBounds().toFloat().withSizeKeepingCentre (38.0f, 38.0f);
    const auto centre = circle.getCentre();
    g.setColour (! isEnabled() ? theme::mask : highlighted ? theme::deepSky.brighter (0.2f) : theme::deepSky);
    g.fillEllipse (circle);

    if (hasKeyboardFocus (true))
    {
        g.setColour (theme::ink);
        g.drawEllipse (circle.reduced (1.0f), 2.0f);
    }

    juce::Path symbol;

    if (getToggleState())
        symbol.addRoundedRectangle (centre.x - 6.0f, centre.y - 6.0f, 12.0f, 12.0f, 2.5f);
    else
        symbol.addTriangle (centre.translated (-4.5f, -7.5f), centre.translated (-4.5f, 7.5f), centre.translated (8.0f, 0.0f));

    g.setColour (theme::white);
    g.fillPath (symbol);
}

BouncePanel::BouncePanel (Bounce& bounceToShow) : bounce (bounceToShow)
{
    open.onClick = [this] { chooseFile(); };
    catchButton.onClick = [this]
    {
        const auto state = bounce.getCatchState();

        if (state == Catcher::State::waiting || state == Catcher::State::recording)
            bounce.stopCatch();
        else
            bounce.startCatch();
    };

    playButton.setTitle ("Preview");
    playButton.onClick = [this]
    {
        if (bounce.getPreview().isPlaying())
            bounce.stopPlaying();
        else
            bounce.play();
    };

    for (auto* choice : { &reverseOnly, &both })
    {
        choice->setClickingTogglesState (true);
        choice->setRadioGroupId (1);
        choice->onClick = [this] { bounce.setBoth (both.getToggleState()); };
    }

    (bounce.getPreview().isBoth() ? both : reverseOnly).setToggleState (true, juce::dontSendNotification);

    for (auto* button : std::initializer_list<juce::Button*> { &open, &catchButton, &playButton, &reverseOnly, &both })
        addAndMakeVisible (button);

    timerCallback();
    startTimerHz (30);
}

juce::Rectangle<int> BouncePanel::rowBounds (int row) { return { 0, row * (rowHeight + rowGap), 908, rowHeight }; }
juce::Rectangle<int> BouncePanel::waveBounds (int row) { return rowBounds (row).reduced (0, 10).withX (waveLeft).withWidth (waveWidth); }

void BouncePanel::resized()
{
    const auto top = rowBounds (0).withX (controlsLeft).withWidth (controlsWidth).withSizeKeepingCentre (controlsWidth, 38);
    open.setBounds (top.withWidth (127));
    catchButton.setBounds (top.withLeft (top.getRight() - 127));

    auto bottom = rowBounds (1).withX (controlsLeft).withWidth (controlsWidth).withSizeKeepingCentre (controlsWidth, 38);
    playButton.setBounds (bottom.removeFromLeft (38));
    bottom.removeFromLeft (8);
    reverseOnly.setBounds (bottom.removeFromLeft (106));
    both.setBounds (bottom.removeFromRight (106));
}

juce::File BouncePanel::findSound (const juce::StringArray& files)
{
    static const auto extensions = []
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        return formats.getWildcardForAllFormats().removeCharacters ("*");
    }();

    for (const auto& path : files)
        if (juce::File::isAbsolutePath (path))
            if (const auto file = soundFor (juce::File (path)); file.hasFileExtension (extensions))
                return file;

    return {};
}

juce::StringArray BouncePanel::filesInText (const juce::String& text)
{
    juce::StringArray files;

    for (const auto& line : juce::StringArray::fromLines (text))
    {
        const auto place = line.trim().unquoted();
        files.add (place.startsWithIgnoreCase ("file:") ? juce::URL (place).getLocalFile().getFullPathName() : place);
    }

    return files;
}

void BouncePanel::take (const juce::StringArray& files)
{
    setDropping (false);

    if (const auto file = findSound (files); file != juce::File())
    {
        dragProblem.clear();
        bounce.load (file);
    }
}

void BouncePanel::setDropping (bool isDropping)
{
    dropping = isDropping;
    repaint();
}

void BouncePanel::chooseFile()
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    chooser = std::make_unique<juce::FileChooser> ("Choose a sound", juce::File(), formats.getWildcardForAllFormats());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe = juce::Component::SafePointer (this)] (const juce::FileChooser& result)
                          {
                              if (safe != nullptr && result.getResult().existsAsFile())
                                  safe->take ({ result.getResult().getFullPathName() });
                          });
}

bool BouncePanel::isDragZone (juce::Point<int> position) const
{
    return bounce.getReverse() != nullptr && waveBounds (1).contains (position);
}

juce::MouseCursor BouncePanel::getMouseCursor()
{
    return isDragZone (getMouseXYRelative()) ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor;
}

void BouncePanel::mouseDrag (const juce::MouseEvent& event)
{
    if (! draggingOut && event.getDistanceFromDragStart() > 4 && isDragZone (event.getMouseDownPosition()))
        dragOut();
}

void BouncePanel::dragOut()
{
    const auto file = bounce.writeFile();
    dragProblem = file == juce::File() ? "Couldn't save to " + Bounce::defaultFolder().getFullPathName() : juce::String();

    if (file == juce::File())
        return;

    draggingOut = true;
    const auto started = juce::DragAndDropContainer::performExternalDragDropOfFiles (
        { file.getFullPathName() }, false, this,
        [safe = juce::Component::SafePointer (this)]
        {
            if (safe != nullptr)
                safe->draggingOut = false;
        });

    if (! started)
        draggingOut = false;
}

void BouncePanel::timerCallback()
{
    const auto state = bounce.getCatchState();
    const auto catching = state == Catcher::State::waiting || state == Catcher::State::recording;
    const auto playing = bounce.getPreview().isPlaying();
    const auto ready = bounce.getReverse() != nullptr;

    catchButton.setButtonText (catching ? "Stop" : "Catch");
    catchButton.setToggleState (catching, juce::dontSendNotification);
    playButton.setToggleState (playing, juce::dontSendNotification);
    playButton.setEnabled (ready);

    const auto text = ! bounce.getProblem().isEmpty()          ? bounce.getProblem()
                      : ! dragProblem.isEmpty()                ? dragProblem
                      : state == Catcher::State::recording     ? "Catching " + inSeconds (bounce.getCatchSeconds())
                      : state == Catcher::State::waiting       ? juce::String ("Waiting for sound. Press play in your DAW.")
                                                               : juce::String();

    if (playing || playing != shownPlaying || text != shownText || shownClip != bounce.getClip() || shownReverse != bounce.getReverse() || ready != shownReady)
    {
        shownPlaying = playing;
        shownText = text;
        shownClip = bounce.getClip();
        shownReverse = bounce.getReverse();
        shownReady = ready;
        repaint();
    }
}

void BouncePanel::paintTitle (juce::Graphics& g, int row, const juce::String& title, const juce::String& detail) const
{
    auto area = rowBounds (row).withX (14).withWidth (waveLeft - 24).withSizeKeepingCentre (waveLeft - 24, 40);
    g.setColour (theme::ink);
    g.setFont (theme::strong (17.0f));
    g.drawText (title, area.removeFromTop (22), juce::Justification::centredLeft, false);
    g.setColour (theme::grey);
    g.setFont (theme::label (12.0f));
    g.drawText (detail, area, juce::Justification::centredLeft, true);
}

void BouncePanel::paintWave (juce::Graphics& g, int row, const std::vector<float>& peaks, double startSeconds, double totalSeconds, juce::Colour colour) const
{
    constexpr float pitch = 4.0f, thickness = 2.5f;
    const auto area = waveBounds (row).toFloat().reduced (8.0f, 6.0f);
    const auto loudest = peaks.empty() ? 0.0f : *std::max_element (peaks.begin(), peaks.end());

    if (loudest <= 0.0f || totalSeconds <= 0.0)
        return;

    g.setColour (colour);

    for (float x = 0.0f; x + thickness <= area.getWidth(); x += pitch)
    {
        const auto toIndex = [&] (float at) { return static_cast<int> ((at / area.getWidth() * totalSeconds - startSeconds) * peaksPerSecond); };
        const auto first = juce::jmax (0, toIndex (x)), last = juce::jmin (static_cast<int> (peaks.size()), juce::jmax (toIndex (x) + 1, toIndex (x + pitch)));

        if (toIndex (x + pitch) < 0 || first >= last)
            continue;

        const auto peak = *std::max_element (peaks.begin() + first, peaks.begin() + last) / loudest;
        const auto height = juce::jmax (thickness, peak * area.getHeight());
        g.fillRoundedRectangle (juce::Rectangle<float> (thickness, height).withCentre ({ area.getX() + x + thickness * 0.5f, area.getCentreY() }), thickness * 0.5f);
    }
}

void BouncePanel::paintLine (juce::Graphics& g, int row, double proportion, juce::Colour colour) const
{
    const auto area = waveBounds (row).toFloat();
    const auto inner = area.reduced (8.0f, 0.0f);
    g.setColour (colour);
    g.fillRect (juce::Rectangle<float> (2.0f, area.getHeight()).withCentre ({ inner.getX() + static_cast<float> (proportion) * inner.getWidth(), area.getCentreY() }));
}

// Sits at the start of the file, which is usually its quietest part.
void BouncePanel::paintDragHint (juce::Graphics& g) const
{
    const auto tag = waveBounds (1).withWidth (158).withSizeKeepingCentre (158, 24).translated (8, 0);
    g.setColour (theme::white);
    g.fillRoundedRectangle (tag.toFloat(), 12.0f);
    g.setColour (theme::ink);
    g.setFont (theme::label (12.0f));
    g.drawText ("Drag me into your track", tag, juce::Justification::centred, false);
}

void BouncePanel::paintMessage (juce::Graphics& g, int row, const juce::String& text) const
{
    g.setColour (theme::ink);
    g.setFont (theme::label (13.0f));
    g.drawText (text, waveBounds (row).reduced (12, 0), juce::Justification::centred, true);
}

void BouncePanel::paint (juce::Graphics& g)
{
    const auto& clip = shownClip;
    const auto& reverse = shownReverse;

    for (int row = 0; row < 2; ++row)
    {
        g.setColour (theme::white);
        g.fillRoundedRectangle (rowBounds (row).toFloat(), 20.0f);
        g.setColour (theme::mist);
        g.fillRoundedRectangle (waveBounds (row).toFloat(), 10.0f);
    }

    const auto rate = clip != nullptr ? clip->sampleRate : 1.0;
    const auto clipSeconds = clip != nullptr ? clip->audio.getNumSamples() / rate : 0.0;
    const auto totalSeconds = reverse != nullptr ? reverse->audio.getNumSamples() / rate : clipSeconds;
    const auto leadSeconds = reverse != nullptr ? reverse->leadSamples / rate : 0.0;

    paintTitle (g, 0, "Original",
                clip == nullptr ? juce::String ("Your sound") : clip->wasCut ? "First 60 s of " + clip->name : inSeconds (clipSeconds) + ", " + clip->name);
    paintTitle (g, 1, "Reverse", reverse == nullptr ? juce::String ("Its reverse reverb") : "Starts " + inBars (reverse->leadBars) + " early");

    if (dropping)
    {
        g.setColour (theme::deepSky);
        g.drawRoundedRectangle (waveBounds (0).toFloat().reduced (1.0f), 10.0f, 2.0f);
        paintMessage (g, 0, "Drop it here");
    }
    else if (shownText.isNotEmpty())
        paintMessage (g, 0, shownText);
    else if (clip == nullptr)
        paintMessage (g, 0, "Drop a sound here, or press Catch and play your track");
    else
        paintWave (g, 0, clip->peaks, leadSeconds, totalSeconds, theme::fur);

    if (reverse != nullptr)
    {
        paintWave (g, 1, reverse->peaks, 0.0, totalSeconds, theme::sky);
        paintLine (g, 1, leadSeconds / totalSeconds, theme::grey);
        paintDragHint (g);

        if (shownPlaying)
        {
            const auto place = juce::jlimit (0.0, 1.0, bounce.getPreview().getSeconds() / totalSeconds);
            paintLine (g, 1, place, theme::deepSky);

            if (bounce.getPreview().isBoth())
                paintLine (g, 0, place, theme::deepSky);
        }
    }
    else
        paintMessage (g, 1, clip == nullptr ? "Its reverse reverb shows up here" : "Making the reverse reverb");
}
}
