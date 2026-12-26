#include "AllocationDetector.h"
#include "PluginProcessor.h"
#include "presets/Presets.h"
#include "ui/PluginEditor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>
#include <juce_audio_formats/juce_audio_formats.h>

using namespace revrev;

namespace
{
constexpr double rate = 48000.0;
constexpr int beat = 24000; // at 120 BPM
constexpr int bar = beat * 4;
const std::atomic<bool> keepGoing { false };

std::shared_ptr<Clip> makeClip (int length, const std::function<float (int)>& sound, double sampleRate = rate)
{
    auto clip = std::make_shared<Clip>();
    clip->name = "Test";
    clip->sampleRate = sampleRate;
    clip->audio.setSize (2, length);

    for (int i = 0; i < length; ++i)
        for (int c = 0; c < 2; ++c)
            clip->audio.setSample (c, i, sound (i));

    clip->peaks = findPeaks (clip->audio, sampleRate);
    return clip;
}

float tone (int i) { return 0.4f * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * 220.0 * i / rate)); }
float hit (int i) { return tone (i) * std::exp (static_cast<float> (-i) / 6000.0f); }

Settings plain (double quarters = 4.0)
{
    Settings settings;
    settings.mix = 1.0f;
    settings.quarterNotes = quarters;
    return settings;
}

class Song final : public juce::AudioPlayHead
{
public:
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (120.0);
        info.setPpqPosition (quarter);
        info.setIsPlaying (playing);
        return info;
    }

    double quarter = 0.0;
    bool playing = true;
};

void writeWav (const juce::File& file, const juce::AudioBuffer<float>& audio)
{
    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
    const auto writer = juce::WavAudioFormat().createWriterFor (
        stream, juce::AudioFormatWriterOptions {}.withSampleRate (rate).withNumChannels (audio.getNumChannels()).withBitsPerSample (24));
    REQUIRE (writer != nullptr);
    REQUIRE (writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples()));
}

bool waitUntil (const std::function<bool()>& done)
{
    for (int i = 0; i < 500 && ! done(); ++i)
    {
        juce::Thread::sleep (10);
        juce::Timer::callPendingTimersSynchronously();
    }

    return done();
}
}

TEST_CASE ("the swell is the sound backwards, and ends exactly where the sound starts")
{
    const auto clip = makeClip (30000, hit);
    const auto reverse = renderReverse (clip, plain(), 120.0, keepGoing);
    REQUIRE (reverse != nullptr);
    CHECK (reverse->leadBars == 1);
    CHECK (reverse->leadSamples == bar);
    CHECK (reverse->audio.getNumSamples() == 2 * bar);

    float worst = 0.0f;

    for (int i = 0; i < 30000; ++i)
        worst = juce::jmax (worst, std::abs (reverse->audio.getSample (0, bar - 1 - i) - clip->audio.getSample (0, i)));

    CHECK (worst < 0.06f); // Drive's oversampling makes it about four samples late
    CHECK (reverse->audio.getMagnitude (bar + 10, bar - 10) < 0.001f);
}

TEST_CASE ("a sound on every beat leaves no ticks between the swells")
{
    const auto semitones = GENERATE (-12, 0); // an octave up, slices reach twice as far back, so a hit is heard twice
    CAPTURE (semitones);
    auto settings = plain (1.0);
    settings.semitones = semitones;
    const auto reverse = renderReverse (makeClip (bar, [] (int i) { return hit (i % beat) * (i % beat < 3000 ? 1.0f : 0.0f); }), settings, 120.0, keepGoing);

    // The hits are over well within a quarter of a beat, even an octave down, so the first half of every beat is silent.
    for (int quarter = -4; quarter < 3; ++quarter)
    {
        CAPTURE (quarter);
        CHECK (reverse->audio.getMagnitude (reverse->leadSamples + quarter * beat + 1000, beat / 2 - 1000) < 0.001f);
        CHECK (reverse->audio.getMagnitude (reverse->leadSamples + quarter * beat + beat / 2, beat / 2) > (quarter < -1 ? -1.0f : 0.1f));
    }
}

TEST_CASE ("reverb and feedback build up before the sound, in whole bars")
{
    auto settings = plain (1.0);
    settings.reverb = 0.8f;
    settings.feedback = 0.6f;
    const auto bpm = GENERATE (60.0, 97.3, 120.0, 174.0);
    CAPTURE (bpm);
    const auto reverse = renderReverse (makeClip (30000, hit), settings, bpm, keepGoing);
    const auto samplesPerBar = 240.0 / bpm * rate;
    CHECK (std::abs (reverse->leadSamples - reverse->leadBars * samplesPerBar) <= 1.0);
    CHECK (std::abs (reverse->audio.getNumSamples() - reverse->totalBars * samplesPerBar) <= 1.0);

    const auto quarter = static_cast<int> (samplesPerBar / 4.0);
    const auto level = [&] (int quartersBefore) { return reverse->audio.getRMSLevel (0, reverse->leadSamples - quartersBefore * quarter, quarter); };
    CHECK (level (4) > 0.0f);
    CHECK (level (1) > level (2));
    CHECK (level (2) > level (4));
    CHECK (reverse->audio.getMagnitude (0, 1) < 0.001f);
}

TEST_CASE ("patterns run forwards in a bounce")
{
    auto settings = plain (0.5);
    settings.patterns.mix = 5; // Rise
    const auto reverse = renderReverse (makeClip (bar * 2, tone), settings, 120.0, keepGoing);
    const auto level = [&] (int quarter) { return reverse->audio.getRMSLevel (0, reverse->leadSamples + quarter * beat, beat); };
    CHECK (level (0) < level (1));
    CHECK (level (1) < level (2));
    CHECK (level (2) < level (3));
    CHECK (level (4) < level (3) * 0.5f);
}

TEST_CASE ("a silent, a tiny and a slow clip all render")
{
    CHECK (renderReverse (makeClip (1000, [] (int) { return 0.0f; }), plain(), 120.0, keepGoing)->audio.getMagnitude (0, 2 * bar) < 1.0e-6f);
    CHECK (renderReverse (makeClip (1, [] (int) { return 0.5f; }), plain(), 120.0, keepGoing)->leadBars == 1);
    CHECK (renderReverse (makeClip (30000, hit), plain(), 20.0, keepGoing)->leadBars == 1);
}

TEST_CASE ("Catch starts at the first sound, or on the next bar if the song is already sounding")
{
    const auto alreadySounding = GENERATE (false, true);
    CAPTURE (alreadySounding);
    constexpr int blockSize = 512;
    Catcher catcher;
    Song song;
    song.quarter = 2.5;
    const auto soundStart = alreadySounding ? 0 : 10007;
    const auto expected = alreadySounding ? beat * 3 / 2 : soundStart;
    catcher.arm (rate, 5.0);
    REQUIRE (catcher.getState() == Catcher::State::waiting);

    juce::AudioBuffer<float> block (2, blockSize);
    int allocations = 0;

    for (int start = 0; start < bar + blockSize; start += blockSize)
    {
        song.playing = start < bar;

        for (int i = 0; i < blockSize; ++i)
            for (int c = 0; c < 2; ++c)
                block.setSample (c, i, start + i >= soundStart && song.playing ? 0.1f + static_cast<float> (start + i) * 1.0e-6f : 0.0f);

        const AllocationDetector detector;
        catcher.capture (block, &song);
        allocations += detector.count();
        song.quarter += blockSize / static_cast<double> (beat);
    }

    CHECK (allocations == 0);
    REQUIRE (catcher.getState() == Catcher::State::finished); // because the song stopped
    const auto audio = catcher.take();
    REQUIRE (audio.getNumSamples() > beat);
    CHECK (std::abs (audio.getSample (0, 0) - (0.1f + static_cast<float> (expected) * 1.0e-6f)) < 1.5e-6f);
    CHECK (catcher.getState() == Catcher::State::idle);
}

TEST_CASE ("Catch stops when it is full, and can be called off")
{
    Catcher catcher;
    juce::AudioBuffer<float> block (1, 512);
    block.clear();
    block.applyGain (0.0f);

    for (int i = 0; i < 512; ++i)
        block.setSample (0, i, 0.5f);

    catcher.arm (rate, 0.05);

    for (int i = 0; i < 20; ++i)
        catcher.capture (block, nullptr);

    CHECK (catcher.getState() == Catcher::State::finished);
    const auto audio = catcher.take();
    CHECK (audio.getNumSamples() == 2400);
    CHECK (juce::exactlyEqual (audio.getSample (1, 0), 0.5f));

    catcher.arm (rate, 1.0);
    catcher.stop();
    CHECK (catcher.getState() == Catcher::State::idle);
}

TEST_CASE ("Preview replaces the track, stays safe and then leaves the output alone")
{
    const auto withOriginal = GENERATE (false, true);
    const auto clipRate = GENERATE (rate, 44100.0);
    CAPTURE (withOriginal, clipRate);
    const auto reverse = renderReverse (makeClip (20000, [] (int i) { return tone (i) * 2.4f; }, clipRate), plain (1.0), 120.0, keepGoing);
    PreviewPlayer player;
    player.prepare (rate);
    player.setBoth (withOriginal);
    player.setSound (reverse);

    juce::AudioBuffer<float> block (2, 512);
    const auto fill = [&] { for (int c = 0; c < 2; ++c) juce::FloatVectorOperations::fill (block.getWritePointer (c), 0.25f, 512); };
    fill();
    player.process (block);
    CHECK (juce::exactlyEqual (block.getSample (0, 511), 0.25f));

    player.start();
    int allocations = 0, blocks = 0;
    float loudest = 0.0f, worst = 0.0f;

    for (; player.isPlaying() && blocks < 2000; ++blocks)
    {
        fill();
        const AllocationDetector detector;
        player.process (block);
        allocations += detector.count();
        loudest = juce::jmax (loudest, block.getMagnitude (0, 512));

        // The first half beat has only the bounce in it.
        if (blocks > 0 && blocks < 20 && ! withOriginal && juce::exactlyEqual (clipRate, rate))
            for (int i = 0; i < 512; ++i)
                worst = juce::jmax (worst, std::abs (block.getSample (0, i) - reverse->audio.getSample (0, blocks * 512 + i)));
    }

    CHECK (allocations == 0);
    CHECK (worst < 1.0e-6f);
    CHECK (loudest <= 0.8913f);
    CHECK (std::abs (blocks * 512 / rate - reverse->audio.getNumSamples() / clipRate) < 0.05);

    for (int i = 0; i < 3; ++i)
        fill(), player.process (block);

    CHECK (juce::exactlyEqual (block.getSample (1, 0), 0.25f));
    CHECK (juce::exactlyEqual (block.getSample (1, 511), 0.25f));
}

TEST_CASE ("changing the sound during Preview doesn't click")
{
    const auto clip = makeClip (bar, tone);
    auto echoes = plain (1.0);
    echoes.feedback = 0.8f;
    PreviewPlayer player;
    player.prepare (rate);
    player.setSound (renderReverse (clip, plain (1.0), 120.0, keepGoing));
    juce::AudioBuffer<float> block (2, 512);
    std::vector<float> output;

    const auto run = [&] (int blocks)
    {
        for (int b = 0; b < blocks; ++b)
        {
            block.clear();
            player.process (block);
            output.insert (output.end(), block.getReadPointer (0), block.getReadPointer (0) + 512);
        }
    };

    player.start();
    run (220);
    player.setSound (renderReverse (clip, echoes, 120.0, keepGoing));
    run (20);
    player.collectGarbage();

    float step = 0.0f;
    for (size_t i = 1; i < output.size(); ++i)
        step = juce::jmax (step, std::abs (output[i] - output[i - 1]));

    CHECK (step < 0.06f); // the tone itself moves by 0.012, and louder with echoes
}

TEST_CASE ("a dropped file becomes a bounce that follows the paws, and one WAV per version")
{
    const juce::TemporaryFile temp (".wav");
    const auto folder = juce::File::createTempFile ("bounces");
    writeWav (temp.getFile(), makeClip (30000, hit)->audio);

    PluginProcessor processor;
    processor.prepareToPlay (rate, 512);
    auto& bounce = processor.bounce;
    CHECK (std::isfinite (processor.getTailLengthSeconds()));
    CHECK (bounce.writeFile (folder) == juce::File());

    bounce.load (temp.getFile());
    REQUIRE (waitUntil ([&] { return bounce.isUpToDate(); }));
    CHECK (std::isinf (processor.getTailLengthSeconds()));
    const auto first = bounce.getReverse();
    const auto file = bounce.writeFile (folder);
    CHECK (file.getFileName() == temp.getFile().getFileNameWithoutExtension() + " reverse.wav");
    CHECK (bounce.writeFile (folder) == file);

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    {
        const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        REQUIRE (reader != nullptr);
        CHECK (reader->bitsPerSample == 24);
        CHECK (reader->lengthInSamples == first->audio.getNumSamples());
        juce::AudioBuffer<float> read (2, first->audio.getNumSamples());
        reader->read (&read, 0, read.getNumSamples(), 0, true, true);
        CHECK (std::abs (read.getRMSLevel (0, 0, read.getNumSamples()) - first->audio.getRMSLevel (0, 0, read.getNumSamples())) < 1.0e-5f);
    }

    // Dry/Wet is not part of a bounce, so it must not make a new one.
    processor.parameters.getParameter (ParamID::mix)->setValueNotifyingHost (0.1f);
    CHECK (bounce.isUpToDate());

    processor.parameters.getParameter (ParamID::reverb)->setValueNotifyingHost (0.9f);
    CHECK_FALSE (bounce.isUpToDate());
    REQUIRE (waitUntil ([&] { return bounce.isUpToDate(); }));
    CHECK (bounce.getReverse() != first);
    const auto second = bounce.writeFile (folder);
    CHECK (second != file);
    CHECK (file.existsAsFile());

    const juce::TemporaryFile junk (".wav");
    REQUIRE (junk.getFile().replaceWithText ("not audio"));
    const auto clip = bounce.getClip();
    bounce.load (junk.getFile());
    REQUIRE (waitUntil ([&] { return ! bounce.isBusy(); }));
    CHECK (bounce.getProblem().isNotEmpty());
    CHECK (bounce.getClip() == clip);

    folder.deleteRecursively();
}

TEST_CASE ("Catch and Preview work through the plugin")
{
    PluginProcessor processor;
    processor.setRateAndBufferSizeDetails (rate, 512);
    processor.prepareToPlay (rate, 512);
    auto& bounce = processor.bounce;
    juce::AudioBuffer<float> block (2, 512);
    juce::MidiBuffer midi;
    int position = 0;
    const auto run = [&] (int blocks, bool sound)
    {
        for (int b = 0; b < blocks; ++b, position += 512)
        {
            for (int i = 0; i < 512; ++i)
                for (int c = 0; c < 2; ++c)
                    block.setSample (c, i, sound ? tone (position + i) : 0.0f);

            processor.processBlock (block, midi);
        }
    };

    bounce.startCatch();
    run (10, false);
    CHECK (bounce.getCatchState() == Catcher::State::waiting);
    run (100, true);
    CHECK (bounce.getCatchState() == Catcher::State::recording);
    bounce.stopCatch();
    REQUIRE (waitUntil ([&] { return bounce.isUpToDate(); }));
    CHECK (std::abs (bounce.getClip()->audio.getNumSamples() - 51200) < 32);

    run (2000, false);
    CHECK (block.getMagnitude (0, 512) < 0.001f);
    bounce.play();
    float loudest = 0.0f;

    for (int b = 0; b < 1500 && bounce.getPreview().isPlaying(); ++b)
    {
        run (1, false);
        loudest = juce::jmax (loudest, block.getMagnitude (0, 512));
    }

    CHECK_FALSE (bounce.getPreview().isPlaying());
    CHECK (loudest > 0.1f);
}

TEST_CASE ("Preview says so when the DAW isn't running the plugin")
{
    PluginProcessor processor;
    processor.prepareToPlay (rate, 512);
    processor.bounce.startCatch();
    REQUIRE (waitUntil ([&] { return processor.bounce.getProblem().isNotEmpty(); }));
    juce::AudioBuffer<float> block (2, 512);
    block.clear();
    juce::MidiBuffer midi;
    processor.processBlock (block, midi);
    CHECK (waitUntil ([&] { return processor.bounce.getProblem().isEmpty(); }));
}

TEST_CASE ("render the window with a bounce to a picture", "[.screenshot]")
{
    const auto source = juce::File::getCurrentWorkingDirectory().getChildFile ("Vocal chop.wav");
    writeWav (source, makeClip (bar, [] (int i) { return hit (i % 24000) * (i < 72000 ? 1.0f : 0.5f); })->audio);
    PluginProcessor processor;
    presets::applyFactory (processor.parameters, factoryPresets[2]);
    processor.prepareToPlay (rate, 512);
    processor.bounce.load (source);
    REQUIRE (waitUntil ([&] { return processor.bounce.isUpToDate(); }));

    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
    const auto file = juce::File::getCurrentWorkingDirectory().getChildFile ("revrev-bounce.png");
    file.deleteFile();
    juce::FileOutputStream stream (file);
    REQUIRE (juce::PNGImageFormat().writeImageToStream (image, stream));
}

TEST_CASE ("Catch keeps a sound that is only in one channel")
{
    const auto channel = GENERATE (0, 1);
    Catcher catcher;
    juce::AudioBuffer<float> block (2, 512);
    block.clear();
    juce::FloatVectorOperations::fill (block.getWritePointer (channel), 0.5f, 512);
    catcher.arm (rate, 1.0);
    catcher.capture (block, nullptr);
    catcher.stop();
    CHECK (catcher.take().getNumSamples() == 512);
}

TEST_CASE ("a sound can be dropped anywhere on the window, as a file or as the place where it is")
{
    const auto asText = GENERATE (false, true);
    CAPTURE (asText);
    const auto folder = juce::File::createTempFile ("splice samples");
    REQUIRE (folder.createDirectory());
    const auto file = folder.getChildFile ("Kick & snare #1 100%.wav");
    writeWav (file, makeClip (30000, hit)->audio);

    PluginProcessor processor;
    processor.prepareToPlay (rate, 512);
    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    editor->setVisible (true);
    auto* files = dynamic_cast<juce::FileDragAndDropTarget*> (editor->getChildComponent (0));
    auto* text = dynamic_cast<juce::TextDragAndDropTarget*> (editor->getChildComponent (0));
    REQUIRE ((files != nullptr && text != nullptr));

    CHECK_FALSE (files->isInterestedInFileDrag ({ folder.getChildFile ("cover.png").getFullPathName() }));
    CHECK_FALSE (text->isInterestedInTextDrag ("https://splice.com/sounds/sample.wav"));
    CHECK_FALSE (text->isInterestedInTextDrag ("just words"));

    if (asText)
    {
        const auto address = juce::URL (file).toString (false);
        CAPTURE (address);
        REQUIRE (text->isInterestedInTextDrag (file.getFullPathName()));
        REQUIRE (text->isInterestedInTextDrag (address + "\r\n"));
        text->textDropped (address + "\r\n", 10, 10);
    }
    else
    {
        // A pack can bring its cover along.
        const juce::StringArray dragged { folder.getChildFile ("cover.png").getFullPathName(), file.getFullPathName() };
        REQUIRE (files->isInterestedInFileDrag (dragged));
        files->filesDropped (dragged, 10, 10);
    }

    REQUIRE (waitUntil ([&] { return processor.bounce.isUpToDate(); }));
    CHECK (processor.bounce.getClip()->name == file.getFileNameWithoutExtension());
    folder.deleteRecursively();
}

TEST_CASE ("a sound loads from a WAV that the DAW hasn't finished, and from Live's .asd next to it")
{
    // Sizes that are missing, unknown or too large are what a program leaves behind until it closes the file.
    const auto size = GENERATE (juce::uint32 { 0 }, juce::uint32 { 0xffffffff }, juce::uint32 { 5000000 });
    CAPTURE (size);
    const auto folder = juce::File::createTempFile ("consolidate");
    REQUIRE (folder.createDirectory());
    const auto file = folder.getChildFile ("1-Audio [2026-12-24 225801].wav");
    const auto original = makeClip (30000, hit);
    writeWav (file, original->audio);
    REQUIRE (folder.getChildFile (file.getFileName() + ".asd").replaceWithText ("analysis"));

    juce::MemoryBlock bytes;
    REQUIRE (file.loadFileAsData (bytes));
    auto* data = static_cast<char*> (bytes.getData());
    const auto findTag = [&] (const char* tag) { return static_cast<int> (std::search (data, data + bytes.getSize(), tag, tag + 4) - data); };
    const auto little = juce::ByteOrder::swapIfBigEndian (size);
    std::memcpy (data + 4, &little, 4);
    std::memcpy (data + findTag ("data") + 4, &little, 4);
    REQUIRE (file.replaceWithData (data, bytes.getSize()));

    // Otherwise this test proves nothing.
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> strict (formats.createReaderFor (file));
    CHECK ((strict == nullptr || strict->lengthInSamples == 0));

    PluginProcessor processor;
    processor.prepareToPlay (rate, 512);
    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    auto* target = dynamic_cast<juce::FileDragAndDropTarget*> (editor->getChildComponent (0));
    REQUIRE (target != nullptr);
    const juce::StringArray dragged { file.getFullPathName() + ".asd" };
    REQUIRE (target->isInterestedInFileDrag (dragged));
    target->filesDropped (dragged, 10, 10);

    REQUIRE (waitUntil ([&] { return processor.bounce.isUpToDate(); }));
    const auto clip = processor.bounce.getClip();
    CHECK (clip->name == file.getFileNameWithoutExtension());
    REQUIRE (clip->audio.getNumSamples() == original->audio.getNumSamples());

    auto worst = 0.0f;
    for (int i = 0; i < clip->audio.getNumSamples(); ++i)
        worst = juce::jmax (worst, std::abs (clip->audio.getSample (1, i) - original->audio.getSample (1, i)));
    CHECK (worst < 1.0e-6f);
    folder.deleteRecursively();
}

TEST_CASE ("a sound loads when its name says another format, and a problem says what is wrong")
{
    const juce::TemporaryFile temp (".aif");
    writeWav (temp.getFile(), makeClip (30000, hit)->audio);
    PluginProcessor processor;
    processor.prepareToPlay (rate, 512);
    processor.bounce.load (temp.getFile());
    REQUIRE (waitUntil ([&] { return processor.bounce.getClip() != nullptr; }));

    processor.bounce.load (temp.getFile().getSiblingFile ("gone.wav"));
    REQUIRE (waitUntil ([&] { return processor.bounce.getProblem().isNotEmpty(); }));
    CHECK (processor.bounce.getProblem().contains ("moved"));
}

TEST_CASE ("with Time on, the track always comes back backwards, one slice later")
{
    const auto index = GENERATE (range (0, 7));
    const auto startQuarter = GENERATE (0.0, 2.37);
    PluginProcessor processor;
    const auto set = [&] (const char* id, float value) { auto* p = processor.parameters.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (value)); };
    set (ParamID::mix, 1.0f);
    set (ParamID::time, static_cast<float> (index));
    for (const auto* id : { ParamID::feedback, ParamID::drive, ParamID::reverb, ParamID::pitch })
        set (id, 0.0f);

    Song song;
    processor.setPlayHead (&song);
    processor.setRateAndBufferSizeDetails (rate, 512);
    processor.prepareToPlay (rate, 512);

    juce::Random random (5);
    std::vector<float> input, output;
    juce::AudioBuffer<float> block (2, 512);
    juce::MidiBuffer midi;
    auto smooth = 0.0f;

    for (int start = 0; start < 4 * bar; start += 512)
    {
        song.quarter = startQuarter + start / static_cast<double> (beat);
        for (int i = 0; i < 512; ++i)
        {
            smooth += 0.1f * (random.nextFloat() - 0.5f - smooth);
            input.push_back (smooth);
            block.setSample (0, i, smooth);
            block.setSample (1, i, smooth);
        }
        processor.processBlock (block, midi);
        output.insert (output.end(), block.getReadPointer (0), block.getReadPointer (0) + 512);
    }

    const auto quarters = divisions[static_cast<size_t> (index)].quarterNotes;
    const auto slice = static_cast<int> (quarters * beat);
    const auto number = std::ceil ((startQuarter + 5.0) / quarters);
    const auto edge = juce::roundToInt ((number * quarters - startQuarter) * beat);

    auto best = 0.0;
    for (int late = -20; late <= 20; ++late)
    {
        double product = 0.0, energy = 0.0, reference = 0.0;
        for (int k = 1100; k < slice; ++k) // after the crossfade
        {
            const double x = input[static_cast<size_t> (edge - k + late)], y = output[static_cast<size_t> (edge + k)];
            product += x * y;
            energy += y * y;
            reference += x * x;
        }
        best = juce::jmax (best, product / std::sqrt (energy * reference));
    }

    CAPTURE (index, startQuarter, best);
    CHECK (best > 0.95);
}

TEST_CASE ("a clip consolidated in Live loads as the AIFF that Live writes")
{
    // The header is the one from a real file made by Live 12 on a Mac: 165375 frames of 24-bit stereo at 44.1 kHz.
    constexpr int frames = 165375;
    const auto folder = juce::File::createTempFile ("consolidate");
    REQUIRE (folder.createDirectory());
    const auto file = folder.getChildFile ("CTRL ME god pads [2026-12-26 123219].aif");
    const auto original = makeClip (frames, hit, 44100.0);

    {
        juce::FileOutputStream stream (file);
        REQUIRE (stream.openedOk());
        constexpr unsigned char header[] { 0x46, 0x4f, 0x52, 0x4d, 0x00, 0x0f, 0x24, 0x28, 0x41, 0x49, 0x46, 0x46, 0x43, 0x4f, 0x4d, 0x4d, 0x00, 0x00,
                                           0x00, 0x12, 0x00, 0x02, 0x00, 0x02, 0x85, 0xff, 0x00, 0x18, 0x40, 0x0e, 0xac, 0x44, 0x00, 0x00, 0x00, 0x00,
                                           0x00, 0x00, 0x53, 0x53, 0x4e, 0x44, 0x00, 0x0f, 0x24, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
        REQUIRE (stream.write (header, sizeof (header)));

        for (int i = 0; i < frames; ++i)
            for (int c = 0; c < 2; ++c)
            {
                const auto value = juce::roundToInt (original->audio.getSample (c, i) * 8388607.0f);
                for (const auto shift : { 16, 8, 0 })
                    stream.writeByte (static_cast<char> ((value >> shift) & 0xff));
            }
    }

    CHECK (file.getSize() == 54 + 992250);

    PluginProcessor processor;
    processor.prepareToPlay (rate, 512);
    const std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    auto* target = dynamic_cast<juce::FileDragAndDropTarget*> (editor->getChildComponent (0));
    REQUIRE (target != nullptr);
    const juce::StringArray dragged { file.getFullPathName() };
    REQUIRE (target->isInterestedInFileDrag (dragged));
    target->filesDropped (dragged, 10, 10);
    REQUIRE (waitUntil ([&] { return processor.bounce.isUpToDate(); }));

    const auto clip = processor.bounce.getClip();
    REQUIRE (clip->audio.getNumSamples() == frames);
    CHECK (juce::exactlyEqual (clip->sampleRate, 44100.0));

    auto worst = 0.0f;
    for (int i = 0; i < frames; ++i)
        worst = juce::jmax (worst, std::abs (clip->audio.getSample (0, i) - original->audio.getSample (0, i)));
    CHECK (worst < 1.0e-6f);
    folder.deleteRecursively();
}
