#include "Presets.h"

#include "../dsp/Order.h"

namespace revrev
{
namespace
{
// Positions in the patterns list.
enum { steady, pulse, offbeat, pump, pluck, rise, fall, wave, ripple, stutter, tresillo, clave, stairs, build, broken };
}

// Init is where a new RevRev starts. The next two were approved by ear. The rest are placeholders that recombine their pitch, length, reverb and movement.
const std::array<FactoryPreset, 11> factoryPresets { {
    { "Init", 0.00f, 4, 0, 0.00f, 0.00f, 0.00f },                                                           // 1/4
    { "Halo", 0.48f, 6, 12, 0.35f, 0.00f, 0.78f, { .mix = ripple, .reverb = wave } },                       // 1 bar, for drum loops
    { "Undertow", 0.58f, 5, -12, 0.35f, 0.12f, 0.55f, { .mix = pump } },                                    // 1/2, for pads
    { "Sunbeam", 0.50f, 5, 12, 0.35f, 0.00f, 0.72f, { .mix = pump } },                                      // 1/2, Undertow turned upwards
    { "Moonwell", 0.55f, 6, -12, 0.30f, 0.06f, 0.78f, { .mix = ripple, .reverb = wave } },                  // 1 bar, Halo turned downwards
    { "Paper Kite", 0.46f, 4, 12, 0.45f, 0.00f, 0.65f, { .mix = tresillo, .reverb = wave } },               // 1/4
    { "Deep End", 0.60f, 6, -12, 0.40f, 0.18f, 0.60f, { .mix = rise, .drive = wave } },                     // 1 bar
    { "Fifth Cloud", 0.48f, 5, 7, 0.38f, 0.00f, 0.80f, { .mix = ripple, .feedback = wave } },               // 1/2
    { "Slow Tide", 0.56f, 6, -5, 0.32f, 0.10f, 0.66f, { .mix = wave, .reverb = rise } },                    // 1 bar
    { "Skylark", 0.45f, 3, 12, 0.50f, 0.00f, 0.70f, { .mix = pluck, .reverb = ripple } },                   // 1/8 dotted
    { "Cat Nap", 0.54f, 5, -12, 0.28f, 0.08f, 0.70f, { .mix = pump, .pitch = stairs } },                    // 1/2
} };

namespace presets
{
namespace
{
constexpr auto rootTag = "RevRevPreset";
constexpr auto oldRootTag = "DiceFXPreset"; // from before the plugin was renamed
constexpr auto nameProperty = "presetName";

void setParameter (juce::AudioProcessorValueTreeState& state, const char* id, float plainValue)
{
    auto* parameter = state.getParameter (id);
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
    parameter->endChangeGesture();
}
}

void startAtInit (juce::AudioProcessorValueTreeState& state) { state.state.setProperty (nameProperty, factoryPresets[0].name, nullptr); }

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

    for (const auto* id : ParamID::switches)
        setParameter (state, id, 1.0f);

    setParameter (state, ParamID::order, 0.0f);
    state.state.setProperty (nameProperty, preset.name, nullptr);
}

juce::File userFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("RevRev Presets");
}

juce::Array<juce::File> findPresets (const juce::File& folder)
{
    // Presets saved under the plugin's old name sit next to the new ones, or in the old folder.
    auto files = folder.findChildFiles (juce::File::findFiles, false, "*.revrev;*.dicefx");
    files.addArray (folder.getSiblingFile ("Dice FX Presets").findChildFiles (juce::File::findFiles, false, "*.dicefx"));
    files.sort();
    return files;
}

juce::Array<juce::File> findUserPresets() { return findPresets (userFolder()); }

bool save (juce::AudioProcessorValueTreeState& state, const juce::File& file)
{
    juce::XmlElement xml (rootTag);

    for (const auto* id : ParamID::knobs)
        xml.setAttribute (id, static_cast<double> (state.getRawParameterValue (id)->load()));

    for (const auto* id : ParamID::patterns)
        xml.setAttribute (id, juce::roundToInt (state.getRawParameterValue (id)->load()));

    for (const auto* id : ParamID::switches)
        xml.setAttribute (id, juce::roundToInt (state.getRawParameterValue (id)->load()));

    xml.setAttribute (ParamID::order, juce::roundToInt (state.getRawParameterValue (ParamID::order)->load()));

    if (! file.getParentDirectory().createDirectory() || ! xml.writeTo (file))
        return false;

    state.state.setProperty (nameProperty, file.getFileNameWithoutExtension(), nullptr);
    return true;
}

bool load (juce::AudioProcessorValueTreeState& state, const juce::File& file)
{
    const auto xml = juce::parseXML (file);

    if (xml == nullptr || (! xml->hasTagName (rootTag) && ! xml->hasTagName (oldRootTag)))
        return false;

    for (const auto* id : ParamID::knobs)
        if (! xml->hasAttribute (id) || ! std::isfinite (xml->getDoubleAttribute (id)))
            return false;

    for (const auto* id : ParamID::knobs)
        setParameter (state, id, static_cast<float> (xml->getDoubleAttribute (id)));

    // Presets saved before patterns existed play steadily.
    for (const auto* id : ParamID::patterns)
        setParameter (state, id, static_cast<float> (juce::jlimit (0, static_cast<int> (patterns.size()) - 1, xml->getIntAttribute (id, 0))));

    // Presets saved before the switches existed have everything on.
    for (const auto* id : ParamID::switches)
        setParameter (state, id, xml->getIntAttribute (id, 1) != 0 ? 1.0f : 0.0f);

    // Presets saved before the modules could be moved use the standard order.
    setParameter (state, ParamID::order, static_cast<float> (juce::jlimit (0, numOrders - 1, xml->getIntAttribute (ParamID::order, 0))));

    state.state.setProperty (nameProperty, file.getFileNameWithoutExtension(), nullptr);
    return true;
}

juce::String currentName (const juce::AudioProcessorValueTreeState& state) { return state.state.getProperty (nameProperty).toString(); }
}
}
