#include "ReverseRender.h"

namespace revrev
{
namespace
{
constexpr int blockSize = 512;
constexpr int maxLeadBars = 4;
constexpr double maxLeadSeconds = 16.0;
constexpr float audible = 0.01f; // -40 dB below the loudest moment
constexpr double quartersPerBar = 4.0;

class FixedTempo final : public juce::AudioPlayHead
{
public:
    FixedTempo (double tempo, double startQuarter) : bpm (tempo), quarter (startQuarter) {}

    void advance (double quarters) noexcept { quarter += quarters; }

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (bpm);
        info.setPpqPosition (quarter);
        info.setIsPlaying (true);
        return info;
    }

private:
    double bpm, quarter;
};
}

std::vector<float> findPeaks (const juce::AudioBuffer<float>& audio, double sampleRate)
{
    const auto step = juce::jmax (1, juce::roundToInt (sampleRate / peaksPerSecond));
    std::vector<float> peaks;
    peaks.reserve (static_cast<size_t> (audio.getNumSamples() / step + 1));

    for (int start = 0; start < audio.getNumSamples(); start += step)
        peaks.push_back (audio.getMagnitude (start, juce::jmin (step, audio.getNumSamples() - start)));

    return peaks;
}

std::shared_ptr<const Reverse> renderReverse (std::shared_ptr<const Clip> clip, Settings settings, double bpm, const std::atomic<bool>& shouldStop)
{
    settings.wetOnly = true;
    settings.mirrorBars = true;

    const auto clipLength = clip->audio.getNumSamples();
    const auto quartersPerSample = bpm / (60.0 * clip->sampleRate);
    const auto samplesPerBar = quartersPerBar / quartersPerSample;
    const auto clipBars = juce::jmax (1, static_cast<int> (std::ceil (clipLength / samplesPerBar - 1.0e-6)));
    const auto longestLead = juce::jlimit (1, maxLeadBars, static_cast<int> (maxLeadSeconds * clip->sampleRate / samplesPerBar));

    // Slices overlap while they crossfade. Backwards, that overlap would let the attack of a sound on the beat slip into
    // the slice before it, as a tick. So the slices start one crossfade late, and the result is moved to make up for it.
    const auto fade = juce::jmin (Reverser::fadeSeconds, settings.quarterNotes * 60.0 / bpm * 0.25) * clip->sampleRate;
    // They also wait for everything that Pitch still holds back, if it comes first.
    const auto speed = settings.pitchOn && isPitchPartOfTime (settings.order) ? std::exp2 (settings.semitones / 12.0) : 1.0;
    const auto lag = ReverseDelay::getPitchLagSeconds (settings, 60.0 / bpm) * clip->sampleRate;
    const auto shift = settings.backwards ? juce::roundToInt (lag + fade + fade / speed) : 0;

    if (settings.backwards)
        settings.sliceShift = (lag + fade - shift) * quartersPerSample;

    const auto total = clipLength + shift + juce::roundToInt (longestLead * samplesPerBar);

    juce::AudioBuffer<float> turned (2, total);
    turned.clear();

    for (int c = 0; c < 2; ++c)
    {
        turned.copyFrom (c, 0, clip->audio, c, 0, clipLength);
        turned.reverse (c, 0, clipLength);
    }

    // The first sample of the original has to land on a bar line, because that is where its swell ends.
    FixedTempo playHead (bpm, clipBars * quartersPerBar - (clipLength + shift) * quartersPerSample);
    ReverseDelay engine;
    engine.prepare (clip->sampleRate, blockSize);

    for (int start = 0; start < total; start += blockSize)
    {
        if (shouldStop.load (std::memory_order_relaxed))
            return {};

        const auto length = juce::jmin (blockSize, total - start);
        juce::AudioBuffer<float> block (turned.getArrayOfWritePointers(), 2, start, length);
        engine.process (block, settings, &playHead);
        playHead.advance (length * quartersPerSample);
    }

    // Start the swell where it becomes audible, rounded up to whole bars.
    const auto threshold = audible * turned.getMagnitude (0, total);
    const auto start = clipLength + shift;
    auto end = total;

    while (end > start && turned.getMagnitude (end - 1, 1) <= threshold)
        --end;

    const auto leadBars = juce::jlimit (1, longestLead, static_cast<int> (std::ceil ((end - start) / samplesPerBar - 1.0e-6)));

    auto reverse = std::make_shared<Reverse>();
    reverse->bpm = bpm;
    reverse->leadBars = leadBars;
    reverse->totalBars = leadBars + clipBars;
    reverse->leadSamples = juce::jmin (total - start, juce::roundToInt (leadBars * samplesPerBar));

    const auto used = reverse->leadSamples + clipLength;
    reverse->audio.setSize (2, juce::jmax (used, juce::roundToInt (reverse->totalBars * samplesPerBar)));
    reverse->audio.clear();

    for (int c = 0; c < 2; ++c)
    {
        reverse->audio.copyFrom (c, 0, turned, c, shift, used);
        reverse->audio.reverse (c, 0, used);
    }

    // A long tail may still be ringing where the lead is cut.
    reverse->audio.applyGainRamp (0, juce::jmin (reverse->leadSamples, juce::roundToInt (1.0 / quartersPerSample)), 0.0f, 1.0f);
    reverse->peaks = findPeaks (reverse->audio, clip->sampleRate);
    reverse->source = std::move (clip);
    return reverse;
}
}
