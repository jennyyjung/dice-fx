#include "Presets.h"

namespace dicefx
{
namespace
{
// Positions in the patterns list.
enum { steady, pulse, offbeat, pump, pluck, rise, fall, wave, ripple, stutter, tresillo, clave, stairs, build, broken };
}

// The first four were chosen by ear and stay as they were. The other six follow their style and add patterns.
const std::array<FactoryPreset, 10> factoryPresets { {
    { "Low Tide", 0.53f, 6, -7, 0.19f, 0.11f, 0.47f },     // 1 bar
    { "Glass Swell", 0.43f, 5, 12, 0.26f, 0.12f, 0.59f },  // 1/2
    { "Flicker Cloud", 0.40f, 1, 5, 0.75f, 0.00f, 0.78f }, // 1/16
    { "Soft Rewind", 0.45f, 4, 0, 0.08f, 0.00f, 0.42f },   // 1/4
    { "Slow Bloom", 0.62f, 6, 0, 0.30f, 0.00f, 0.70f, { .mix = rise } },                        // 1 bar
    { "Halo", 0.48f, 6, 12, 0.35f, 0.00f, 0.78f, { .mix = ripple, .reverb = wave } },           // 1 bar
    { "Undertow", 0.58f, 5, -12, 0.35f, 0.12f, 0.55f, { .mix = pump } },                        // 1/2
    { "Fifth Light", 0.45f, 5, 7, 0.40f, 0.00f, 0.70f, { .pitch = tresillo } },                 // 1/2
    { "Tape Drift", 0.52f, 6, -5, 0.25f, 0.12f, 0.50f, { .pitch = wave, .drive = rise } },      // 1 bar
    { "Loaded Dice", 0.55f, 4, 0, 0.30f, 0.10f, 0.50f, { .mix = tresillo, .time = fall, .reverb = pluck } }, // 1/4
} };

namespace presets
{
namespace
{
constexpr auto rootTag = "DiceFXPreset";
constexpr auto nameProperty = "presetName";

void setParameter (juce::AudioProcessorValueTreeState& state, const char* id, float plainValue)
{
    auto* parameter = state.getParameter (id);
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
    parameter->endChangeGesture();
}
}

void applyFactory (juce::AudioProcessorValueTreeState& state, const FactoryPreset& preset)
{
    setParameter (state, ParamID::mix, preset.mix);
    setParameter (state, ParamID::time, static_cast<float> (preset.time));
    setParameter (state, ParamID::pitch, static_cast<float> (preset.semitones));
    setParameter (state, ParamID::feedback, preset.feedback);
    setParameter (state, ParamID::drive, preset.drive);
    setParameter (state, ParamID::reverb, preset.reverb);
    setParameter (state, ParamID::mixPattern, static_cast<float> (preset.patterns.mix));
    setParameter (state, ParamID::timePattern, static_cast<float> (preset.patterns.time));
    setParameter (state, ParamID::pitchPattern, static_cast<float> (preset.patterns.pitch));
    setParameter (state, ParamID::feedbackPattern, static_cast<float> (preset.patterns.feedback));
    setParameter (state, ParamID::drivePattern, static_cast<float> (preset.patterns.drive));
    setParameter (state, ParamID::reverbPattern, static_cast<float> (preset.patterns.reverb));
    state.state.setProperty (nameProperty, preset.name, nullptr);
}

juce::File userFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Dice FX Presets");
}

juce::Array<juce::File> findUserPresets()
{
    auto files = userFolder().findChildFiles (juce::File::findFiles, false, "*.dicefx");
    files.sort();
    return files;
}

bool save (juce::AudioProcessorValueTreeState& state, const juce::File& file)
{
    juce::XmlElement xml (rootTag);

    for (const auto* id : ParamID::knobs)
        xml.setAttribute (id, static_cast<double> (state.getRawParameterValue (id)->load()));

    for (const auto* id : ParamID::patterns)
        xml.setAttribute (id, juce::roundToInt (state.getRawParameterValue (id)->load()));

    if (! file.getParentDirectory().createDirectory() || ! xml.writeTo (file))
        return false;

    state.state.setProperty (nameProperty, file.getFileNameWithoutExtension(), nullptr);
    return true;
}

bool load (juce::AudioProcessorValueTreeState& state, const juce::File& file)
{
    const auto xml = juce::parseXML (file);

    if (xml == nullptr || ! xml->hasTagName (rootTag))
        return false;

    for (const auto* id : ParamID::knobs)
        if (! xml->hasAttribute (id) || ! std::isfinite (xml->getDoubleAttribute (id)))
            return false;

    for (const auto* id : ParamID::knobs)
        setParameter (state, id, static_cast<float> (xml->getDoubleAttribute (id)));

    // Presets saved before patterns existed play steadily.
    for (const auto* id : ParamID::patterns)
        setParameter (state, id, static_cast<float> (juce::jlimit (0, static_cast<int> (patterns.size()) - 1, xml->getIntAttribute (id, 0))));

    state.state.setProperty (nameProperty, file.getFileNameWithoutExtension(), nullptr);
    return true;
}

juce::String currentName (const juce::AudioProcessorValueTreeState& state) { return state.state.getProperty (nameProperty).toString(); }
}
}
