#include "Presets.h"

namespace dicefx
{
// The first four were chosen by ear. The other six are new, and lean on long slices for pads and sound design.
const std::array<FactoryPreset, 10> factoryPresets { {
    { "Low Tide", 0.53f, 6, -7, 0.19f, 0.11f, 0.47f },      // 1 bar
    { "Glass Swell", 0.43f, 5, 12, 0.26f, 0.12f, 0.59f },   // 1/2
    { "Flicker Cloud", 0.40f, 1, 5, 0.75f, 0.00f, 0.78f },  // 1/16
    { "Soft Rewind", 0.45f, 4, 0, 0.08f, 0.00f, 0.42f },    // 1/4
    { "Slow Bloom", 0.50f, 6, 0, 0.35f, 0.00f, 0.70f },     // 1 bar
    { "Halo", 0.45f, 6, 12, 0.45f, 0.00f, 0.80f },          // 1 bar
    { "Undertow", 0.55f, 5, -12, 0.40f, 0.20f, 0.60f },     // 1/2
    { "Fifth Light", 0.45f, 5, 7, 0.50f, 0.00f, 0.75f },    // 1/2
    { "Tape Drift", 0.60f, 6, -5, 0.30f, 0.35f, 0.50f },    // 1 bar
    { "Full Reverse", 1.00f, 5, 0, 0.00f, 0.00f, 0.15f },   // 1/2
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

    for (const auto* id : ParamID::all)
        xml.setAttribute (id, static_cast<double> (state.getRawParameterValue (id)->load()));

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

    for (const auto* id : ParamID::all)
        if (! xml->hasAttribute (id) || ! std::isfinite (xml->getDoubleAttribute (id)))
            return false;

    for (const auto* id : ParamID::all)
        setParameter (state, id, static_cast<float> (xml->getDoubleAttribute (id)));

    state.state.setProperty (nameProperty, file.getFileNameWithoutExtension(), nullptr);
    return true;
}

juce::String currentName (const juce::AudioProcessorValueTreeState& state) { return state.state.getProperty (nameProperty).toString(); }
}
}
