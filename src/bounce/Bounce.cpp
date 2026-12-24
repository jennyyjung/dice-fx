#include "Bounce.h"

#include <juce_audio_formats/juce_audio_formats.h>

namespace revrev
{
namespace
{
std::shared_ptr<const Clip> readClip (const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));

    if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
        return {};

    auto clip = std::make_shared<Clip>();
    const auto length = static_cast<int> (juce::jmin (static_cast<double> (reader->lengthInSamples), Bounce::maxSeconds * reader->sampleRate));
    clip->name = file.getFileNameWithoutExtension();
    clip->sampleRate = reader->sampleRate;
    clip->audio.setSize (2, length);
    clip->wasCut = length < reader->lengthInSamples;

    if (! reader->read (&clip->audio, 0, length, 0, true, true))
        return {};

    if (reader->numChannels == 1)
        clip->audio.copyFrom (1, 0, clip->audio, 0, 0, length);

    clip->peaks = findPeaks (clip->audio, clip->sampleRate);
    return clip;
}
}

Bounce::Bounce (std::function<Settings()> getSettings, std::function<double()> getBpm)
    : currentSettings (std::move (getSettings)), currentBpm (std::move (getBpm))
{
}

Bounce::~Bounce()
{
    stopTimer();
    shouldStop = true;

    if (worker != nullptr)
        worker->removeAllJobs (true, -1);
}

juce::File Bounce::defaultFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("RevRev Bounces");
}

juce::ThreadPool& Bounce::getWorker()
{
    if (worker == nullptr)
        worker = std::make_unique<juce::ThreadPool> (juce::ThreadPoolOptions {}.withThreadName ("RevRev bounce").withNumberOfThreads (1));

    return *worker;
}

void Bounce::load (const juce::File& file)
{
    problem.clear();
    loading = true;
    startTimerHz (20);

    getWorker().addJob ([this, file, request = ++lastRequest]
                        {
                            auto loaded = shouldStop ? nullptr : readClip (file);
                            const std::scoped_lock scoped (results.mutex);
                            results.clip = std::move (loaded);
                            results.clipRequest = request;
                            results.clipDone = true;
                        });
}

void Bounce::startCatch()
{
    problem.clear();
    preview.stop();
    catcher.arm (sampleRate, maxSeconds);
    wantsAudio = true;
    expectAudio();
    startTimerHz (20);
}

void Bounce::stopCatch()
{
    catcher.stop();
    checkForAudio = false;
    problem.clear();
    wantsAudio = clip != nullptr;
}

void Bounce::play()
{
    if (reverse == nullptr)
        return;

    problem.clear();
    preview.start();
    expectAudio();
}

void Bounce::expectAudio()
{
    checkForAudio = true;
    blocksWhenAsked = blocksProcessed;
    askedAt = juce::Time::getMillisecondCounter();
}

void Bounce::prepare (double newSampleRate)
{
    if (! juce::exactlyEqual (sampleRate.load(), newSampleRate))
        catcher.stop();

    sampleRate = newSampleRate;
    preview.prepare (newSampleRate);
}

void Bounce::play (juce::AudioBuffer<float>& output) noexcept
{
    blocksProcessed.fetch_add (1, std::memory_order_relaxed);
    preview.process (output);
}

void Bounce::setClip (std::shared_ptr<const Clip> newClip)
{
    preview.stop();
    preview.setSound ({});
    clip = std::move (newClip);
    reverse = nullptr;
    wantsAudio = true;
}

bool Bounce::isUpToDate() const
{
    return reverse != nullptr && renderedClip == clip && ! rendering
        && renderedSettings == currentSettings() && std::abs (renderedBpm - currentBpm()) < 0.001;
}

void Bounce::renderIfNeeded()
{
    if (clip == nullptr || rendering)
        return;

    const auto settings = currentSettings();
    const auto bpm = currentBpm();

    if (renderedClip == clip && renderedSettings == settings && std::abs (renderedBpm - bpm) < 0.001)
        return;

    renderedClip = clip;
    renderedSettings = settings;
    renderedBpm = bpm;
    rendering = true;

    getWorker().addJob ([this, source = clip, settings, bpm]
                        {
                            auto rendered = renderReverse (source, settings, bpm, shouldStop);
                            const std::scoped_lock scoped (results.mutex);
                            results.reverse = std::move (rendered);
                            results.reverseDone = true;
                        });
}

void Bounce::timerCallback()
{
    preview.collectGarbage();

    if (catcher.getState() == Catcher::State::finished)
    {
        const auto rate = catcher.getSampleRate();
        auto caught = std::make_shared<Clip>();
        caught->name = "Catch";
        caught->sampleRate = rate;
        caught->audio = catcher.take();
        caught->peaks = findPeaks (caught->audio, rate);

        if (caught->audio.getNumSamples() > 0)
        {
            ++lastRequest; // a file that is still loading no longer matters
            loading = false;
            setClip (std::move (caught));
        }
    }

    {
        std::shared_ptr<const Clip> newClip;
        std::shared_ptr<const Reverse> newReverse;
        bool clipDone = false, reverseDone = false;

        {
            const std::scoped_lock scoped (results.mutex);
            clipDone = std::exchange (results.clipDone, false) && results.clipRequest == lastRequest;
            reverseDone = std::exchange (results.reverseDone, false);
            newClip = std::move (results.clip);
            newReverse = std::move (results.reverse);
        }

        if (clipDone)
        {
            loading = false;

            if (newClip != nullptr)
                setClip (std::move (newClip));
            else
                problem = "Can't read that file. Try a WAV or AIFF.";
        }

        if (reverseDone)
        {
            rendering = false;

            if (newReverse != nullptr && newReverse->source == clip)
            {
                reverse = std::move (newReverse);
                preview.setSound (reverse);
            }
        }
    }

    renderIfNeeded();

    if (checkForAudio && juce::Time::getMillisecondCounter() - askedAt > 700)
    {
        checkForAudio = false;

        if (blocksProcessed == blocksWhenAsked)
            problem = "No audio from your DAW. Press play there.";
    }
    else if (! checkForAudio && blocksProcessed != blocksWhenAsked && problem.startsWith ("No audio"))
    {
        problem.clear();
    }

    if (clip == nullptr && ! loading && catcher.getState() == Catcher::State::idle)
        stopTimer();
}

juce::File Bounce::writeFile (const juce::File& folder)
{
    if (reverse == nullptr)
        return {};

    if (written == reverse && writtenFile.existsAsFile())
        return writtenFile;

    if (! folder.createDirectory())
        return {};

    const auto name = juce::File::createLegalFileName (reverse->source->name + " reverse").trim();
    const auto file = folder.getNonexistentChildFile (name, ".wav");

    // Tells samplers and DAWs that read it how the file fits the beat.
    const std::unordered_map<juce::String, juce::String> tempo {
        { juce::WavAudioFormat::acidizerFlag, "1" },
        { juce::WavAudioFormat::acidStretch, "1" },
        { juce::WavAudioFormat::acidBeats, juce::String (reverse->totalBars * 4) },
        { juce::WavAudioFormat::acidNumerator, "4" },
        { juce::WavAudioFormat::acidDenominator, "4" },
        { juce::WavAudioFormat::acidTempo, juce::String (reverse->bpm, 4) },
    };

    bool complete = false;

    if (std::unique_ptr<juce::OutputStream> stream = file.createOutputStream(); stream != nullptr)
        if (const auto writer = juce::WavAudioFormat().createWriterFor (stream, juce::AudioFormatWriterOptions {}
                                                                                    .withSampleRate (reverse->source->sampleRate)
                                                                                    .withNumChannels (2)
                                                                                    .withBitsPerSample (24)
                                                                                    .withMetadataValues (tempo)))
            complete = writer->writeFromAudioSampleBuffer (reverse->audio, 0, reverse->audio.getNumSamples()) && writer->flush();

    if (! complete)
    {
        file.deleteFile();
        return {};
    }

    written = reverse;
    writtenFile = file;
    return file;
}
}
