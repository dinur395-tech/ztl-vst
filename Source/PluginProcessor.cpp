#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>


static float hash01 (int i, int salt)
{
    float x = std::sin ((float) (i * 127 + salt * 311) * 0.0174533f) * 43758.5453f;
    return x - std::floor (x);
}
static float lerpRange (int i, int salt, float lo, float hi) { return lo + (hi - lo) * hash01 (i, salt); }

static std::vector<ZtlPreset> makePresets()
{
    std::vector<ZtlPreset> out;
    out.reserve (128);
    // First 8 factory presets (unchanged sound, category added)
    out.push_back ({ "Callaita Pad",   0.65f,0.45f,0.55f,0.70f, 0.55f,0.45f,0.0f, 14.0f,0.15f, 0.45f,1.2f,0.75f,2.2f, 1800.0f,0.25f,0.2f, 0.35f,0.6f,0.18f,0.55f,0.25f , "PADS" });
    out.push_back ({ "Dakiti Synth",   0.45f,0.65f,0.35f,0.45f, 0.7f,0.1f,0.25f, 8.0f,0.25f, 0.005f,0.5f,0.55f,0.7f, 3200.0f,0.35f,0.5f, 0.5f,0.35f,0.22f,0.35f,0.2f , "CHORDS" });
    out.push_back ({ "Noche Atmos",    0.75f,0.30f,0.70f,0.85f, 0.35f,0.65f,0.0f, 18.0f,0.2f, 0.9f,1.8f,0.8f,3.5f, 1100.0f,0.2f,0.1f, 0.22f,0.8f,0.25f,0.75f,0.3f , "TEXTURES" });
    out.push_back ({ "Perreo Vintage", 0.55f,0.55f,0.25f,0.30f, 0.4f,0.2f,0.45f, 5.0f,0.3f, 0.003f,0.35f,0.45f,0.4f, 2600.0f,0.45f,0.65f, 0.7f,0.25f,0.12f,0.22f,0.35f , "CHORDS" });
    out.push_back ({ "Playa Pluck",    0.40f,0.75f,0.30f,0.50f, 0.25f,0.75f,0.0f, 4.0f,0.1f, 0.002f,0.45f,0.08f,0.5f, 4200.0f,0.3f,0.8f, 0.6f,0.3f,0.28f,0.4f,0.1f , "ARPS" });
    out.push_back ({ "Verano Lead",    0.50f,0.70f,0.45f,0.55f, 0.85f,0.0f,0.15f, 10.0f,0.05f, 0.01f,0.4f,0.7f,0.6f, 3800.0f,0.3f,0.35f, 0.45f,0.45f,0.3f,0.42f,0.28f , "TEXTURES" });
    out.push_back ({ "Luna Bell",      0.35f,0.85f,0.40f,0.75f, 0.0f,0.6f,0.1f, 22.0f,0.0f, 0.001f,1.6f,0.05f,2.0f, 6500.0f,0.15f,0.6f, 0.3f,0.5f,0.32f,0.65f,0.05f , "TEXTURES" });
    out.push_back ({ "Dembow Keys",    0.60f,0.50f,0.20f,0.35f, 0.15f,0.55f,0.3f, 6.0f,0.2f, 0.004f,0.7f,0.35f,0.8f, 2400.0f,0.25f,0.45f, 0.55f,0.28f,0.15f,0.3f,0.22f , "CHORDS" });

    static const char* extraNames[] = {
        "Perreo Tardio", "Medellin Sunset", "Fuego Suave", "Puerto Lento",
        "Barrio Nights", "Luna Llena", "Arena y Mar", "Corazon Roto",
        "Noche de Verano", "Brisa Caliente", "Sol de Medianoche", "Callejon Dorado",
        "Palma Real", "Mar Abierto", "Vino y Luna", "Sombra Tropical",
        "Amanecer Lento", "Fiesta Tranquila", "Rio de Oro", "Cielo Rosado",
        "Bajo la Luna", "Dulce Veneno", "Olas de Cristal", "Tierra Caliente"
    };
    static const char* firstWords[] = {
        "Noche", "Luna", "Sol", "Mar", "Brisa", "Fuego", "Palma", "Arena",
        "Cielo", "Rio", "Barrio", "Puerto", "Corazon", "Sombra", "Ola",
        "Verano", "Dulce", "Oro", "Cristal", "Viento"
    };
    static const char* secondWords[] = {
        "Dorada", "Suave", "Lenta", "Caliente", "Azul", "Rosada",
        "Eterna", "Secreta", "Tropical", "de Cristal", "del Sur", "en Calma"
    };
    static const char* categories[] = { "PADS", "CHORDS", "TEXTURES", "ARPS", "BASS" };

    // 24 named + 96 generated combinations = 120, total 128.
    // Generated name storage must outlive presets: static strings.
    static std::vector<std::string> generatedNames;
    if (generatedNames.empty())
    {
        for (int a = 0; a < 20 && (int) generatedNames.size() < 96; ++a)
            for (int b = 0; b < 12 && (int) generatedNames.size() < 96; ++b)
            {
                // stride pattern keeps combinations varied
                int idx = (a * 7 + b * 11) % 240;
                std::string n = std::string (firstWords[idx % 20]) + " " + secondWords[(idx / 20) % 12];
                bool dup = false;
                for (auto& e : generatedNames) if (e == n) dup = true;
                for (auto* e : extraNames) if (n == e) dup = true;
                if (! dup) generatedNames.push_back (n);
            }
        int k = 2;
        while ((int) generatedNames.size() < 96)
            generatedNames.push_back (std::string ("Noche Dorada ") + std::to_string (k++));
    }

    for (int i = 8; i < 128; ++i)
    {
        const char* name = (i < 32) ? extraNames[i - 8] : generatedNames[(size_t) (i - 32)].c_str();
        int cat = i % 5;
        ZtlPreset pr {};
        pr.name = name;
        pr.category = categories[cat];
        // musical templates per category
        switch (cat)
        {
            case 0: // PADS warm slow
                pr.sawMix = lerpRange (i,1,0.3f,0.65f); pr.triMix = lerpRange (i,2,0.35f,0.7f); pr.squareMix = 0.0f;
                pr.detuneCents = lerpRange (i,3,10.0f,22.0f); pr.subLevel = lerpRange (i,4,0.08f,0.25f);
                pr.attack = lerpRange (i,5,0.35f,1.1f); pr.decay = lerpRange (i,6,1.0f,2.2f);
                pr.sustain = lerpRange (i,7,0.65f,0.85f); pr.release = lerpRange (i,8,1.8f,3.8f);
                pr.cutoffBase = lerpRange (i,9,900.0f,2200.0f); pr.resonance = lerpRange (i,10,0.12f,0.35f);
                pr.filterEnvAmt = lerpRange (i,11,0.05f,0.25f); pr.chorusDepth = lerpRange (i,12,0.45f,0.85f);
                pr.delayMix = lerpRange (i,13,0.12f,0.3f); pr.reverbMix = lerpRange (i,14,0.45f,0.8f);
                pr.drive = lerpRange (i,15,0.15f,0.4f);
                pr.calor = lerpRange (i,16,0.55f,0.85f); pr.brillo = lerpRange (i,17,0.25f,0.55f);
                pr.movimiento = lerpRange (i,18,0.45f,0.8f); pr.espacio = lerpRange (i,19,0.55f,0.9f);
                break;
            case 1: // CHORDS / keys stabby-warm
                pr.sawMix = lerpRange (i,1,0.35f,0.75f); pr.triMix = lerpRange (i,2,0.1f,0.5f); pr.squareMix = lerpRange (i,20,0.0f,0.35f);
                pr.detuneCents = lerpRange (i,3,4.0f,12.0f); pr.subLevel = lerpRange (i,4,0.1f,0.3f);
                pr.attack = lerpRange (i,5,0.002f,0.03f); pr.decay = lerpRange (i,6,0.35f,0.9f);
                pr.sustain = lerpRange (i,7,0.3f,0.6f); pr.release = lerpRange (i,8,0.4f,1.1f);
                pr.cutoffBase = lerpRange (i,9,2200.0f,4200.0f); pr.resonance = lerpRange (i,10,0.2f,0.5f);
                pr.filterEnvAmt = lerpRange (i,11,0.3f,0.7f); pr.chorusDepth = lerpRange (i,12,0.2f,0.5f);
                pr.delayMix = lerpRange (i,13,0.1f,0.28f); pr.reverbMix = lerpRange (i,14,0.25f,0.5f);
                pr.drive = lerpRange (i,15,0.15f,0.4f);
                pr.calor = lerpRange (i,16,0.4f,0.7f); pr.brillo = lerpRange (i,17,0.45f,0.75f);
                pr.movimiento = lerpRange (i,18,0.2f,0.5f); pr.espacio = lerpRange (i,19,0.3f,0.6f);
                break;
            case 2: // TEXTURES / bells / leads airy
                pr.sawMix = lerpRange (i,1,0.0f,0.5f); pr.triMix = lerpRange (i,2,0.35f,0.75f); pr.squareMix = lerpRange (i,20,0.0f,0.2f);
                pr.detuneCents = lerpRange (i,3,14.0f,28.0f); pr.subLevel = lerpRange (i,4,0.0f,0.12f);
                pr.attack = lerpRange (i,5,0.001f,0.25f); pr.decay = lerpRange (i,6,0.9f,2.0f);
                pr.sustain = lerpRange (i,7,0.05f,0.45f); pr.release = lerpRange (i,8,1.2f,3.0f);
                pr.cutoffBase = lerpRange (i,9,3200.0f,7200.0f); pr.resonance = lerpRange (i,10,0.1f,0.35f);
                pr.filterEnvAmt = lerpRange (i,11,0.25f,0.65f); pr.chorusDepth = lerpRange (i,12,0.4f,0.8f);
                pr.delayMix = lerpRange (i,13,0.2f,0.38f); pr.reverbMix = lerpRange (i,14,0.5f,0.85f);
                pr.drive = lerpRange (i,15,0.03f,0.25f);
                pr.calor = lerpRange (i,16,0.3f,0.6f); pr.brillo = lerpRange (i,17,0.6f,0.9f);
                pr.movimiento = lerpRange (i,18,0.4f,0.75f); pr.espacio = lerpRange (i,19,0.6f,0.92f);
                break;
            case 3: // ARPS / plucks short
                pr.sawMix = lerpRange (i,1,0.15f,0.55f); pr.triMix = lerpRange (i,2,0.4f,0.8f); pr.squareMix = lerpRange (i,20,0.0f,0.25f);
                pr.detuneCents = lerpRange (i,3,2.0f,9.0f); pr.subLevel = lerpRange (i,4,0.03f,0.16f);
                pr.attack = 0.002f; pr.decay = lerpRange (i,6,0.25f,0.65f);
                pr.sustain = lerpRange (i,7,0.03f,0.18f); pr.release = lerpRange (i,8,0.3f,0.8f);
                pr.cutoffBase = lerpRange (i,9,3000.0f,5600.0f); pr.resonance = lerpRange (i,10,0.25f,0.55f);
                pr.filterEnvAmt = lerpRange (i,11,0.5f,0.9f); pr.chorusDepth = lerpRange (i,12,0.15f,0.45f);
                pr.delayMix = lerpRange (i,13,0.18f,0.36f); pr.reverbMix = lerpRange (i,14,0.3f,0.6f);
                pr.drive = lerpRange (i,15,0.05f,0.25f);
                pr.calor = lerpRange (i,16,0.3f,0.55f); pr.brillo = lerpRange (i,17,0.6f,0.88f);
                pr.movimiento = lerpRange (i,18,0.2f,0.5f); pr.espacio = lerpRange (i,19,0.4f,0.7f);
                break;
            default: // BASS deep dembow
                pr.sawMix = lerpRange (i,1,0.25f,0.6f); pr.triMix = lerpRange (i,2,0.2f,0.55f); pr.squareMix = lerpRange (i,20,0.1f,0.4f);
                pr.detuneCents = lerpRange (i,3,2.0f,8.0f); pr.subLevel = lerpRange (i,4,0.35f,0.65f);
                pr.attack = lerpRange (i,5,0.002f,0.02f); pr.decay = lerpRange (i,6,0.3f,0.8f);
                pr.sustain = lerpRange (i,7,0.4f,0.7f); pr.release = lerpRange (i,8,0.25f,0.7f);
                pr.cutoffBase = lerpRange (i,9,500.0f,1400.0f); pr.resonance = lerpRange (i,10,0.25f,0.55f);
                pr.filterEnvAmt = lerpRange (i,11,0.3f,0.7f); pr.chorusDepth = lerpRange (i,12,0.05f,0.25f);
                pr.delayMix = lerpRange (i,13,0.03f,0.14f); pr.reverbMix = lerpRange (i,14,0.1f,0.3f);
                pr.drive = lerpRange (i,15,0.25f,0.55f);
                pr.calor = lerpRange (i,16,0.55f,0.85f); pr.brillo = lerpRange (i,17,0.25f,0.55f);
                pr.movimiento = lerpRange (i,18,0.1f,0.35f); pr.espacio = lerpRange (i,19,0.15f,0.4f);
                break;
        }
        pr.chorusRate = lerpRange (i, 21, 0.18f, 0.75f);
        out.push_back (pr);
    }
    return out;
}

const std::vector<ZtlPreset> ZtlAudioProcessor::presets = makePresets();

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&p] (const char* id, const char* name, float def) {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), def));
    };
    add ("calor", "CALOR", 0.65f);
    add ("brillo", "BRILLO", 0.45f);
    add ("movimiento", "MOVIMIENTO", 0.55f);
    add ("espacio", "ESPACIO", 0.70f);
    add ("master", "MASTER", 0.8f);
    return { p.begin(), p.end() };
}

ZtlAudioProcessor::ZtlAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ZTL", makeLayout())
{
    delayL.assign (192000, 0.0f); delayR.assign (192000, 0.0f);
    const int combSizes[4] = { 1557, 1617, 1491, 1422 };
    for (int i = 0; i < 4; ++i) { combsL[i].buf.assign (combSizes[i], 0.0f); combsR[i].buf.assign (combSizes[i] + 23, 0.0f); }
    apsL[0].buf.assign (225, 0.0f); apsL[1].buf.assign (341, 0.0f);
    apsR[0].buf.assign (225, 0.0f); apsR[1].buf.assign (341, 0.0f);
}

bool ZtlAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void ZtlAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    for (auto& v : voices) v = Voice {};
    std::fill (chorusL.begin(), chorusL.end(), 0.0f);
    std::fill (chorusR.begin(), chorusR.end(), 0.0f);
    std::fill (delayL.begin(), delayL.end(), 0.0f);
    std::fill (delayR.begin(), delayR.end(), 0.0f);
}

const juce::String ZtlAudioProcessor::getProgramName (int index)
{
    return (index >= 0 && index < (int) presets.size()) ? presets[(size_t) index].name : "";
}

void ZtlAudioProcessor::applyPreset (int index)
{
    if (index < 0 || index >= (int) presets.size()) return;
    currentPreset = index;
    engine = presets[(size_t) index];
    auto set = [this] (const char* id, float v) {
        if (auto* par = apvts.getParameter (id)) par->setValueNotifyingHost (v);
    };
    set ("calor", engine.calor); set ("brillo", engine.brillo);
    set ("movimiento", engine.movimiento); set ("espacio", engine.espacio);
}

void ZtlAudioProcessor::noteOn (int note, float vel)
{
    Voice* slot = nullptr;
    for (auto& v : voices) if (! v.active) { slot = &v; break; }
    if (slot == nullptr) { float quietest = 10.0f; for (auto& v : voices) if (v.env < quietest) { quietest = v.env; slot = &v; } }
    if (slot == nullptr) return;
    *slot = Voice {};
    slot->active = true; slot->note = note; slot->velocity = vel;
    slot->freq = juce::MidiMessage::getMidiNoteInHertz (note);
    slot->phase1 = rng.nextDouble(); slot->phase2 = rng.nextDouble();
    float pan = juce::jlimit (-0.6f, 0.6f, (note - 60) * 0.02f);
    slot->panL = std::sqrt (0.5f * (1.0f - pan)); slot->panR = std::sqrt (0.5f * (1.0f + pan));
}

void ZtlAudioProcessor::noteOff (int note)
{
    for (auto& v : voices)
        if (v.active && v.note == note && ! v.releasing) { v.releasing = true; v.envStage = 3; }
}

static float oscSample (double phase, const ZtlPreset& e)
{
    float saw = (float) (2.0 * phase - 1.0);
    float tri = (float) (phase < 0.5 ? 4.0 * phase - 1.0 : 3.0 - 4.0 * phase);
    float sq  = phase < 0.5 ? 0.7f : -0.7f;
    float mix = e.sawMix + e.triMix + e.squareMix;
    if (mix < 0.001f) mix = 1.0f;
    return (saw * e.sawMix + tri * e.triMix + sq * e.squareMix) / mix;
}

void ZtlAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);

    const float calor = apvts.getRawParameterValue ("calor")->load();
    const float brillo = apvts.getRawParameterValue ("brillo")->load();
    const float mov = apvts.getRawParameterValue ("movimiento")->load();
    const float esp = apvts.getRawParameterValue ("espacio")->load();
    const float master = apvts.getRawParameterValue ("master")->load();

    const int numSamples = buffer.getNumSamples();
    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

    // MIDI events at sample 0 granularity per block segment
    int samplePos = 0;
    auto renderSegment = [&] (int from, int to)
    {
        for (int i = from; i < to; ++i)
        {
            lfoPhase += (engine.chorusRate * (0.3 + mov * 1.7)) / sr;
            if (lfoPhase >= 1.0) lfoPhase -= 1.0;
            float lfo = std::sin ((float) (lfoPhase * juce::MathConstants<double>::twoPi));
            float cutoff = engine.cutoffBase * std::pow (2.0f, (brillo - 0.5f) * 3.0f)
                         * (1.0f + lfo * mov * 0.35f);
            cutoff = juce::jlimit (80.0f, 16000.0f, cutoff);
            float g = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * cutoff / (float) sr);
            float driveAmt = 1.0f + calor * 2.2f * engine.drive * 3.0f;

            float sumL = 0.0f, sumR = 0.0f;
            for (auto& v : voices)
            {
                if (! v.active) continue;
                // ADSR
                float atkRate = 1.0f / juce::jmax (1.0f, engine.attack * (float) sr);
                float decRate = 1.0f / juce::jmax (1.0f, engine.decay * (float) sr);
                float relRate = 1.0f / juce::jmax (1.0f, engine.release * (float) sr);
                switch (v.envStage)
                {
                    case 0: v.env += atkRate; if (v.env >= 1.0f) { v.env = 1.0f; v.envStage = 1; } break;
                    case 1: v.env -= decRate * (1.0f - engine.sustain); if (v.env <= engine.sustain) { v.env = engine.sustain; v.envStage = 2; } break;
                    case 2: break;
                    case 3: v.env -= relRate; if (v.env <= 0.0f) { v.env = 0.0f; v.active = false; continue; } break;
                }
                float detune = engine.detuneCents * (1.0f + lfo * mov * 0.6f);
                double f1 = v.freq * std::pow (2.0, -detune / 2400.0);
                double f2 = v.freq * std::pow (2.0,  detune / 2400.0);
                v.phase1 += f1 / sr; if (v.phase1 >= 1.0) v.phase1 -= 1.0;
                v.phase2 += f2 / sr; if (v.phase2 >= 1.0) v.phase2 -= 1.0;
                v.phaseSub += (v.freq * 0.5) / sr; if (v.phaseSub >= 1.0) v.phaseSub -= 1.0;
                float s = 0.5f * (oscSample (v.phase1, engine) + oscSample (v.phase2, engine));
                s += engine.subLevel * std::sin ((float) (v.phaseSub * juce::MathConstants<double>::twoPi));
                // warm saturation
                s = std::tanh (s * driveAmt) / std::tanh (driveAmt);
                // 2-pole lowpass with resonance-ish feedback
                float fenvCut = g * (1.0f + engine.filterEnvAmt * v.env * 1.5f);
                fenvCut = juce::jmin (0.99f, fenvCut);
                v.lp1 += fenvCut * (s - v.lp1 + engine.resonance * 0.6f * (v.lp1 - v.lp2));
                v.lp2 += fenvCut * (v.lp1 - v.lp2);
                float out = v.lp2 * v.env * v.velocity * 0.22f;
                sumL += out * v.panL; sumR += out * v.panR;
            }

            // chorus (movimiento)
            chorusL[(size_t) chorusWrite] = sumL; chorusR[(size_t) chorusWrite] = sumR;
            float chDepth = mov * engine.chorusDepth;
            int d1 = (int) ((0.012 + 0.008 * lfo) * sr);
            int d2 = (int) ((0.012 - 0.008 * lfo) * sr);
            float cL = chorusL[(size_t) ((chorusWrite - d1 + chorusSize) % chorusSize)];
            float cR = chorusR[(size_t) ((chorusWrite - d2 + chorusSize) % chorusSize)];
            chorusWrite = (chorusWrite + 1) % chorusSize;
            sumL = sumL * (1.0f - 0.35f * chDepth) + cL * 0.35f * chDepth;
            sumR = sumR * (1.0f - 0.35f * chDepth) + cR * 0.35f * chDepth;

            // delay (espacio) ~ dotted feel 0.34s
            int delaySamples = (int) (0.34 * sr);
            int readIdx = (delayWrite - delaySamples + (int) delayL.size()) % (int) delayL.size();
            float dlyMix = esp * engine.delayMix;
            float dL = delayL[(size_t) readIdx], dR = delayR[(size_t) readIdx];
            delayL[(size_t) delayWrite] = sumL + dR * 0.35f;
            delayR[(size_t) delayWrite] = sumR + dL * 0.35f;
            delayWrite = (delayWrite + 1) % (int) delayL.size();
            sumL += dL * dlyMix; sumR += dR * dlyMix;

            // reverb (espacio) with shimmer-ish bright feedback
            float revMix = esp * engine.reverbMix;
            auto runReverb = [&] (float in, std::array<Comb,4>& combs, std::array<Allpass,2>& aps)
            {
                float acc = 0.0f;
                for (auto& c : combs)
                {
                    float y = c.buf[(size_t) c.idx];
                    c.lp += 0.25f * (y - c.lp);
                    c.buf[(size_t) c.idx] = in + c.lp * 0.84f;
                    c.idx = (c.idx + 1) % (int) c.buf.size();
                    acc += y;
                }
                acc *= 0.25f;
                for (auto& a : aps)
                {
                    float y = a.buf[(size_t) a.idx];
                    float x = acc + y * 0.5f;
                    a.buf[(size_t) a.idx] = x;
                    a.idx = (a.idx + 1) % (int) a.buf.size();
                    acc = y - x * 0.5f;
                }
                return acc;
            };
            float rL = runReverb (sumL, combsL, apsL);
            float rR = runReverb (sumR, combsR, apsR);
            sumL += rL * revMix; sumR += rR * revMix;

            float oL = std::tanh (sumL * master * 1.4f);
            float oR = std::tanh (sumR * master * 1.4f);
            outL[i] = oL; if (outR != outL) outR[i] = oR;
            float pk = juce::jmax (std::abs (oL), std::abs (oR));
            if (pk > outPeak.load()) outPeak.store (pk);
        }
    };

    for (const auto meta : midi)
    {
        int pos = juce::jlimit (0, numSamples, meta.samplePosition);
        if (pos > samplePos) { renderSegment (samplePos, pos); samplePos = pos; }
        auto msg = meta.getMessage();
        if (msg.isNoteOn()) noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff()) noteOff (msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            for (auto& v : voices) { v.releasing = true; v.envStage = 3; }
    }
    if (samplePos < numSamples) renderSegment (samplePos, numSamples);
    outPeak.store (outPeak.load() * 0.92f);
}

juce::AudioProcessorEditor* ZtlAudioProcessor::createEditor() { return new ZtlAudioProcessorEditor (*this); }

void ZtlAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    juce::MemoryOutputStream mos (destData, true);
    state.writeToStream (mos);
}

void ZtlAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto tree = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);
    if (tree.isValid())
    {
        int p = (int) tree.getProperty ("preset", 0);
        if (p >= 0 && p < (int) presets.size()) { currentPreset = p; engine = presets[(size_t) p]; }
        apvts.replaceState (tree);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ZtlAudioProcessor(); }
