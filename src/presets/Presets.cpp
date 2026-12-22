#include "Presets.h"

namespace dicefx
{
// Placeholders: these values were picked at random and still need tuning by ear.
const std::array<FactoryPreset, 10> factoryPresets { {
    { "Random 01", 0.43f, 3, 0, 0.73f, 0.24f, 0.72f }, // 1/8 dotted
    { "Random 02", 0.53f, 6, -7, 0.19f, 0.11f, 0.47f }, // 1 bar
    { "Random 03", 0.34f, 4, -5, 0.06f, 0.00f, 0.58f }, // 1/4
    { "Random 04", 0.75f, 2, 0, 0.53f, 0.00f, 0.05f }, // 1/8
    { "Random 05", 0.43f, 5, 12, 0.26f, 0.12f, 0.59f }, // 1/2
    { "Random 06", 0.57f, 5, 7, 0.13f, 0.32f, 0.77f }, // 1/2
    { "Random 07", 0.40f, 1, 5, 0.75f, 0.00f, 0.78f }, // 1/16
    { "Random 08", 0.35f, 0, -12, 0.20f, 0.58f, 0.60f }, // 1/32
    { "Random 09", 0.45f, 4, 0, 0.08f, 0.00f, 0.42f }, // 1/4
    { "Random 10", 0.66f, 2, 0, 0.29f, 0.00f, 0.71f }, // 1/8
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
