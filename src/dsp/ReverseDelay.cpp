#include "ReverseDelay.h"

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
    started = false;
    fresh = true;
}

void ReverseDelay::clear() noexcept
{
    reverser.clear();
    repeats.clear();
    saturator.clear();
    room.reset();
    started = false;
}

// At very slow tempos a slice is halved until it fits the buffer, which keeps it on the beat.
double ReverseDelay::sliceQuarters (double wanted, double secondsPerQuarter) noexcept
{
    while (wanted * secondsPerQuarter > maxSliceSeconds)
        wanted *= 0.5;

    return wanted;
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
        fresh = false;
    }

    for (int start = 0; start < buffer.getNumSamples(); start += wet.getNumSamples())
    {
        std::array<float*, 2> channels {};

        for (int c = 0; c < numChannels; ++c)
            channels[static_cast<size_t> (c)] = buffer.getWritePointer (c, start);

        processChunk (channels.data(), numChannels, juce::jmin (wet.getNumSamples(), buffer.getNumSamples() - start), settings);
    }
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

void ReverseDelay::processChunk (float* const* channels, int numChannels, int numSamples, const Settings& settings) noexcept
{
    const auto fullLength = sliceQuarters (settings.quarterNotes, clock.getSecondsPerQuarter());
    const auto samplesPerQuarter = clock.getSecondsPerQuarter() * clock.getSampleRate();
    const auto forwards = sliceQuarters (forwardsSlice, clock.getSecondsPerQuarter());
    const auto octaves = settings.semitones / 12.0;
    const auto& choice = settings.patterns;
    const auto clean = [] (float x) { return std::isfinite (x) ? x : 0.0f; };

    auto* wetLeft = wet.getWritePointer (0);
    auto* wetRight = wet.getWritePointer (1);
    auto* mixes = lanes.getWritePointer (mixLane);
    auto* drives = lanes.getWritePointer (driveLane);
    auto* sends = lanes.getWritePointer (reverbLane);

    // The echo keeps the full length whatever the Time pattern does, so it repeats the rhythm instead of breaking it.
    repeats.setDelay (fullLength * samplesPerQuarter);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto bar = barFor (settings, clock.getBar());
        const auto sliceQuarter = clock.getQuarter() - settings.sliceShift;
        const auto length = settings.backwards ? shorten (fullLength, shapeAt (choice.time, barFor (settings, BeatClock::toBar (sliceQuarter)))) : forwards;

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

        const auto left = clean (channels[0][i]);
        const auto right = numChannels > 1 ? clean (channels[1][i]) : left;
        const auto reversed = reverser.process (left, right, bend.next (settings.pitchOn ? shapeAt (choice.pitch, bar) : 0.0f));
        const auto output = repeats.process (reversed, feedback.knob.getNextValue() * feedback.pattern.next (shapeAt (choice.feedback, bar)));
        wetLeft[i] = output[0];
        wetRight[i] = output[1];
        mixes[i] = mix.knob.getNextValue() * mix.pattern.next (shapeAt (choice.mix, bar));
        drives[i] = drive.knob.getNextValue() * drive.pattern.next (shapeAt (choice.drive, bar));
        sends[i] = reverb.pattern.next (shapeAt (choice.reverb, bar));
        clock.advance();
    }

    saturator.process (juce::dsp::AudioBlock<float> (wet).getSubBlock (0, static_cast<size_t> (numSamples)), drives);
    addReverb (numSamples);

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
