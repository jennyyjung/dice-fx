#include "AllocationDetector.h"
#include "PluginProcessor.h"
#include "presets/Presets.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <limits>

using namespace revrev;

namespace
{
struct TestPlayHead final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (bpm);
        info.setPpqPosition (static_cast<double> (sample) * bpm / (60.0 * sampleRate));
        info.setIsPlaying (true);
        return info;
    }

    double bpm = 120.0, sampleRate = 48000.0;
    int64_t sample = 0;
};

using Source = std::function<float (int)>;

Source sine (double frequency, double sampleRate, float level)
{
    return [=] (int i) { return level * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * frequency * i / sampleRate)); };
}

Source noise (float level)
{
    auto random = std::make_shared<juce::Random> (1);
    return [=] (int) { return level * (random->nextFloat() * 2.0f - 1.0f); };
}

juce::AudioBuffer<float> render (const Settings& settings, double sampleRate, int blockSize, double seconds, const Source& source, bool playing = true)
{
    ReverseDelay engine;
    engine.prepare (sampleRate, blockSize);
    TestPlayHead playHead;
    playHead.sampleRate = sampleRate;

    juce::AudioBuffer<float> audio (2, static_cast<int> (seconds * sampleRate));

    for (int i = 0; i < audio.getNumSamples(); ++i)
    {
        const auto x = source (i);
        audio.setSample (0, i, x);
        audio.setSample (1, i, x);
    }

    for (int start = 0; start < audio.getNumSamples(); start += blockSize)
    {
        juce::AudioBuffer<float> block (audio.getArrayOfWritePointers(), 2, start, juce::jmin (blockSize, audio.getNumSamples() - start));
        playHead.sample = start;
        engine.process (block, settings, playing ? &playHead : nullptr);
    }

    return audio;
}

float rms (const juce::AudioBuffer<float>& buffer, int start) { return buffer.getRMSLevel (0, start, buffer.getNumSamples() - start); }
}

TEST_CASE ("a slice plays the recent past backwards")
{
    Reverser reverser;
    reverser.prepare (48000.0, 1.0, 2.0);
    const auto source = noise (0.5f);
    std::vector<float> input, output;

    for (int i = 0; i < 48000; ++i)
    {
        if (i % 12000 == 0)
            reverser.startSlice (12000.0, 0.0);

        input.push_back (source (i));
        output.push_back (reverser.process (input.back(), 0.0f, 1.0f)[0]);
    }

    for (int slice = 1; slice < 4; ++slice)
        for (int n = 960; n < 12000; n += 97)
            REQUIRE (output[static_cast<size_t> (slice * 12000 + n)] == input[static_cast<size_t> (slice * 12000 - 1 - n)]);
}

TEST_CASE ("pitch moves the reversed sound by the chosen interval")
{
    const auto semitones = GENERATE (-12, -5, 7, 12);
    constexpr double rate = 48000.0, frequency = 400.0;
    const auto audio = render ({ .mix = 1.0f, .quarterNotes = 2.0, .semitones = semitones }, rate, 512, 4.0, sine (frequency, rate, 0.3f));

    // Count zero crossings well inside the slice that runs from 3 s to 4 s.
    int crossings = 0;
    for (int i = 146400; i < 189600; ++i)
        crossings += (audio.getSample (0, i) < 0.0f) != (audio.getSample (0, i + 1) < 0.0f) ? 1 : 0;

    const auto measured = crossings / 2.0 / 0.9;
    const auto expected = frequency * std::exp2 (semitones / 12.0);
    CAPTURE (semitones, measured, expected);
    CHECK (std::abs (measured / expected - 1.0) < 0.01);
}

TEST_CASE ("the result doesn't depend on the buffer size")
{
    const auto rate = GENERATE (44100.0, 48000.0, 96000.0);
    const auto blockSize = GENERATE (32, 441, 2048);
    const Settings settings { .mix = 0.7f, .quarterNotes = 0.5, .semitones = 7, .feedback = 0.6f, .drive = 0.4f, .reverb = 0.0f };
    const auto a = render (settings, rate, 512, 2.0, noise (0.3f));
    const auto b = render (settings, rate, blockSize, 2.0, noise (0.3f));

    auto worst = 0.0f;
    for (int i = 0; i < a.getNumSamples(); ++i)
        worst = juce::jmax (worst, std::abs (a.getSample (0, i) - b.getSample (0, i)));

    CAPTURE (rate, blockSize);
    CHECK (worst < 1.0e-3f);
}

TEST_CASE ("it keeps running when the host gives no tempo")
{
    const auto audio = render ({ .mix = 1.0f }, 48000.0, 256, 3.0, sine (300.0, 48000.0, 0.3f), false);
    CHECK (rms (audio, 48000) > 0.1f);
}

TEST_CASE ("slice edges don't click")
{
    const auto time = GENERATE (0.125, 0.25, 1.0);
    const auto audio = render ({ .mix = 1.0f, .quarterNotes = time }, 48000.0, 256, 4.0, sine (200.0, 48000.0, 0.5f));

    auto steepest = 0.0f;
    for (int i = 24000; i < audio.getNumSamples(); ++i)
        steepest = juce::jmax (steepest, std::abs (audio.getSample (0, i) - audio.getSample (0, i - 1)));

    // The tone itself moves by at most 0.0131 per sample.
    CAPTURE (time, steepest);
    CHECK (steepest < 0.0131f * 1.6f);
}

TEST_CASE ("full feedback stays bounded, dies away and leaves no DC")
{
    constexpr double rate = 44100.0;
    const auto tone = sine (200.0, rate, 1.0f);
    const auto offsetTone = [&] (int i) { return i < 20 * 44100 ? 0.8f * tone (i) + 0.2f : 0.0f; };
    const auto audio = render ({ .mix = 1.0f, .quarterNotes = 0.5, .feedback = maxFeedback, .drive = 1.0f, .reverb = 1.0f }, rate, 512, 40.0, offsetTone);

    CHECK (audio.getMagnitude (0, audio.getNumSamples()) <= 0.8912510f);
    CHECK (audio.getMagnitude (39 * 44100, 44100) < 0.001f);
}

TEST_CASE ("drive changes the character, not the loudness")
{
    const auto level = GENERATE (0.1f, 0.25f);
    const auto reference = rms (render ({ .mix = 1.0f }, 48000.0, 512, 3.0, sine (220.0, 48000.0, level)), 48000);

    for (const auto amount : { 0.1f, 0.25f, 0.5f, 0.75f, 1.0f })
    {
        const auto driven = rms (render ({ .mix = 1.0f, .drive = amount }, 48000.0, 512, 3.0, sine (220.0, 48000.0, level)), 48000);
        const auto change = juce::Decibels::gainToDecibels (driven / reference);
        CAPTURE (level, amount, change);
        CHECK (std::abs (change) < 6.0f);
    }
}

TEST_CASE ("the output never exceeds -1 dBFS")
{
    const auto mix = GENERATE (0.0f, 0.5f, 1.0f);
    const auto audio = render ({ .mix = mix, .feedback = maxFeedback, .drive = 0.6f, .reverb = 0.8f }, 48000.0, 128, 5.0, noise (4.0f));
    CHECK (audio.getMagnitude (0, audio.getNumSamples()) <= 0.8912510f);
}

TEST_CASE ("invalid input mutes the output, then it recovers")
{
    const auto bad = GENERATE (std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), 1.0e30f);
    const auto tone = sine (300.0, 48000.0, 0.3f);
    const auto audio = render ({ .mix = 0.5f, .feedback = 0.8f, .drive = 0.5f, .reverb = 0.5f }, 48000.0, 256, 4.0,
                               [&] (int i) { return i == 60000 ? bad : tone (i); });

    for (int i = 0; i < audio.getNumSamples(); ++i)
        REQUIRE (std::isfinite (audio.getSample (0, i)));

    CHECK (std::abs (audio.getSample (0, 60000)) <= 0.0f);
    CHECK (rms (audio, 144000) > 0.1f);
}

TEST_CASE ("jumping between presets 200 times stays clean and never allocates")
{
    PluginProcessor processor;
    processor.setRateAndBufferSizeDetails (48000.0, 256);
    processor.prepareToPlay (48000.0, 256);

    const auto source = noise (0.5f);
    juce::Random random (3);
    juce::AudioBuffer<float> block (2, 256);
    juce::MidiBuffer midi;
    int allocations = 0;
    auto peak = 0.0f;
    auto finite = true;

    for (int roll = 0; roll < 200; ++roll)
    {
        presets::applyFactory (processor.parameters, factoryPresets[static_cast<size_t> (random.nextInt (static_cast<int> (factoryPresets.size())))]);

        for (int b = 0; b < 20; ++b)
        {
            for (int i = 0; i < 256; ++i)
            {
                block.setSample (0, i, source (i));
                block.setSample (1, i, source (i));
            }

            const AllocationDetector detector;
            processor.processBlock (block, midi);
            allocations += detector.count();
            peak = juce::jmax (peak, block.getMagnitude (0, 256));
            finite = finite && std::isfinite (block.getRMSLevel (0, 0, 256));
        }
    }

    CHECK (finite);
    CHECK (peak <= 0.8912510f);
    CHECK (allocations == 0);
}

TEST_CASE ("factory presets are in range and all different")
{
    PluginProcessor processor;
    juce::StringArray seen;

    for (const auto& preset : factoryPresets)
    {
        presets::applyFactory (processor.parameters, preset);
        CHECK (presets::currentName (processor.parameters) == preset.name);

        const auto value = [&] (const char* id) { return processor.parameters.getRawParameterValue (id)->load(); };
        CHECK (std::abs (value (ParamID::mix) - preset.mix) < 1.0e-4f);
        CHECK (juce::roundToInt (value (ParamID::time)) == preset.time);
        CHECK (juce::roundToInt (value (ParamID::pitch)) == preset.semitones);
        CHECK (std::abs (value (ParamID::feedback) - preset.feedback) < 1.0e-4f);
        CHECK (std::abs (value (ParamID::drive) - preset.drive) < 1.0e-4f);
        CHECK (std::abs (value (ParamID::reverb) - preset.reverb) < 1.0e-4f);

        CHECK (juce::roundToInt (value (ParamID::mixPattern)) == preset.patterns.mix);
        CHECK (juce::roundToInt (value (ParamID::timePattern)) == preset.patterns.time);
        CHECK (juce::roundToInt (value (ParamID::pitchPattern)) == preset.patterns.pitch);
        CHECK (juce::roundToInt (value (ParamID::feedbackPattern)) == preset.patterns.feedback);
        CHECK (juce::roundToInt (value (ParamID::drivePattern)) == preset.patterns.drive);
        CHECK (juce::roundToInt (value (ParamID::reverbPattern)) == preset.patterns.reverb);

        juce::String fingerprint;
        for (const auto* id : ParamID::knobs)
            fingerprint << value (id) << ' ';
        for (const auto* id : ParamID::patterns)
            fingerprint << value (id) << ' ';
        CHECK (seen.addIfNotAlreadyThere (fingerprint));
    }
}

TEST_CASE ("your own presets save, load, and survive a damaged file")
{
    const juce::TemporaryFile temp (".revrev");
    PluginProcessor first, second;
    presets::applyFactory (first.parameters, factoryPresets[1]);
    first.parameters.getParameter (ParamID::order)->setValueNotifyingHost (0.4f);
    REQUIRE (presets::save (first.parameters, temp.getFile()));
    REQUIRE (presets::load (second.parameters, temp.getFile()));

    for (int i = 0; i < first.getParameters().size(); ++i)
        CHECK (std::abs (first.getParameters()[i]->getValue() - second.getParameters()[i]->getValue()) < 1.0e-5f);

    // A preset saved before patterns, switches and moving existed plays steadily, with everything on, in the standard order.
    REQUIRE (temp.getFile().replaceWithText (R"(<RevRevPreset mix="0.5" time="4" pitch="0" feedback="0.3" drive="0" reverb="0.2"/>)"));
    REQUIRE (juce::roundToInt (first.parameters.getRawParameterValue (ParamID::order)->load()) != 0);
    REQUIRE (presets::load (first.parameters, temp.getFile()));
    for (const auto* id : ParamID::patterns)
        CHECK (juce::roundToInt (first.parameters.getRawParameterValue (id)->load()) == 0);
    for (const auto* id : ParamID::switches)
        CHECK (first.parameters.getRawParameterValue (id)->load() > 0.5f);
    CHECK (juce::roundToInt (first.parameters.getRawParameterValue (ParamID::order)->load()) == 0);

    // So does one saved under the plugin's old name.
    REQUIRE (temp.getFile().replaceWithText (R"(<DiceFXPreset mix="0.5" time="4" pitch="0" feedback="0.3" drive="0" reverb="0.2"/>)"));
    CHECK (presets::load (first.parameters, temp.getFile()));

    REQUIRE (temp.getFile().replaceWithText ("<RevRevPreset mix=\"0.1\"/>"));
    CHECK_FALSE (presets::load (second.parameters, temp.getFile()));
    CHECK (std::abs (second.parameters.getRawParameterValue (ParamID::mix)->load() - factoryPresets[1].mix) < 1.0e-4f);
}

TEST_CASE ("presets from before the plugin was renamed stay in the list")
{
    const juce::TemporaryFile temp;
    const auto documents = temp.getFile(), folder = documents.getChildFile ("RevRev Presets");
    REQUIRE (folder.getChildFile ("New.revrev").create().wasOk());
    REQUIRE (folder.getChildFile ("Copied.dicefx").create().wasOk());
    REQUIRE (documents.getChildFile ("Dice FX Presets/Old.dicefx").create().wasOk());
    REQUIRE (folder.getChildFile ("notes.txt").create().wasOk());

    juce::StringArray names;
    for (const auto& file : presets::findPresets (folder))
        names.add (file.getFileName());
    names.sort (false);
    CHECK (names == juce::StringArray { "Copied.dicefx", "New.revrev", "Old.dicefx" });
    CHECK (documents.deleteRecursively());
}

TEST_CASE ("freezing gives the same result as playing live")
{
    const auto preset = GENERATE (range (1, 11));
    const auto& values = factoryPresets[static_cast<size_t> (preset)];
    const Settings settings { .mix = values.mix, .quarterNotes = divisions[static_cast<size_t> (values.time)].quarterNotes,
                              .semitones = values.semitones, .feedback = values.feedback, .drive = values.drive, .reverb = values.reverb, .patterns = values.patterns };

    // Hosts often render offline with a different buffer size than they play with.
    const auto live = render (settings, 48000.0, 480, 4.0, noise (0.3f));
    const auto frozen = render (settings, 48000.0, 1024, 4.0, noise (0.3f));

    auto worst = 0.0f;
    for (int i = 0; i < live.getNumSamples(); ++i)
        worst = juce::jmax (worst, std::abs (live.getSample (0, i) - frozen.getSample (0, i)));

    CAPTURE (values.name, worst);
    CHECK (worst < 1.0e-3f);
}

TEST_CASE ("fully wet with every extra at 0, the level matches the input")
{
    const auto audio = render ({ .mix = 1.0f }, 48000.0, 512, 3.0, sine (220.0, 48000.0, 0.25f));
    const auto change = juce::Decibels::gainToDecibels (rms (audio, 48000) / (0.25f / juce::MathConstants<float>::sqrt2));
    CAPTURE (change);
    CHECK (std::abs (change) < 0.5f);
}

TEST_CASE ("the reported tail covers the real one")
{
    const auto feedback = GENERATE (0.0f, 0.5f, maxFeedback);
    const Settings settings { .mix = 1.0f, .quarterNotes = 1.0, .feedback = feedback, .reverb = 1.0f };

    ReverseDelay engine;
    engine.prepare (48000.0, 512);
    const auto tail = engine.getTailSeconds (settings);
    const auto audio = render (settings, 48000.0, 512, 2.0 + tail + 1.0, [tone = sine (300.0, 48000.0, 0.5f)] (int i) { return i < 96000 ? tone (i) : 0.0f; });

    CAPTURE (feedback, tail);
    CHECK (audio.getMagnitude (audio.getNumSamples() - 48000, 48000) < 0.5f * 0.0015f);
}

TEST_CASE ("every pattern stays between 0 and 1, moves, and is unlike the others")
{
    std::vector<std::vector<float>> seen;

    for (const auto& pattern : patterns)
    {
        std::vector<float> curve;
        for (int i = 0; i < 1600; ++i)
            curve.push_back (pattern.shape (i / 1600.0));

        const auto [low, high] = std::minmax_element (curve.begin(), curve.end());
        CAPTURE (pattern.name);
        CHECK (*low >= 0.0f);
        CHECK (*high <= 1.0f);
        CHECK (*high > 0.99f);
        CHECK ((seen.empty() ? *low > 0.99f : *low < 0.3f));
        CHECK (std::find (seen.begin(), seen.end(), curve) == seen.end());
        seen.push_back (curve);
    }
}

TEST_CASE ("a Dry/Wet pattern opens and closes the effect on the beat")
{
    // Pulse is open for the first half of each beat. At 120 BPM a beat is 24000 samples.
    const auto audio = render ({ .mix = 1.0f, .patterns = { .mix = 1 } }, 48000.0, 512, 4.0, [] (int i) { return i % 24000 < 12000 ? 0.0f : 0.3f; });

    for (int beat = 2; beat < 8; ++beat)
    {
        // The reversed slice puts the second half of the beat first, so the open half is loud and so is the dry half.
        CHECK (std::abs (audio.getSample (0, beat * 24000 + 6000) - 0.3f) < 0.03f);
        CHECK (std::abs (audio.getSample (0, beat * 24000 + 18000) - 0.3f) < 0.001f);
    }
}

TEST_CASE ("a pattern on any module changes the sound")
{
    const auto module = GENERATE (0, 1, 2, 3, 4, 5);
    const auto pattern = GENERATE (range (1, 15));
    Settings steady { .mix = 0.8f, .quarterNotes = 1.0, .semitones = 7, .feedback = 0.6f, .drive = 0.6f, .reverb = 0.5f };
    auto moving = steady;
    std::array<int*, 6> choices { &moving.patterns.mix, &moving.patterns.time, &moving.patterns.pitch, &moving.patterns.feedback, &moving.patterns.drive, &moving.patterns.reverb };
    *choices[static_cast<size_t> (module)] = pattern;

    auto a = render (steady, 48000.0, 512, 4.0, sine (300.0, 48000.0, 0.3f));
    const auto b = render (moving, 48000.0, 512, 4.0, sine (300.0, 48000.0, 0.3f));
    a.addFrom (0, 0, b, 0, 0, a.getNumSamples(), -1.0f);
    CAPTURE (module, patterns[static_cast<size_t> (pattern)].name);
    CHECK (rms (a, 96000) > 0.005f);
}

TEST_CASE ("patterns add no clicks")
{
    const auto module = GENERATE (0, 1, 2, 3);
    const auto pattern = GENERATE (range (1, 15));
    Settings settings { .mix = 1.0f, .quarterNotes = 1.0, .semitones = module == 2 ? 7 : 0, .feedback = module == 3 ? 0.6f : 0.0f };
    std::array<int*, 4> choices { &settings.patterns.mix, &settings.patterns.time, &settings.patterns.pitch, &settings.patterns.feedback };
    *choices[static_cast<size_t> (module)] = pattern;
    // The tone fades in, or its own sudden start would come back in the reversed slices and look like a click.
    const auto audio = render (settings, 48000.0, 256, 6.0, [tone = sine (200.0, 48000.0, 0.3f)] (int i)
                               { return tone (i) * juce::jmin (1.0f, static_cast<float> (i) / 48000.0f); });

    // A click bends the waveform far more sharply than the tone does. A bare step of this tone would bend it by up to 0.3.
    auto sharpest = 0.0f;
    for (int i = 24000; i < audio.getNumSamples(); ++i)
        sharpest = juce::jmax (sharpest, std::abs (audio.getSample (0, i) - 2.0f * audio.getSample (0, i - 1) + audio.getSample (0, i - 2)));

    CAPTURE (module, patterns[static_cast<size_t> (pattern)].name, sharpest);
    CHECK (sharpest < 0.003f);
}

TEST_CASE ("patterns don't depend on the buffer size")
{
    const auto pattern = GENERATE (range (1, 15));
    const Settings settings { .mix = 0.7f, .quarterNotes = 1.0, .semitones = 7, .feedback = 0.6f, .drive = 0.4f, .reverb = 0.6f,
                              .patterns = { pattern, pattern, pattern, pattern, pattern, pattern } };
    const auto a = render (settings, 44100.0, 480, 4.0, sine (300.0, 44100.0, 0.3f));
    const auto b = render (settings, 44100.0, 1024, 4.0, sine (300.0, 44100.0, 0.3f));

    auto worst = 0.0f;
    for (int i = 0; i < a.getNumSamples(); ++i)
        worst = juce::jmax (worst, std::abs (a.getSample (0, i) - b.getSample (0, i)));

    CAPTURE (patterns[static_cast<size_t> (pattern)].name, worst);
    CHECK (worst < 1.0e-3f);
}

TEST_CASE ("with Time off, the track plays forwards after a predelay")
{
    // Softened noise, because Drive's filter shifts the very top of the spectrum.
    auto smooth = 0.0f;
    const auto source = [&, bright = noise (0.3f)] (int i) { return smooth += 0.1f * (bright (i) - smooth); };
    std::vector<float> input;
    const auto audio = render ({ .mix = 1.0f, .quarterNotes = 0.5, .patterns = { .time = 6 }, .backwards = false }, 48000.0, 512, 3.0,
                               [&] (int i) { input.push_back (source (i)); return input[static_cast<size_t> (i)]; });

    // At 120 BPM, 1/32 is 3000 samples. Drive's filter adds a few more, so look for the best match nearby.
    auto best = 0.0;
    for (int delay = 2990; delay < 3020; ++delay)
    {
        double product = 0.0, energy = 0.0, reference = 0.0;
        for (int i = 48000; i < 96000; ++i)
        {
            const double x = input[static_cast<size_t> (i - delay)], y = audio.getSample (0, i);
            product += x * y;
            energy += y * y;
            reference += x * x;
        }
        best = juce::jmax (best, product / std::sqrt (energy * reference));
    }

    CHECK (best > 0.95);
}

TEST_CASE ("forwards, every pitch plays without gaps or clicks")
{
    const auto semitones = GENERATE (-12, -5, 0, 7, 12);
    const auto time = GENERATE (0.125, 1.0, 4.0);
    const auto audio = render ({ .mix = 1.0f, .quarterNotes = time, .semitones = semitones, .backwards = false }, 48000.0, 256, 8.0,
                               [tone = sine (200.0, 48000.0, 0.3f)] (int i) { return tone (i) * juce::jmin (1.0f, static_cast<float> (i) / 48000.0f); });

    auto sharpest = 0.0f;
    for (int i = 24000; i < audio.getNumSamples(); ++i)
        sharpest = juce::jmax (sharpest, std::abs (audio.getSample (0, i) - 2.0f * audio.getSample (0, i - 1) + audio.getSample (0, i - 2)));

    CAPTURE (semitones, time, sharpest);
    CHECK (sharpest < 0.003f);
    CHECK (rms (audio, 240000) > 0.1f);
}
