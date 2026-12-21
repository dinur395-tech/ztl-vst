#pragma once
#include "PluginProcessor.h"

class ZtlLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
};

class ZtlAudioProcessorEditor : public juce::AudioProcessorEditor,
                                private juce::Timer,
                                private juce::ListBoxModel
{
public:
    explicit ZtlAudioProcessorEditor (ZtlAudioProcessor&);
    ~ZtlAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    int getNumRows() override { return (int) filtered.size(); }
    void paintListBoxItem (int rowNumber, juce::Graphics&, int width, int height, bool rowIsSelected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void selectedRowsChanged (int lastRowSelected) override;

    ZtlAudioProcessor& proc;
    ZtlLookAndFeel lnf;
    juce::Slider calor, brillo, movimiento, espacio, master;
    juce::Label calorL, brilloL, movimientoL, espacioL, masterL;
    juce::Label calorV, brilloV, movimientoV, espacioV, masterV;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aCalor, aBrillo, aMov, aEsp, aMaster;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    std::array<juce::TextButton, 6> catBtns;
    juce::ListBox presetList;
    std::vector<int> filtered;
    juce::String currentCategory { "ALL" };
    juce::MidiKeyboardComponent keyboard;
    juce::Rectangle<int> displayBounds, meterBounds;
    float animPhase = 0.0f;

    void rebuildFilter();
    void refreshPreset();
    void updateValueLabels();
    void drawDisplay (juce::Graphics&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZtlAudioProcessorEditor)
};
