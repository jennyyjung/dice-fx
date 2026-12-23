#include "LoopPlayer.h"

#include <juce_audio_utils/juce_audio_utils.h>

namespace revrev
{
namespace
{
std::unique_ptr<juce::AudioProcessor> createProcessor()
{
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Standalone);
    std::unique_ptr<juce::AudioProcessor> processor (createPluginFilter());
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
    return processor;
}
}

class TestBench final : public juce::Component,
                        public juce::FileDragAndDropTarget,
                        private juce::ComponentListener
{
public:
    TestBench() : processor (createProcessor()), player (*processor, &readThread), editor (processor->createEditorAndMakeActive())
    {
        readThread.startThread();
        deviceError = devices.initialiseWithDefaultDevices (0, 2);
        output.setSource (&player);
        devices.addAudioCallback (&output);

        open.onClick = [this] { chooseFile(); };
        play.onClick = [this] { togglePlayback(); };
        audio.onClick = [this] { showAudioSettings(); };
        play.setEnabled (false);

        status.setText (deviceError.isEmpty() ? "Drop an audio file here, or press Open." : "No audio output: " + deviceError,
                        juce::dontSendNotification);

        for (auto* child : std::initializer_list<juce::Component*> { &open, &play, &audio, &status, editor.get() })
            addAndMakeVisible (child);

        editor->addComponentListener (this);
        setSize (editor->getWidth(), editor->getHeight() + barHeight);
    }

    ~TestBench() override
    {
        editor->removeComponentListener (this);
        devices.removeAudioCallback (&output);
        output.setSource (nullptr);
        processor->editorBeingDeleted (editor.get());
        editor = nullptr;
    }

    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1b1d1c)); }

    void resized() override
    {
        auto bar = getLocalBounds().removeFromTop (barHeight).reduced (8, 7);
        open.setBounds (bar.removeFromLeft (80));
        bar.removeFromLeft (6);
        play.setBounds (bar.removeFromLeft (80));
        audio.setBounds (bar.removeFromRight (120));
        bar.removeFromLeft (10);
        status.setBounds (bar);
        editor->setTopLeftPosition (0, barHeight);
    }

    bool isInterestedInFileDrag (const juce::StringArray& files) override { return files.size() == 1; }
    void filesDropped (const juce::StringArray& files, int, int) override { loadFile (juce::File (files[0])); }

    void loadFile (const juce::File& file)
    {
        if (! player.load (file))
        {
            status.setText ("Can't read " + file.getFileName() + ". Try a WAV or AIFF file.", juce::dontSendNotification);
            play.setEnabled (player.isLoaded());
            play.setButtonText ("Play");
            return;
        }

        status.setText ("Looping " + file.getFileName(), juce::dontSendNotification);
        play.setEnabled (true);
        player.play();
        play.setButtonText ("Stop");
    }

private:
    static constexpr int barHeight = 42;

    void componentMovedOrResized (juce::Component&, bool, bool wasResized) override
    {
        if (wasResized)
            setSize (editor->getWidth(), editor->getHeight() + barHeight);
    }

    void togglePlayback()
    {
        if (player.isPlaying())
            player.stop();
        else
            player.play();

        play.setButtonText (player.isPlaying() ? "Stop" : "Play");
    }

    void chooseFile()
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose an audio file to loop", juce::File(), player.getSupportedFiles());
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe = juce::Component::SafePointer (this)] (const juce::FileChooser& result)
                              {
                                  if (safe != nullptr && result.getResult().existsAsFile())
                                      safe->loadFile (result.getResult());
                              });
    }

    void showAudioSettings()
    {
        auto selector = std::make_unique<juce::AudioDeviceSelectorComponent> (devices, 0, 0, 2, 2, false, false, true, false);
        selector->setSize (480, 320);

        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned (selector.release());
        options.dialogTitle = "Audio settings";
        options.dialogBackgroundColour = juce::Colour (0xff1b1d1c);
        options.resizable = false;
        options.launchAsync();
    }

    juce::TimeSliceThread readThread { "Audio file reader" };
    std::unique_ptr<juce::AudioProcessor> processor;
    LoopPlayer player;
    juce::AudioDeviceManager devices;
    juce::AudioSourcePlayer output;
    juce::String deviceError;

    std::unique_ptr<juce::AudioProcessorEditor> editor;
    juce::TextButton open { "Open" }, play { "Play" }, audio { "Audio settings" };
    juce::Label status;
    std::unique_ptr<juce::FileChooser> chooser;
};

class StandaloneApp final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return JucePlugin_Name; }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const juce::String& commandLine) override
    {
        window = std::make_unique<Window> (getApplicationName());

        if (const auto path = commandLine.unquoted(); juce::File::isAbsolutePath (path) && juce::File (path).existsAsFile())
            window->bench().loadFile (juce::File (path));
    }

    void shutdown() override { window = nullptr; }

private:
    class Window final : public juce::DocumentWindow
    {
    public:
        explicit Window (const juce::String& name)
            : DocumentWindow (name, juce::Colour (0xff1b1d1c), closeButton | minimiseButton)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new TestBench(), true);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }

        TestBench& bench() { return *static_cast<TestBench*> (getContentComponent()); }
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    std::unique_ptr<Window> window;
};
}

START_JUCE_APPLICATION (revrev::StandaloneApp)
