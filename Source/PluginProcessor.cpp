#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Taper.h"

namespace
{
// Gain for a fader position; within 0.00001 dB of unity counts as exactly 1.0
// (float parameter storage must not turn 0 dB into 0.99999998).
double gainFor (float pos)
{
    const double g = defara::posToGain ((double) pos);
    return std::abs (g - 1.0) < 1.0e-6 ? 1.0 : g;
}

juce::String dbText (double pos)
{
    const double db = defara::posToDb (pos);
    if (db <= defara::kSilenceDb) return "-inf dB";
    return juce::String (db, db > -10.0 ? 2 : 1) + " dB";
}

float posFromText (const juce::String& s)
{
    auto t = s.trim().toLowerCase().replace ("db", "").trim();
    if (t.startsWith ("-inf") || t == "inf") return 0.0f;
    return (float) juce::jlimit (0.0, 1.0, defara::dbToPos (t.getDoubleValue()));
}

juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    // Value = fader position 0..1 (identical to the VST3 normalized value).
    l.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "volume", 1 }, "Volume",
        juce::NormalisableRange<float> (0.0f, 1.0f),
        (float) defara::unityPos(),
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return dbText (v); })
            .withValueFromStringFunction ([] (const juce::String& s) { return posFromText (s); })));
    return l;
}
} // namespace

DeFaraProcessor::DeFaraProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DeFara", makeLayout())
{
    volume = apvts.getRawParameterValue ("volume");
    volumeParam = apvts.getParameter ("volume");
}

bool DeFaraProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    return ! out.isDisabled() && in == out;   // mono, stereo, surround - anything, same in/out
}

void DeFaraProcessor::prepareToPlay (double sampleRate, int)
{
    rampLength  = juce::jmax (1, (int) std::round (sampleRate * 0.010)); // 10 ms de-zipper
    targetGain  = gainFor (volume->load());
    currentGain = targetGain;
    rampLeft    = 0;
}

template <typename T>
void DeFaraProcessor::process (juce::AudioBuffer<T>& buffer)
{
    const int numCh = getTotalNumOutputChannels();
    const int n     = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < numCh; ++ch)
        buffer.clear (ch, 0, n);

    const double newTarget = gainFor (volume->load());
    if (newTarget != targetGain)
    {
        targetGain = newTarget;
        rampLeft   = rampLength;
        step       = (targetGain - currentGain) / (double) rampLeft;
    }

    if (rampLeft == 0)
    {
        currentGain = targetGain;
        if (currentGain == 1.0) return;                     // 0 dB: untouched, bit-exact
        if (currentGain == 0.0) { buffer.clear(); return; } // -inf: silence

        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            for (int i = 0; i < n; ++i)
                d[i] = (T) ((double) d[i] * currentGain);
        }
        return;
    }

    // Ramp: one gain per sample, applied equally to all channels.
    T* ptrs[64];
    const int chs = juce::jmin (numCh, 64);
    for (int ch = 0; ch < chs; ++ch) ptrs[ch] = buffer.getWritePointer (ch);

    for (int i = 0; i < n; ++i)
    {
        if (rampLeft > 0)
        {
            currentGain += step;
            if (--rampLeft == 0) currentGain = targetGain;
        }
        const double g = currentGain;
        if (g == 1.0) continue;
        for (int ch = 0; ch < chs; ++ch)
            ptrs[ch][i] = (T) ((double) ptrs[ch][i] * g);
    }
}

void DeFaraProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    process (b);
}

void DeFaraProcessor::processBlock (juce::AudioBuffer<double>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    process (b);
}

juce::AudioProcessorEditor* DeFaraProcessor::createEditor() { return new DeFaraEditor (*this); }

void DeFaraProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void DeFaraProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef DEFARA_TEST_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DeFaraProcessor(); }
#endif
