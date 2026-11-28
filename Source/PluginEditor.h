#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class FaderLookAndFeel : public juce::LookAndFeel_V4
{
public:
    int getSliderThumbRadius (juce::Slider&) override { return 18; }
};

// Vertical fader; the slider value is the fader position 0..1.
class Fader : public juce::Slider
{
public:
    Fader();
    void paint (juce::Graphics&) override;
    float yFor (double pos) const { return (float) getPositionOfValue (pos); }
};

class DeFaraEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DeFaraEditor (DeFaraProcessor&);
    ~DeFaraEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshReadout();

    DeFaraProcessor& proc;
    FaderLookAndFeel lnf;
    Fader fader;
    juce::Label readout, posLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    double shownPos = -1.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeFaraEditor)
};
