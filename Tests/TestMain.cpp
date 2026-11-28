// DeFara tests: bit-exact pass-through at 0 dB, exact gain, silence at -inf,
// fader-law round trip, double precision, state save/restore.
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Taper.h"
#include <cstdio>
#include <random>

static int failures = 0;
#define CHECK(cond, msg) do { if (cond) std::printf ("  ok   %s\n", msg); \
                              else { std::printf ("  FAIL %s\n", msg); ++failures; } } while (0)

template <typename T>
static juce::AudioBuffer<T> noise (int ch, int n, unsigned seed)
{
    juce::AudioBuffer<T> b (ch, n);
    std::mt19937 rng (seed);
    std::uniform_real_distribution<double> d (-1.0, 1.0);
    for (int c = 0; c < ch; ++c)
        for (int i = 0; i < n; ++i)
            b.setSample (c, i, (T) d (rng));
    return b;
}

static void setPos (DeFaraProcessor& p, double pos)
{
    p.volumeParam->setValueNotifyingHost ((float) pos);
}

template <typename T>
static void runBlocks (DeFaraProcessor& p, juce::AudioBuffer<T>& b, int block)
{
    juce::MidiBuffer m;
    for (int s = 0; s < b.getNumSamples(); s += block)
    {
        const int len = juce::jmin (block, b.getNumSamples() - s);
        juce::AudioBuffer<T> view (b.getArrayOfWritePointers(), b.getNumChannels(), s, len);
        p.processBlock (view, m);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const double sr = 48000.0;
    const int block = 512, n = 48000;

    std::printf ("Fader law\n");
    {
        const double u = defara::unityPos();
        CHECK (std::abs (defara::posToDb (u)) < 1e-9, "unity position gives 0 dB");
        CHECK (std::abs (defara::posToDb (1.0) - 6.0) < 1e-6, "top gives +6 dB");
        CHECK (defara::posToGain (0.0) == 0.0, "bottom gives -inf");
        double worst = 0.0;
        for (double db = -100.0; db <= 6.0; db += 0.25)
            worst = std::max (worst, std::abs (defara::posToDb (defara::dbToPos (db)) - db));
        CHECK (worst < 1e-9, "dB -> position -> dB round trip");
        std::printf ("       unity pos = %.6f, -6 dB pos = %.6f, -20 dB pos = %.6f\n",
                     u, defara::dbToPos (-6.0), defara::dbToPos (-20.0));
    }

    std::printf ("Transparency (float)\n");
    {
        DeFaraProcessor p;
        p.setPlayConfigDetails (2, 2, sr, block);
        p.prepareToPlay (sr, block);
        auto in = noise<float> (2, n, 1), out = in;
        runBlocks (p, out, block);
        bool exact = true;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
                exact &= (in.getSample (c, i) == out.getSample (c, i));
        CHECK (exact, "default (0 dB) is bit-exact");

        setPos (p, defara::dbToPos (-6.0));
        auto a = noise<float> (2, n, 2), b = a;
        runBlocks (p, b, block);
        double worst = 0.0;
        const double g = std::pow (10.0, -6.0 / 20.0);
        for (int c = 0; c < 2; ++c)
            for (int i = 4800; i < n; ++i)
                worst = std::max (worst, std::abs ((double) b.getSample (c, i) - a.getSample (c, i) * g));
        CHECK (worst < 1e-7, "-6 dB is an exact multiply after the 10 ms ramp");

        setPos (p, defara::unityPos());
        auto c1 = noise<float> (2, n, 3), c2 = c1;
        runBlocks (p, c2, block);
        bool back = true;
        for (int c = 0; c < 2; ++c)
            for (int i = 4800; i < n; ++i)
                back &= (c1.getSample (c, i) == c2.getSample (c, i));
        CHECK (back, "back at 0 dB it is bit-exact again");

        setPos (p, 0.0);
        auto s = noise<float> (2, n, 4);
        runBlocks (p, s, block);
        CHECK (s.getMagnitude (4800, n - 4800) == 0.0f, "-inf is true silence");
    }

    std::printf ("Transparency (double)\n");
    {
        DeFaraProcessor p;
        p.setProcessingPrecision (juce::AudioProcessor::doublePrecision);
        p.setPlayConfigDetails (2, 2, sr, block);
        p.prepareToPlay (sr, block);
        auto in = noise<double> (2, n, 5), out = in;
        runBlocks (p, out, block);
        bool exact = true;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
                exact &= (in.getSample (c, i) == out.getSample (c, i));
        CHECK (exact, "64-bit at 0 dB is bit-exact");

        setPos (p, defara::dbToPos (-12.5));
        auto a = noise<double> (2, n, 6), b = a;
        runBlocks (p, b, block);
        double worst = 0.0;
        const double g = defara::posToGain ((double) (float) defara::dbToPos (-12.5)); // parameter is stored as float
        for (int c = 0; c < 2; ++c)
            for (int i = 4800; i < n; ++i)
                worst = std::max (worst, std::abs (b.getSample (c, i) - a.getSample (c, i) * g));
        CHECK (worst < 1e-12, "64-bit -12.5 dB exact");
    }

    std::printf ("Ramp has no steps\n");
    {
        DeFaraProcessor p;
        p.setPlayConfigDetails (1, 1, sr, block);
        p.prepareToPlay (sr, block);
        setPos (p, defara::dbToPos (-20.0));
        juce::AudioBuffer<float> dc (1, 2400);
        for (int i = 0; i < 2400; ++i) dc.setSample (0, i, 1.0f);
        runBlocks (p, dc, 64);
        double maxJump = 0.0;
        for (int i = 1; i < 2400; ++i)
            maxJump = std::max (maxJump, (double) std::abs (dc.getSample (0, i) - dc.getSample (0, i - 1)));
        CHECK (maxJump < 0.01, "0 -> -20 dB jump is smoothed (no click)");
    }

    std::printf ("State\n");
    {
        DeFaraProcessor a, b;
        setPos (a, 0.4321);
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (std::abs (b.volumeParam->getValue() - 0.4321f) < 1e-6, "save/restore keeps the fader position");
        std::printf ("       display at 0.4321: %s\n", b.volumeParam->getCurrentValueAsText().toRawUTF8());
    }

    // Optional panel snapshot: DeFaraTests --snapshot out.png
    if (auto args = juce::StringArray (argv + 1, argc - 1); args.size() >= 2 && args[0] == "--snapshot")
    {
        DeFaraProcessor p;
        setPos (p, defara::dbToPos (-7.5));
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
    }

    std::printf (failures == 0 ? "\nALL TESTS PASSED\n" : "\n%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
