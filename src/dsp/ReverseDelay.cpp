#include "ReverseDelay.h"

#include <limits>

namespace revrev
{
namespace
{
constexpr double maxSliceSeconds = 6.0;
constexpr double maxSpeed = 2.0;
constexpr double rampSeconds = 0.03;
constexpr double shortestSlice = 0.125; // 1/32

// Forwards, in quarter notes.
constexpr double predelay = 0.125;     // 1/32
constexpr double forwardsSlice = 0.25; // 1/16, only heard when the pitch is shifted
constexpr double pitchGrain = 0.125;   // 1/32, for Pitch on its own. Shorter follows the beat more closely, longer sounds smoother

constexpr double seamSeconds = 0.01;

float shapeAt (int pattern, double bar) noexcept { return patterns[static_cast<size_t> (pattern)].shape (bar); }

// Shapes only accept positions below 1.
double barFor (const Settings& settings, double bar) noexcept { return settings.mirrorBars ? juce::jmin (1.0 - bar, 1.0 - 1.0e-9) : bar; }

// The lower the Time pattern goes, the shorter the slices: the full length, a half or a quarter. All stay on the grid.
double shorten (double length, float shape) noexcept
{
    for (int halvings = juce::roundToInt (2.0f * (1.0f - shape)); halvings > 0 && length * 0.5 >= shortestSlice; --halvings)
        length *= 0.5;

    return length;
}
}

void ReverseDelay::prepare (double sampleRate, int maxBlockSize)
{
    clock.prepare (sampleRate);
    reverser.prepare (sampleRate, maxSliceSeconds, maxSpeed);
    shifter.prepare (sampleRate, pitchGrain * 60.0 / slowestBpm, maxSpeed);
    repeats.prepare (sampleRate, maxSliceSeconds);
    saturator.prepare (maxBlockSize);
    room.setSampleRate (sampleRate);
    room.reset();
    safety.prepare (sampleRate);
    wet.setSize (2, maxBlockSize);
    lanes.setSize (numLanes, maxBlockSize);
    beforeReverb.setSize (2, maxBlockSize);
    bend.prepare (sampleRate);

    for (auto* control : { &mix, &feedback, &drive, &reverb })
    {
        control->knob.reset (sampleRate, rampSeconds);
        control->pattern.prepare (sampleRate);
    }

    lastLength = 0.0;
    started = shifting = false;
    fresh = true;
    seamFade = juce::jmax (1, static_cast<int> (seamSeconds * sampleRate));
    seamPosition = 2 * seamFade;
}

void ReverseDelay::clear() noexcept
{
    reverser.clear();
    shifter.clear();
    repeats.clear();
    saturator.clear();
    room.reset();
    started = shifting = false;
}

// At very slow tempos a slice is halved until it fits the buffer, which keeps it on the beat.
double ReverseDelay::sliceQuarters (double wanted, double secondsPerQuarter) noexcept
{
    while (wanted * secondsPerQuarter > maxSliceSeconds)
        wanted *= 0.5;

    return wanted;
}

double ReverseDelay::getPitchLagSeconds (const Settings& settings, double secondsPerQuarter) noexcept
{
    const auto& o = settings.order;

    if (! settings.pitchOn || std::find (o.begin(), o.end(), Module::pitch) > std::find (o.begin(), o.end(), Module::time))
        return 0.0;

    return std::abs (std::exp2 (settings.semitones / 12.0) - 1.0) * (sliceQuarters (pitchGrain, secondsPerQuarter) * secondsPerQuarter + 2.0 * Reverser::fadeSeconds);
}

double ReverseDelay::getTailSeconds (const Settings& settings) const noexcept
{
    constexpr double reverbSeconds = 8.0;
    const auto secondsPerQuarter = lastSecondsPerQuarter.load (std::memory_order_relaxed);
    const auto slice = sliceQuarters (settings.quarterNotes, secondsPerQuarter) * secondsPerQuarter;
    const auto repeatsUntilSilent = settings.feedback > 0.001f ? std::log (0.001) / std::log (static_cast<double> (settings.feedback)) : 0.0;

    // The last slice can still be playing the sound for one slice after it stops.
    return slice * (2.0 + repeatsUntilSilent) + reverbSeconds;
}

void ReverseDelay::process (juce::AudioBuffer<float>& buffer, const Settings& settings, juce::AudioPlayHead* playHead) noexcept
{
    const auto numChannels = juce::jmin (2, buffer.getNumChannels());

    if (numChannels == 0 || wet.getNumSamples() == 0)
        return;

    clock.beginBlock (playHead);
    lastSecondsPerQuarter.store (clock.getSecondsPerQuarter(), std::memory_order_relaxed);
    barPosition.store (static_cast<float> (clock.getBar()), std::memory_order_relaxed);

    juce::Reverb::Parameters roomSettings;
    roomSettings.roomSize = 0.45f + 0.45f * settings.reverb;
    roomSettings.damping = 0.45f;
    roomSettings.wetLevel = 0.45f * settings.reverb;
    roomSettings.dryLevel = 0.0f; // added back after the reverb, so that the pattern can move it
    room.setParameters (roomSettings);

    mix.knob.setTargetValue (settings.mix);
    feedback.knob.setTargetValue (settings.feedback);
    drive.knob.setTargetValue (settings.drive);
    reverb.knob.setTargetValue (settings.reverb);

    if (fresh)
    {
        const auto bar = barFor (settings, clock.getBar());

        for (auto* control : { &mix, &feedback, &drive, &reverb })
            control->knob.setCurrentAndTargetValue (control->knob.getTargetValue());

        mix.pattern.snapTo (shapeAt (settings.patterns.mix, bar));
        feedback.pattern.snapTo (shapeAt (settings.patterns.feedback, bar));
        drive.pattern.snapTo (shapeAt (settings.patterns.drive, bar));
        reverb.pattern.snapTo (shapeAt (settings.patterns.reverb, bar));
        bend.snapTo (settings.pitchOn ? shapeAt (settings.patterns.pitch, bar) : 0.0f);
        order = settings.order;
        fresh = false;
    }

    for (int start = 0, length = 0; start < buffer.getNumSamples(); start += length)
    {
        length = juce::jmin (wet.getNumSamples(), buffer.getNumSamples() - start, samplesUntilSeamTurns (settings.order));
        std::array<float*, 2> channels {};

        for (int c = 0; c < numChannels; ++c)
            channels[static_cast<size_t> (c)] = buffer.getWritePointer (c, start);

        processChunk (channels.data(), numChannels, length, settings);
    }
}

// Starts a change of order, and makes it at the silent point in the middle.
int ReverseDelay::samplesUntilSeamTurns (const Order& wanted) noexcept
{
    if (seamPosition == 2 * seamFade && order != wanted)
        seamPosition = 0;

    if (seamPosition == seamFade && order != wanted)
    {
        // What Pitch remembers from its last place has nothing to do with the new one.
        if (isPitchPartOfTime (order))
        {
            shifter.clear();
            shifting = false;
        }

        order = wanted;
    }

    if (seamPosition < seamFade)
        return seamFade - seamPosition;

    return seamPosition < 2 * seamFade ? 2 * seamFade - seamPosition : std::numeric_limits<int>::max();
}

void ReverseDelay::fillSeam (int numSamples) noexcept
{
    if (seamPosition == 2 * seamFade)
        return;

    auto* gains = lanes.getWritePointer (seamLane);

    for (int i = 0; i < numSamples; ++i)
        gains[i] = static_cast<float> (std::abs (seamPosition + i - seamFade)) / static_cast<float> (seamFade);
}

void ReverseDelay::fadeAtSeam (int numSamples) noexcept
{
    if (seamPosition == 2 * seamFade)
        return;

    for (int c = 0; c < 2; ++c)
        juce::FloatVectorOperations::multiply (wet.getWritePointer (c), lanes.getReadPointer (seamLane), numSamples);
}

// The pattern opens and closes the way into the room, so the tail of an open moment rings on through a closed one.
void ReverseDelay::addReverb (int numSamples) noexcept
{
    const auto* sends = lanes.getReadPointer (reverbLane);

    for (int c = 0; c < 2; ++c)
    {
        beforeReverb.copyFrom (c, 0, wet, c, 0, numSamples);
        juce::FloatVectorOperations::multiply (wet.getWritePointer (c), sends, numSamples);
    }

    room.processStereo (wet.getWritePointer (0), wet.getWritePointer (1), numSamples);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto direct = 1.0f - 0.6f * reverb.knob.getNextValue() * sends[i];

        for (int c = 0; c < 2; ++c)
            wet.addSample (c, i, direct * beforeReverb.getSample (c, i));
    }
}

// Where every control is, sample by sample. The clock is a copy, so each module can follow the same stretch of the song.
void ReverseDelay::fillLanes (int numSamples, const Settings& settings) noexcept
{
    const auto& choice = settings.patterns;
    auto* mixes = lanes.getWritePointer (mixLane);
    auto* bends = lanes.getWritePointer (pitchLane);
    auto* feedbacks = lanes.getWritePointer (feedbackLane);
    auto* drives = lanes.getWritePointer (driveLane);
    auto* sends = lanes.getWritePointer (reverbLane);

    for (auto [i, now] = std::pair { 0, clock }; i < numSamples; ++i, now.advance())
    {
        const auto bar = barFor (settings, now.getBar());
        bends[i] = bend.next (settings.pitchOn ? shapeAt (choice.pitch, bar) : 0.0f);
        feedbacks[i] = feedback.knob.getNextValue() * feedback.pattern.next (shapeAt (choice.feedback, bar));
        mixes[i] = mix.knob.getNextValue() * mix.pattern.next (shapeAt (choice.mix, bar));
        drives[i] = drive.knob.getNextValue() * drive.pattern.next (shapeAt (choice.drive, bar));
        sends[i] = reverb.pattern.next (shapeAt (choice.reverb, bar));
    }
}

void ReverseDelay::playTime (int numSamples, const Settings& settings) noexcept
{
    const auto fullLength = sliceQuarters (settings.quarterNotes, clock.getSecondsPerQuarter());
    const auto samplesPerQuarter = clock.getSecondsPerQuarter() * clock.getSampleRate();
    const auto forwards = sliceQuarters (forwardsSlice, clock.getSecondsPerQuarter());
    const auto withPitch = isPitchPartOfTime (order);

    // A backwards slice always knows its interval, so when Pitch moves next to Time it doesn't have to wait for the next one.
    const auto octaves = withPitch || settings.backwards ? settings.semitones / 12.0 : 0.0;
    const auto* bends = lanes.getReadPointer (pitchLane);
    auto* left = wet.getWritePointer (0);
    auto* right = wet.getWritePointer (1);

    for (auto [i, now] = std::pair { 0, clock }; i < numSamples; ++i, now.advance())
    {
        const auto sliceQuarter = now.getQuarter() - settings.sliceShift;
        const auto length = settings.backwards ? shorten (fullLength, shapeAt (settings.patterns.time, barFor (settings, BeatClock::toBar (sliceQuarter)))) : forwards;

        // Slices start on the host's own grid, so they stay on the beat whatever the buffer size.
        const auto slice = std::floor (sliceQuarter / length + 1.0e-6);

        if (! started || ! juce::exactlyEqual (slice, lastSlice) || ! juce::exactlyEqual (length, lastLength)
            || settings.backwards != lastBackwards)
        {
            if (settings.backwards)
                reverser.startSlice (length * samplesPerQuarter, octaves);
            else
                reverser.startForwards (length * samplesPerQuarter, octaves, sliceQuarters (predelay, clock.getSecondsPerQuarter()) * samplesPerQuarter);

            lastBackwards = settings.backwards;
            started = true;
            lastSlice = slice;
            lastLength = length;
        }

        const auto output = reverser.process (left[i], right[i], withPitch ? bends[i] : 0.0f);
        left[i] = output[0];
        right[i] = output[1];
    }
}

// Pitch away from Time. It plays short pieces of the sound faster or slower, each one starting close to the present.
void ReverseDelay::shiftPitch (int numSamples, const Settings& settings) noexcept
{
    const auto samplesPerQuarter = clock.getSecondsPerQuarter() * clock.getSampleRate();
    const auto length = sliceQuarters (pitchGrain, clock.getSecondsPerQuarter());
    const auto octaves = settings.pitchOn ? settings.semitones / 12.0 : 0.0;
    const auto* bends = lanes.getReadPointer (pitchLane);
    auto* left = wet.getWritePointer (0);
    auto* right = wet.getWritePointer (1);

    for (auto [i, now] = std::pair { 0, clock }; i < numSamples; ++i, now.advance())
    {
        const auto grain = std::floor (now.getQuarter() / length + 1.0e-6);

        if (! shifting || ! juce::exactlyEqual (grain, lastGrain) || ! juce::exactlyEqual (length, lastGrainLength))
        {
            shifter.startForwards (length * samplesPerQuarter, octaves, 0.0);
            shifting = true;
            lastGrain = grain;
            lastGrainLength = length;
        }

        const auto output = shifter.process (left[i], right[i], bends[i]);
        left[i] = output[0];
        right[i] = output[1];
    }
}

void ReverseDelay::addRepeats (int numSamples, const Settings& settings) noexcept
{
    // The echo keeps the full length whatever the Time pattern does, so it repeats the rhythm instead of breaking it.
    repeats.setDelay (sliceQuarters (settings.quarterNotes, clock.getSecondsPerQuarter()) * clock.getSecondsPerQuarter() * clock.getSampleRate());

    const auto* feedbacks = lanes.getReadPointer (feedbackLane);
    auto* left = wet.getWritePointer (0);
    auto* right = wet.getWritePointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto output = repeats.process ({ left[i], right[i] }, feedbacks[i]);
        left[i] = output[0];
        right[i] = output[1];
    }
}

void ReverseDelay::processChunk (float* const* channels, int numChannels, int numSamples, const Settings& settings) noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        const auto* input = channels[juce::jmin (c, numChannels - 1)];
        auto* output = wet.getWritePointer (c);

        for (int i = 0; i < numSamples; ++i)
            output[i] = std::isfinite (input[i]) ? input[i] : 0.0f;
    }

    fillLanes (numSamples, settings);
    fillSeam (numSamples);

    for (const auto module : order)
    {
        fadeAtSeam (numSamples);

        switch (module)
        {
            case Module::time: playTime (numSamples, settings); break;
            case Module::pitch: if (! isPitchPartOfTime (order)) shiftPitch (numSamples, settings); break;
            case Module::feedback: addRepeats (numSamples, settings); break;
            case Module::drive: saturator.process (juce::dsp::AudioBlock<float> (wet).getSubBlock (0, static_cast<size_t> (numSamples)), lanes.getReadPointer (driveLane)); break;
            case Module::reverb: addReverb (numSamples); break;
        }
    }

    fadeAtSeam (numSamples);
    seamPosition = juce::jmin (2 * seamFade, seamPosition + numSamples);

    for (int i = 0; i < numSamples; ++i)
        clock.advance();

    const auto* mixes = lanes.getReadPointer (mixLane);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto amount = mixes[i];

        // At 0 the input is left exactly as it is.
        if (amount <= 0.0f && ! settings.wetOnly)
            continue;

        const auto angle = amount * juce::MathConstants<float>::halfPi;
        const auto dryGain = settings.wetOnly || amount >= 1.0f ? 0.0f : std::cos (angle);
        const auto wetGain = std::sin (angle);

        for (int c = 0; c < numChannels; ++c)
            channels[c][i] = dryGain * channels[c][i] + wetGain * wet.getSample (c, i);
    }

    if (! safety.process (channels, numChannels, numSamples))
        clear();
}
}
