#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>
#include <string>
#include <atomic>

struct ZtlPreset
{
    const char* name;
    float calor, brillo, movimiento, espacio;
    // engine
    float sawMix, triMix, squareMix, detuneCents, subLevel;
    float attack, decay, sustain, release;
    float cutoffBase, resonance, filterEnvAmt;
    float chorusRate, chorusDepth, delayMix, reverbMix, drive;
    const char* category = "PADS";
};

class ZtlAudioProcessor : public juce::AudioProcessor
{
public:
    ZtlAudioProcessor();
    ~ZtlAudioProcessor() override = default;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return (int) presets.size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override { applyPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    static const std::vector<ZtlPreset> presets;
    void applyPreset (int index);
    int getCurrentPreset() const { return currentPreset; }
    std::atomic<float> outPeak { 0.0f };

private:
    struct Voice
    {
        bool active = false, releasing = false;
        int note = -1;
        float velocity = 0.0f;
        double phase1 = 0, phase2 = 0, phaseSub = 0;
        double freq = 440.0;
        float env = 0.0f;
        int envStage = 0; //0 attack 1 decay 2 sustain 3 release
        float lp1 = 0, lp2 = 0; // ladder-ish 2 pole state per voice (mono)
        float panL = 0.707f, panR = 0.707f;
    };
    static constexpr int numVoices = 24;
    std::array<Voice, numVoices> voices;
    double sr = 44100.0;
    int currentPreset = 0;
    ZtlPreset engine = presets[0];
    double lfoPhase = 0.0;
    // chorus delay lines
    static constexpr int chorusSize = 4096;
    std::array<float, chorusSize> chorusL {}, chorusR {};
    int chorusWrite = 0;
    // dotted delay
    std::vector<float> delayL, delayR;
    int delayWrite = 0;
    // simple Schroeder reverb
    struct Comb { std::vector<float> buf; int idx = 0; float lp = 0; };
    std::array<Comb, 4> combsL, combsR;
    struct Allpass { std::vector<float> buf; int idx = 0; };
    std::array<Allpass, 2> apsL, apsR;
    juce::Random rng;
    void noteOn (int note, float vel);
    void noteOff (int note);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZtlAudioProcessor)
};
