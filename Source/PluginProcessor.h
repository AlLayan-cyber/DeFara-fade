#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class DeFaraProcessor : public juce::AudioProcessor
{
public:
    DeFaraProcessor();
    ~DeFaraProcessor() override = default;

    void prepareToPlay (double sampleRate, int maximumBlockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    bool supportsDoublePrecisionProcessing() const override { return true; }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DeFara"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter* volumeParam = nullptr;

private:
    template <typename T> void process (juce::AudioBuffer<T>&);

    std::atomic<float>* volume = nullptr;
    double currentGain = 1.0, targetGain = 1.0, step = 0.0;
    int rampLeft = 0, rampLength = 480;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeFaraProcessor)
};
