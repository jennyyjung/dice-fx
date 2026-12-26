#pragma once

#include "../bounce/Bounce.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace revrev
{
// Two rows below the modules. The top one takes a sound in. The bottom one shows its reverse reverb, previews it,
// and lets you drag it out as an audio file. Both rows share one time axis, so you can see the swell lead into the sound.
class BouncePanel final : public juce::Component,
                          private juce::Timer
{
public:
    explicit BouncePanel (Bounce&);

    void paint (juce::Graphics&) override;
    void resized() override;

    // The whole window takes drops and hands them over here.
    bool canTake (const juce::StringArray& files) const { return ! draggingOut && findSound (files) != juce::File(); }
    void take (const juce::StringArray& files);
    void setDropping (bool);

    // The first of these that looks like a sound file, or an empty File.
    static juce::File findSound (const juce::StringArray& files);

    // Some apps drag the location of a file as text: a path, or an address that starts with file://
    static juce::StringArray filesInText (const juce::String&);

    juce::MouseCursor getMouseCursor() override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    class Pill final : public juce::Button
    {
    public:
        explicit Pill (const juce::String& name) : juce::Button (name) {}

    private:
        void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    };

    class PlayButton final : public juce::Button
    {
    public:
        PlayButton() : juce::Button ("Preview") {}

    private:
        void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    };

    void timerCallback() override;
    void chooseFile();
    void dragOut();
    bool isDragZone (juce::Point<int>) const;

    static juce::Rectangle<int> rowBounds (int row);
    static juce::Rectangle<int> waveBounds (int row);

    void paintTitle (juce::Graphics&, int row, const juce::String& title, const juce::String& detail) const;
    void paintWave (juce::Graphics&, int row, const std::vector<float>& peaks, double startSeconds, double totalSeconds, juce::Colour) const;
    void paintLine (juce::Graphics&, int row, double proportion, juce::Colour) const;
    void paintDragHint (juce::Graphics&) const;
    void paintMessage (juce::Graphics&, int row, const juce::String&) const;

    Bounce& bounce;
    Pill open { "Open file" }, catchButton { "Catch" }, reverseOnly { "Reverse" }, both { "Both" };
    PlayButton playButton;
    std::unique_ptr<juce::FileChooser> chooser;

    // What the last repaint showed.
    std::shared_ptr<const Clip> shownClip;
    std::shared_ptr<const Reverse> shownReverse;
    juce::String shownText;
    bool shownPlaying = false, shownReady = false;

    bool dropping = false, draggingOut = false;
    juce::String dragProblem;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BouncePanel)
};
}
