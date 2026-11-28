#include "PluginEditor.h"
#include "Taper.h"

namespace col
{
const juce::Colour bg      { 0xff141518 };
const juce::Colour panel   { 0xff1d1f24 };
const juce::Colour slot    { 0xff050506 };
const juce::Colour tick    { 0xff8a8f99 };
const juce::Colour text    { 0xffd9dce2 };
const juce::Colour dim     { 0xff5d626c };
const juce::Colour accent  { 0xffe8c77a };  // moon gold
}

static const double kMarks[] = { 6, 3, 0, -3, -6, -10, -15, -20, -30, -40, -60 };

static juce::String markText (double db)
{
    if (db > 0) return "+" + juce::String ((int) db);
    return juce::String ((int) db);
}

//==============================================================================
Fader::Fader()
{
    setSliderStyle (juce::Slider::LinearVertical);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier); // Shift = fine
    setDoubleClickReturnValue (true, defara::unityPos());
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

void Fader::paint (juce::Graphics& g)
{
    const auto b  = getLocalBounds().toFloat();
    const float cx = b.getCentreX();
    const float top = yFor (1.0), bottom = yFor (0.0);

    // slot
    juce::Rectangle<float> slotR (cx - 3.0f, top - 4.0f, 6.0f, bottom - top + 8.0f);
    g.setColour (col::slot);
    g.fillRoundedRectangle (slotR, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawRoundedRectangle (slotR, 3.0f, 1.0f);

    // unity line inside the slot
    const float yu = yFor (defara::unityPos());
    g.setColour (col::accent.withAlpha (0.55f));
    g.fillRect (cx - 3.0f, yu - 0.5f, 6.0f, 1.0f);

    // cap
    const float y = yFor (getValue());
    juce::Rectangle<float> cap (cx - 22.0f, y - 15.0f, 44.0f, 30.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (cap.translated (0.0f, 3.0f), 4.0f);

    juce::ColourGradient grad (juce::Colour (0xffe9ebef), cap.getX(), cap.getY(),
                               juce::Colour (0xff8d929b), cap.getX(), cap.getBottom(), false);
    grad.addColour (0.48, juce::Colour (0xffc4c8cf));
    grad.addColour (0.52, juce::Colour (0xff6f747d));
    g.setGradientFill (grad);
    g.fillRoundedRectangle (cap, 4.0f);

    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (cap, 4.0f, 1.0f);
    g.setColour (juce::Colour (0xff1a1b1e));
    g.fillRect (cap.getX() + 4.0f, y - 1.0f, cap.getWidth() - 8.0f, 2.0f);
}

//==============================================================================
DeFaraEditor::DeFaraEditor (DeFaraProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    fader.setLookAndFeel (&lnf);
    addAndMakeVisible (fader);
    attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "volume", fader);
    fader.setDoubleClickReturnValue (true, defara::unityPos());

    readout.setJustificationType (juce::Justification::centred);
    readout.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    readout.setColour (juce::Label::textColourId, col::text);
    readout.setColour (juce::Label::backgroundColourId, col::slot);
    readout.setColour (juce::Label::outlineColourId, juce::Colours::white.withAlpha (0.08f));
    readout.setColour (juce::Label::textWhenEditingColourId, col::accent);
    readout.setEditable (false, true, false);   // double-click to type a dB value
    readout.setTooltip ("Double-click to type a value in dB");
    readout.onTextChange = [this]
    {
        auto t = readout.getText().trim().toLowerCase().replace ("db", "").trim();
        const double pos = (t.startsWith ("-inf") || t == "inf") ? 0.0
                         : juce::jlimit (0.0, 1.0, defara::dbToPos (t.getDoubleValue()));
        fader.setValue (pos, juce::sendNotificationSync);
        shownPos = -1.0;
        refreshReadout();
    };
    addAndMakeVisible (readout);

    posLabel.setJustificationType (juce::Justification::centred);
    posLabel.setFont (juce::FontOptions (10.0f));
    posLabel.setColour (juce::Label::textColourId, col::dim);
    posLabel.setTooltip ("Fader position (0..1) - used for calibration against the Cubase fader");
    addAndMakeVisible (posLabel);

    setSize (190, 540);
    refreshReadout();
    startTimerHz (30);
}

DeFaraEditor::~DeFaraEditor()
{
    fader.setLookAndFeel (nullptr);
}

void DeFaraEditor::timerCallback() { refreshReadout(); }

void DeFaraEditor::refreshReadout()
{
    const double pos = proc.volumeParam->getValue();
    if (pos == shownPos || readout.isBeingEdited()) return;
    shownPos = pos;
    readout.setText (proc.volumeParam->getCurrentValueAsText(), juce::dontSendNotification);
    posLabel.setText ("pos " + juce::String (pos, 4), juce::dontSendNotification);
}

void DeFaraEditor::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.fillAll (col::bg);
    g.setColour (col::panel);
    g.fillRoundedRectangle (b.reduced (6.0f), 8.0f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawRoundedRectangle (b.reduced (6.0f), 8.0f, 1.0f);

    // title
    g.setColour (col::text);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("DeFara", 0, 16, getWidth(), 28, juce::Justification::centred);
    g.setColour (col::accent);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ("V O L U M E", 0, 44, getWidth(), 14, juce::Justification::centred);

    // scale on both sides of the fader
    const float fx = (float) fader.getX();
    const float cx = (float) fader.getBounds().getCentreX();
    g.setFont (juce::FontOptions (10.5f));
    for (double db : kMarks)
    {
        const float y = (float) fader.getY() + fader.yFor (defara::dbToPos (db));
        const bool unity = (db == 0.0);
        g.setColour (unity ? col::accent : col::tick);
        g.fillRect (cx - 34.0f, y - 0.5f, 8.0f, 1.0f);
        g.fillRect (cx + 26.0f, y - 0.5f, 8.0f, 1.0f);
        g.drawText (markText (db), (int) fx - 34, (int) (y - 7), 30, 14, juce::Justification::centredRight);
    }
    {
        const float y = (float) fader.getY() + fader.yFor (0.0);
        g.setColour (col::tick);
        g.fillRect (cx - 34.0f, y - 0.5f, 8.0f, 1.0f);
        g.fillRect (cx + 26.0f, y - 0.5f, 8.0f, 1.0f);
        g.drawText (juce::String (juce::CharPointer_UTF8 ("-\xe2\x88\x9e")), (int) fx - 34, (int) (y - 7), 30, 14,
                    juce::Justification::centredRight);
    }

    // footer
    g.setColour (col::dim);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.drawText ("MOON AUDIO ENGINEERING", 0, getHeight() - 30, getWidth(), 14, juce::Justification::centred);
}

void DeFaraEditor::resized()
{
    readout.setBounds (35, getHeight() - 92, getWidth() - 70, 28);
    posLabel.setBounds (35, getHeight() - 62, getWidth() - 70, 14);
    fader.setBounds ((getWidth() - 60) / 2 + 12, 66, 60, getHeight() - 66 - 104);
}
