#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace revrev
{
// Loops an audio file through a processor. Used by the standalone test app only.
class LoopPlayer final : public juce::AudioSource, private juce::AudioPlayHead
{
public:
    // Pass no thread to read the file directly, which keeps offline tests deterministic.
    explicit LoopPlayer (juce::AudioProcessor&, juce::TimeSliceThread* readAheadThread);
    ~LoopPlayer() override;

    bool load (const juce::File&);
    void play();
    void stop();
    bool isLoaded() const { return fileSource != nullptr; }
    bool isPlaying() const { return transport.isPlaying(); }
    juce::String getSupportedFiles() const { return formats.getWildcardForAllFormats(); }

    void prepareToPlay (int blockSize, double sampleRate) override;
    void releaseResources() override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo&) override;

private:
    juce::Optional<PositionInfo> getPosition() const override;

    juce::AudioProcessor& processor;
    juce::TimeSliceThread* thread;
    juce::AudioFormatManager formats;
    std::unique_ptr<juce::AudioFormatReaderSource> fileSource;
    juce::AudioTransportSource transport;
    juce::MidiBuffer midi;
    double currentSampleRate = 44100.0;
    int64_t position = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoopPlayer)
};
}
