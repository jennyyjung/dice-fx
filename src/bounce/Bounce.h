#pragma once

#include "Catcher.h"
#include "PreviewPlayer.h"

#include <functional>
#include <mutex>

namespace revrev
{
// Takes in a sound, keeps its reverse reverb up to date with the controls, previews it and writes it to a file.
// Everything is for the message thread, except where noted.
class Bounce final : private juce::Timer
{
public:
    Bounce (std::function<Settings()> getSettings, std::function<double()> getBpm);
    ~Bounce() override;

    static constexpr double maxSeconds = 60.0; // longer files are cut here

    void load (const juce::File&);
    void startCatch();
    void stopCatch();
    void play();
    void stopPlaying() { preview.stop(); }

    std::shared_ptr<const Clip> getClip() const { return clip; }
    std::shared_ptr<const Reverse> getReverse() const { return reverse; }
    const PreviewPlayer& getPreview() const { return preview; }
    void setBoth (bool both) { preview.setBoth (both); }
    Catcher::State getCatchState() const { return catcher.getState(); }
    double getCatchSeconds() const { return catcher.getSeconds(); }
    bool isBusy() const { return loading || rendering; }
    bool isUpToDate() const;
    juce::String getProblem() const { return problem; }

    static juce::File defaultFolder();

    // Writes the reverse reverb as a 24-bit WAV and returns the file, or an empty File if that failed.
    // Asking again for the same sound returns the same file.
    juce::File writeFile (const juce::File& folder = defaultFolder());

    // Any thread.
    bool needsAudio() const noexcept { return wantsAudio.load (std::memory_order_relaxed); }

    // Called by the processor.
    void prepare (double sampleRate);
    void capture (const juce::AudioBuffer<float>& input, juce::AudioPlayHead* playHead) noexcept { catcher.capture (input, playHead); }
    void play (juce::AudioBuffer<float>& output) noexcept;

private:
    void timerCallback() override;
    void setClip (std::shared_ptr<const Clip>);
    void renderIfNeeded();
    juce::ThreadPool& getWorker();

    std::function<Settings()> currentSettings;
    std::function<double()> currentBpm;

    Catcher catcher;
    PreviewPlayer preview;
    std::shared_ptr<const Clip> clip;
    std::shared_ptr<const Reverse> reverse, written;
    juce::File writtenFile;
    juce::String problem;
    Settings renderedSettings;
    double renderedBpm = 0.0;
    std::shared_ptr<const Clip> renderedClip;
    bool loading = false, rendering = false;

    std::atomic<double> sampleRate { 44100.0 };
    std::atomic<bool> wantsAudio { false };
    std::atomic<int> blocksProcessed { 0 };
    int blocksWhenAsked = 0;
    juce::uint32 askedAt = 0;
    bool checkForAudio = false;
    void expectAudio();

    // Handed over by the worker.
    struct Results
    {
        std::mutex mutex;
        std::shared_ptr<const Clip> clip;
        juce::String problem;
        std::shared_ptr<const Reverse> reverse;
        bool clipDone = false, reverseDone = false;
        int clipRequest = 0;
    } results;

    std::atomic<int> lastRequest { 0 };
    std::atomic<bool> shouldStop { false };
    std::unique_ptr<juce::ThreadPool> worker; // made on first use. Last, so it ends before what it uses

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Bounce)
};
}
