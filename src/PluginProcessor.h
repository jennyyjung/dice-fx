#pragma once

#include "Parameters.h"
#include "dsp/ReverseDelay.h"

namespace dicefx
{
class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();

    void prepareToPlay (double sampleRate, int maximumBlockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Dice FX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return engine.getTailSeconds (readSettings()); }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    float getBarPosition() const noexcept { return engine.getBarPosition(); }

    juce::AudioProcessorValueTreeState parameters;

    // Editor width in logical pixels, stored in the state so a reopened window keeps its size.
    std::atomic<int> editorWidth { 960 };

private:
    Settings readSettings() const noexcept;

    std::array<std::atomic<float>*, ParamID::knobs.size()> values {};
    std::array<std::atomic<float>*, ParamID::patterns.size()> patternValues {};
    std::array<std::atomic<float>*, ParamID::switches.size()> switchValues {};
    ReverseDelay engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
}
