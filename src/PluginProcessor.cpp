#include "PluginProcessor.h"

#include "presets/Presets.h"
#include "ui/PluginEditor.h"

#if defined(__FAST_MATH__) || defined(_M_FP_FAST)
 #error "Fast-math removes the NaN checks that protect the output. Do not enable it."
#endif

namespace revrev
{
namespace
{
constexpr auto stateVersionKey = "stateVersion";
constexpr auto editorWidthKey = "editorWidth";
constexpr int stateVersion = 5;
constexpr auto stateTag = "DiceFX"; // the plugin's old name. Saved Live sets contain it, so it never changes
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, stateTag, createParameterLayout())
{
    for (size_t i = 0; i < values.size(); ++i)
        values[i] = parameters.getRawParameterValue (ParamID::knobs[i]);

    for (size_t i = 0; i < patternValues.size(); ++i)
        patternValues[i] = parameters.getRawParameterValue (ParamID::patterns[i]);

    for (size_t i = 0; i < switchValues.size(); ++i)
        switchValues[i] = parameters.getRawParameterValue (ParamID::switches[i]);

    orderValue = parameters.getRawParameterValue (ParamID::order);
    presets::startAtInit (parameters);
}

void PluginProcessor::prepareToPlay (double sampleRate, int maximumBlockSize)
{
    engine.prepare (sampleRate, juce::jmax (1, maximumBlockSize));
    bounce.prepare (sampleRate);
}

Settings PluginProcessor::readSettings() const noexcept
{
    const auto value = [this] (size_t index) { return values[index]->load (std::memory_order_relaxed); };
    const auto pattern = [this] (size_t index)
    { return juce::jlimit (0, static_cast<int> (patterns.size()) - 1, juce::roundToInt (patternValues[index]->load (std::memory_order_relaxed))); };
    const auto on = [this] (size_t index) { return switchValues[index]->load (std::memory_order_relaxed) >= 0.5f; };
    const auto division = juce::jlimit (0, static_cast<int> (divisions.size()) - 1, juce::roundToInt (value (1)));

    return { .mix = value (0),
             .quarterNotes = on (0) ? divisions[static_cast<size_t> (division)].quarterNotes : quarterNotesWithoutTime,
             .semitones = juce::roundToInt (value (2)),
             .feedback = on (2) ? value (3) : 0.0f,
             .drive = on (3) ? value (4) : 0.0f,
             .reverb = on (4) ? value (5) : 0.0f,
             .patterns = { .mix = pattern (0), .time = on (0) ? pattern (1) : 0, .pitch = pattern (2), .feedback = pattern (3), .drive = pattern (4), .reverb = pattern (5) },
             .backwards = on (0),
             .pitchOn = on (1),
             .order = orderFromNumber (juce::jlimit (0, numOrders - 1, juce::roundToInt (orderValue->load (std::memory_order_relaxed)))) };
}

// A bounce is only the effect, so the Dry/Wet paw doesn't matter. Its pattern does, because it shapes the sound.
Settings PluginProcessor::readBounceSettings() const noexcept
{
    auto settings = readSettings();
    settings.mix = 1.0f;
    return settings;
}

double PluginProcessor::getTailLengthSeconds() const
{
    // Hosts may stop calling a plugin that has gone quiet, which would leave Preview and Catch without audio.
    if (bounce.needsAudio())
        return std::numeric_limits<double>::infinity();

    return engine.getTailSeconds (readSettings());
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();

    return output == layouts.getMainInputChannelSet()
        && (output == juce::AudioChannelSet::stereo() || output == juce::AudioChannelSet::mono());
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    bounce.capture (buffer, getPlayHead());
    engine.process (buffer, readSettings(), getPlayHead());
    bounce.play (buffer);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor() { return new PluginEditor (*this); }

void PluginProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    state.setProperty (stateVersionKey, stateVersion, nullptr);
    state.setProperty (editorWidthKey, editorWidth.load(), nullptr);

    if (const auto xml = state.createXml())
        copyXmlToBinary (*xml, destination);
}

void PluginProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);

    if (xml == nullptr || ! xml->hasTagName (parameters.state.getType()))
        return;

    const auto state = juce::ValueTree::fromXml (*xml);
    editorWidth = static_cast<int> (state.getProperty (editorWidthKey, editorWidth.load()));
    parameters.replaceState (state);
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new revrev::PluginProcessor(); }
