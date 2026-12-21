#pragma once
#include "PluginProcessor.h"

class ZtlAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ZtlAudioProcessorEditor (ZtlAudioProcessor&);
    ~ZtlAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint (meterBounds); }
    ZtlAudioProcessor& proc;
    juce::Slider calor, brillo, movimiento, espacio, master;
    juce::Label calorL, brilloL, movimientoL, espacioL, masterL, presetName;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aCalor, aBrillo, aMov, aEsp, aMaster;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    std::array<juce::TextButton, 8> presetBtns;
    juce::MidiKeyboardComponent keyboard;
    juce::Rectangle<int> meterBounds;
    void refreshPreset();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZtlAudioProcessorEditor)
};
