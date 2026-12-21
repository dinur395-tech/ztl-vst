#include "PluginEditor.h"

static const juce::Colour cream   { 0xfff3e9d2 };
static const juce::Colour creamDk { 0xffe4d3ae };
static const juce::Colour gold    { 0xffb8862e };
static const juce::Colour brown   { 0xff4a3220 };
static const juce::Colour wood    { 0xff6e4525 };
static const juce::Colour woodDk  { 0xff4e2e17 };

ZtlAudioProcessorEditor::ZtlAudioProcessorEditor (ZtlAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setSize (980, 640);
    auto setupKnob = [this] (juce::Slider& s, juce::Label& l, const char* text)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setColour (juce::Slider::rotarySliderFillColourId, gold);
        s.setColour (juce::Slider::rotarySliderOutlineColourId, brown);
        s.setColour (juce::Slider::thumbColourId, brown);
        addAndMakeVisible (s);
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, brown);
        l.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        addAndMakeVisible (l);
    };
    setupKnob (calor, calorL, "CALOR");
    setupKnob (brillo, brilloL, "BRILLO");
    setupKnob (movimiento, movimientoL, "MOVIMIENTO");
    setupKnob (espacio, espacioL, "ESPACIO");
    setupKnob (master, masterL, "MASTER");
    aCalor = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "calor", calor);
    aBrillo = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "brillo", brillo);
    aMov = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "movimiento", movimiento);
    aEsp = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "espacio", espacio);
    aMaster = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "master", master);

    presetName.setJustificationType (juce::Justification::centred);
    presetName.setColour (juce::Label::textColourId, brown);
    presetName.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    addAndMakeVisible (presetName);

    for (auto* b : { &prevBtn, &nextBtn })
    {
        b->setColour (juce::TextButton::buttonColourId, creamDk);
        b->setColour (juce::TextButton::textColourOffId, brown);
        addAndMakeVisible (*b);
    }
    prevBtn.onClick = [this] { proc.applyPreset ((proc.getCurrentPreset() + 7) % 8); refreshPreset(); };
    nextBtn.onClick = [this] { proc.applyPreset ((proc.getCurrentPreset() + 1) % 8); refreshPreset(); };

    for (int i = 0; i < 8; ++i)
    {
        auto& b = presetBtns[(size_t) i];
        b.setButtonText (ZtlAudioProcessor::presets[(size_t) i].name);
        b.setColour (juce::TextButton::buttonColourId, creamDk);
        b.setColour (juce::TextButton::buttonOnColourId, gold);
        b.setColour (juce::TextButton::textColourOffId, brown);
        b.setColour (juce::TextButton::textColourOnId, cream);
        b.onClick = [this, i] { proc.applyPreset (i); refreshPreset(); };
        addAndMakeVisible (b);
    }

    keyboard.setAvailableRange (36, 84);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, cream);
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, brown);
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, gold);
    addAndMakeVisible (keyboard);

    refreshPreset();
    startTimerHz (24);
}

void ZtlAudioProcessorEditor::refreshPreset()
{
    presetName.setText (ZtlAudioProcessor::presets[(size_t) proc.getCurrentPreset()].name, juce::dontSendNotification);
    for (int i = 0; i < 8; ++i)
        presetBtns[(size_t) i].setToggleState (i == proc.getCurrentPreset(), juce::dontSendNotification);
}

void ZtlAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    // wooden side panels
    g.setColour (wood);
    g.fillRect (bounds.removeFromLeft (46));
    g.fillRect (bounds.removeFromRight (46));
    g.setColour (woodDk);
    for (int x = 8; x < 46; x += 9) { g.drawVerticalLine (x, 0, (float) getHeight()); g.drawVerticalLine (getWidth() - x, 0, (float) getHeight()); }
    // cream body
    juce::ColourGradient grad (cream, 0, 0, creamDk, 0, (float) getHeight(), false);
    g.setGradientFill (grad);
    g.fillRect (bounds);
    // title
    g.setColour (brown);
    g.setFont (juce::FontOptions (54.0f, juce::Font::bold));
    g.drawText ("Z T L", bounds.withHeight (84), juce::Justification::centred);
    g.setColour (gold);
    g.fillRect (bounds.getX() + 30, 88, bounds.getWidth() - 60, 2);
    // meter
    g.setColour (brown.withAlpha (0.25f));
    g.fillRoundedRectangle (meterBounds.toFloat(), 4.0f);
    float level = juce::jlimit (0.0f, 1.0f, proc.outPeak.load());
    g.setColour (gold);
    auto filled = meterBounds.withWidth ((int) (meterBounds.getWidth() * level));
    g.fillRoundedRectangle (filled.toFloat(), 4.0f);
}

void ZtlAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromLeft (46); area.removeFromRight (46);
    area.removeFromTop (100);
    auto presetRow = area.removeFromTop (56).reduced (30, 6);
    prevBtn.setBounds (presetRow.removeFromLeft (48));
    nextBtn.setBounds (presetRow.removeFromRight (48));
    presetName.setBounds (presetRow);
    meterBounds = area.removeFromTop (18).reduced (60, 4);

    auto knobRow = area.removeFromTop (170).reduced (20, 8);
    juce::Slider* knobs[5] = { &calor, &brillo, &movimiento, &espacio, &master };
    juce::Label* labels[5] = { &calorL, &brilloL, &movimientoL, &espacioL, &masterL };
    int kw = knobRow.getWidth() / 5;
    for (int i = 0; i < 5; ++i)
    {
        auto cell = knobRow.removeFromLeft (kw);
        labels[i]->setBounds (cell.removeFromBottom (24));
        knobs[i]->setBounds (cell.reduced (14, 4));
    }

    auto btnArea = area.removeFromTop (96).reduced (30, 6);
    for (int row = 0; row < 2; ++row)
    {
        auto r = btnArea.removeFromTop (44);
        int bw = r.getWidth() / 4;
        for (int col = 0; col < 4; ++col)
            presetBtns[(size_t) (row * 4 + col)].setBounds (r.removeFromLeft (bw).reduced (4));
    }

    keyboard.setBounds (area.reduced (30, 10));
}
