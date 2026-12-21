#include "PluginEditor.h"
#include <cmath>

static const juce::Colour cream   { 0xfff6ecd7 };
static const juce::Colour creamDk { 0xffe9d9b8 };
static const juce::Colour gold    { 0xffc9973f };
static const juce::Colour goldLt  { 0xffe8c877 };
static const juce::Colour brown   { 0xff3d2812 };
static const juce::Colour brownDk { 0xff241708 };
static const juce::Colour wood    { 0xff7a4a22 };
static const juce::Colour woodDk  { 0xff4e2e17 };

// ---------- metallic gold knob ----------
void ZtlLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float pos, float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    float angle = startAngle + pos * (endAngle - startAngle);

    // tick marks
    g.setColour (brown.withAlpha (0.55f));
    for (int i = 0; i <= 10; ++i)
    {
        float a = startAngle + (endAngle - startAngle) * (float) i / 10.0f;
        auto p1 = centre.getPointOnCircumference (radius + 3.0f, a);
        auto p2 = centre.getPointOnCircumference (radius + (i % 5 == 0 ? 9.0f : 6.0f), a);
        g.drawLine ({ p1, p2 }, 1.4f);
    }
    // value arc
    juce::Path arc;
    arc.addCentredArc (centre.x, centre.y, radius + 1.0f, radius + 1.0f, 0.0f, startAngle, angle, true);
    g.setColour (gold);
    g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // metallic body
    juce::ColourGradient body (juce::Colour (0xfff3ddae), centre.x - radius, centre.y - radius,
                               juce::Colour (0xff9a6b24), centre.x + radius, centre.y + radius, false);
    body.addColour (0.45, goldLt);
    body.addColour (0.75, juce::Colour (0xffb98a3a));
    g.setGradientFill (body);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (brown.withAlpha (0.65f));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.6f);
    // inner cap + pointer
    float ir = radius * 0.68f;
    juce::ColourGradient cap (cream, centre.x - ir, centre.y - ir, creamDk, centre.x + ir, centre.y + ir, false);
    g.setGradientFill (cap);
    g.fillEllipse (centre.x - ir, centre.y - ir, ir * 2.0f, ir * 2.0f);
    auto tip = centre.getPointOnCircumference (ir * 0.92f, angle);
    g.setColour (brown);
    g.drawLine ({ centre, tip }, 3.2f);
    g.fillEllipse (centre.x - 3.0f, centre.y - 3.0f, 6.0f, 6.0f);
}

// ---------- editor ----------
ZtlAudioProcessorEditor::ZtlAudioProcessorEditor (ZtlAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    setSize (1240, 760);

    auto setupKnob = [this] (juce::Slider& s, juce::Label& l, juce::Label& v, const char* text)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.onValueChange = [this] { updateValueLabels(); };
        addAndMakeVisible (s);
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, brown);
        l.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        addAndMakeVisible (l);
        v.setJustificationType (juce::Justification::centred);
        v.setColour (juce::Label::textColourId, brown);
        v.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        addAndMakeVisible (v);
    };
    setupKnob (calor, calorL, calorV, "CALOR");
    setupKnob (brillo, brilloL, brilloV, "BRILLO");
    setupKnob (movimiento, movimientoL, movimientoV, "MOVIMIENTO");
    setupKnob (espacio, espacioL, espacioV, "ESPACIO");
    setupKnob (master, masterL, masterV, "MASTER");
    aCalor = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "calor", calor);
    aBrillo = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "brillo", brillo);
    aMov = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "movimiento", movimiento);
    aEsp = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "espacio", espacio);
    aMaster = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "master", master);

    for (auto* b : { &prevBtn, &nextBtn })
    {
        b->setColour (juce::TextButton::buttonColourId, brown);
        b->setColour (juce::TextButton::textColourOffId, goldLt);
        addAndMakeVisible (*b);
    }
    int total = (int) ZtlAudioProcessor::presets.size();
    prevBtn.onClick = [this, total] { proc.applyPreset ((proc.getCurrentPreset() + total - 1) % total); refreshPreset(); };
    nextBtn.onClick = [this, total] { proc.applyPreset ((proc.getCurrentPreset() + 1) % total); refreshPreset(); };

    static const char* cats[6] = { "ALL", "PADS", "CHORDS", "TEXTURES", "ARPS", "BASS" };
    for (int i = 0; i < 6; ++i)
    {
        auto& b = catBtns[(size_t) i];
        b.setButtonText (cats[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (77);
        b.setColour (juce::TextButton::buttonColourId, cream);
        b.setColour (juce::TextButton::buttonOnColourId, brown);
        b.setColour (juce::TextButton::textColourOffId, brown.withAlpha (0.7f));
        b.setColour (juce::TextButton::textColourOnId, goldLt);
        juce::String cat = cats[i];
        b.onClick = [this, cat] { currentCategory = cat; rebuildFilter(); };
        addAndMakeVisible (b);
    }
    catBtns[0].setToggleState (true, juce::dontSendNotification);

    presetList.setModel (this);
    presetList.setRowHeight (34);
    presetList.setColour (juce::ListBox::backgroundColourId, cream.withAlpha (0.55f));
    presetList.setColour (juce::ListBox::outlineColourId, gold.withAlpha (0.6f));
    presetList.setOutlineThickness (1);
    addAndMakeVisible (presetList);

    keyboard.setAvailableRange (36, 84);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, cream);
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, brownDk);
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, gold.withAlpha (0.7f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, gold.withAlpha (0.35f));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, gold.withAlpha (0.75f));
    addAndMakeVisible (keyboard);

    rebuildFilter();
    refreshPreset();
    updateValueLabels();
    startTimerHz (30);
}

ZtlAudioProcessorEditor::~ZtlAudioProcessorEditor() { setLookAndFeel (nullptr); }

void ZtlAudioProcessorEditor::timerCallback()
{
    animPhase += 0.035f;
    if (animPhase > juce::MathConstants<float>::twoPi) animPhase -= juce::MathConstants<float>::twoPi;
    repaint (displayBounds);
    repaint (meterBounds);
}

void ZtlAudioProcessorEditor::rebuildFilter()
{
    filtered.clear();
    for (int i = 0; i < (int) ZtlAudioProcessor::presets.size(); ++i)
        if (currentCategory == "ALL" || currentCategory == ZtlAudioProcessor::presets[(size_t) i].category)
            filtered.push_back (i);
    presetList.updateContent();
    refreshPreset();
}

void ZtlAudioProcessorEditor::refreshPreset()
{
    for (int row = 0; row < (int) filtered.size(); ++row)
        if (filtered[(size_t) row] == proc.getCurrentPreset())
        {
            presetList.selectRow (row, false, true);
            presetList.scrollToEnsureRowIsOnscreen (row);
            break;
        }
    presetList.repaint();
    repaint();
    updateValueLabels();
}

void ZtlAudioProcessorEditor::updateValueLabels()
{
    auto fmt = [] (juce::Slider& s) { return juce::String ((int) std::round (s.getValue() * 100.0)); };
    calorV.setText (fmt (calor), juce::dontSendNotification);
    brilloV.setText (fmt (brillo), juce::dontSendNotification);
    movimientoV.setText (fmt (movimiento), juce::dontSendNotification);
    espacioV.setText (fmt (espacio), juce::dontSendNotification);
    masterV.setText (fmt (master), juce::dontSendNotification);
}

void ZtlAudioProcessorEditor::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= (int) filtered.size()) return;
    int idx = filtered[(size_t) row];
    bool active = idx == proc.getCurrentPreset();
    if (active || selected)
    {
        g.setColour (brown);
        g.fillRoundedRectangle (juce::Rectangle<int> (2, 2, width - 4, height - 4).toFloat(), 6.0f);
    }
    auto textCol = active ? cream : brown;
    g.setColour (active ? goldLt : brown.withAlpha (0.55f));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (juce::String (idx + 1).paddedLeft ('0', 2), 10, 0, 34, height, juce::Justification::centredLeft);
    g.setColour (textCol);
    g.setFont (juce::FontOptions (15.0f, active ? juce::Font::bold : juce::Font::plain));
    g.drawText (ZtlAudioProcessor::presets[(size_t) idx].name, 48, 0, width - 150, height, juce::Justification::centredLeft);
    g.setColour (active ? goldLt : brown.withAlpha (0.5f));
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText (ZtlAudioProcessor::presets[(size_t) idx].category, width - 96, 0, 86, height, juce::Justification::centredRight);
}

void ZtlAudioProcessorEditor::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < (int) filtered.size())
    {
        proc.applyPreset (filtered[(size_t) row]);
        refreshPreset();
    }
}

void ZtlAudioProcessorEditor::selectedRowsChanged (int row)
{
    if (row >= 0 && row < (int) filtered.size() && filtered[(size_t) row] != proc.getCurrentPreset())
    {
        proc.applyPreset (filtered[(size_t) row]);
        refreshPreset();
    }
}

void ZtlAudioProcessorEditor::drawDisplay (juce::Graphics& g)
{
    auto d = displayBounds.toFloat();
    juce::ColourGradient bg (juce::Colour (0xff3a2410), d.getX(), d.getY(),
                             juce::Colour (0xff120a04), d.getX(), d.getBottom(), false);
    bg.addColour (0.55, juce::Colour (0xff5a3410));
    g.setGradientFill (bg);
    g.fillRoundedRectangle (d, 10.0f);
    g.saveState();
    juce::Path clip; clip.addRoundedRectangle (d, 10.0f);
    g.reduceClipRegion (clip);

    // sunset sun
    float sunX = d.getRight() - d.getWidth() * 0.20f;
    float sunY = d.getY() + d.getHeight() * 0.58f;
    juce::ColourGradient sun (juce::Colour (0xffffd98a).withAlpha (0.95f), sunX, sunY - 46.0f,
                              juce::Colour (0xffc97a2e).withAlpha (0.15f), sunX, sunY + 46.0f, false);
    g.setGradientFill (sun);
    g.fillEllipse (sunX - 46.0f, sunY - 46.0f, 92.0f, 92.0f);

    // layered golden waves
    for (int layer = 0; layer < 7; ++layer)
    {
        juce::Path wave;
        float baseY = d.getY() + d.getHeight() * (0.34f + 0.075f * (float) layer);
        float amp = 16.0f + 7.0f * (float) layer;
        for (float x = 0; x <= d.getWidth(); x += 6.0f)
        {
            float t = x / d.getWidth();
            float env = std::sin (t * juce::MathConstants<float>::pi);
            float y = baseY + std::sin (t * 9.0f + animPhase + (float) layer * 0.7f) * amp * env
                    + std::sin (t * 23.0f - animPhase * 1.6f) * amp * 0.28f * env;
            if (x == 0) wave.startNewSubPath (d.getX() + x, y);
            else wave.lineTo (d.getX() + x, y);
        }
        g.setColour (goldLt.withAlpha (0.16f + 0.10f * (float) layer));
        g.strokePath (wave, juce::PathStrokeType (1.6f));
    }

    // simple palm silhouette (vector strokes)
    g.setColour (brownDk.withAlpha (0.9f));
    float px = d.getRight() - d.getWidth() * 0.085f;
    float py = d.getBottom() - 44.0f;
    juce::Path trunk;
    trunk.startNewSubPath (px, py);
    trunk.quadraticTo (px - 8.0f, py - 70.0f, px - 20.0f, py - 118.0f);
    g.strokePath (trunk, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    for (int i = 0; i < 6; ++i)
    {
        float a = -2.7f + (float) i * 0.52f;
        juce::Path frond;
        frond.startNewSubPath (px - 20.0f, py - 118.0f);
        frond.quadraticTo (px - 20.0f + std::cos (a) * 42.0f, py - 118.0f + std::sin (a) * 30.0f - 14.0f,
                           px - 20.0f + std::cos (a) * 66.0f, py - 118.0f + std::sin (a) * 42.0f + 16.0f);
        g.strokePath (frond, juce::PathStrokeType (3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.restoreState();

    // bottom labels inside display
    auto strip = displayBounds.removeFromBottom (40);
    g.setColour (brownDk.withAlpha (0.72f));
    g.fillRect (strip);
    static const char* labels[4] = { "OSC  SAW + SUB", "FILTER  LP", "CHORUS  STEREO", "REVERB  PLATE" };
    int w = strip.getWidth() / 4;
    g.setColour (goldLt);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    for (int i = 0; i < 4; ++i)
        g.drawText (labels[i], strip.getX() + i * w, strip.getY(), w, strip.getHeight(), juce::Justification::centred);
    g.setColour (gold.withAlpha (0.8f));
    g.drawRoundedRectangle (d, 10.0f, 1.4f);
}

void ZtlAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    // wood side panels with grain
    for (int side = 0; side < 2; ++side)
    {
        auto panel = side == 0 ? bounds.removeFromLeft (34) : bounds.removeFromRight (34);
        juce::ColourGradient wg (wood, (float) panel.getX(), 0, woodDk, (float) panel.getRight(), 0, false);
        g.setGradientFill (wg);
        g.fillRect (panel);
        g.setColour (woodDk.withAlpha (0.55f));
        for (int x = panel.getX() + 6; x < panel.getRight(); x += 7)
            g.drawVerticalLine (x, 0, (float) getHeight());
    }
    juce::ColourGradient grad (cream, 0, 0, creamDk, 0, (float) getHeight(), false);
    g.setGradientFill (grad);
    g.fillRect (bounds);
    g.setColour (gold.withAlpha (0.65f));
    g.drawRect (bounds, 1);

    // header left: logo
    auto header = bounds.withHeight (104);
    g.setColour (brown);
    g.setFont (juce::FontOptions (58.0f, juce::Font::bold));
    g.drawText ("ZTL", header.getX() + 22, 8, 220, 62, juce::Justification::centredLeft);
    g.setColour (gold);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("R E G G A E T O N   P A D   S Y N T H", header.getX() + 24, 70, 320, 20, juce::Justification::centredLeft);
    g.setColour (brown.withAlpha (0.75f));
    g.setFont (juce::FontOptions (12.0f, juce::Font::italic));
    g.drawText ("Warmth. Space. Movimiento.", header.getX() + 24, 88, 320, 16, juce::Justification::centredLeft);

    // header centre: current preset
    const auto& pr = ZtlAudioProcessor::presets[(size_t) proc.getCurrentPreset()];
    g.setColour (brown);
    g.setFont (juce::FontOptions (40.0f, juce::Font::bold));
    g.drawText (pr.name, bounds.getX() + 390, 12, 470, 52, juce::Justification::centred);
    g.setColour (gold);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (juce::String (pr.category) + "   •   ATMOSPHERIC   •   128 PRESETS",
                bounds.getX() + 390, 66, 470, 20, juce::Justification::centred);

    // header right
    g.setColour (brown.withAlpha (0.8f));
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText ("ZTL  v2.0", bounds.getRight() - 190, 22, 150, 22, juce::Justification::centredRight);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (gold);
    g.drawText ("VST3", bounds.getRight() - 190, 48, 150, 18, juce::Justification::centredRight);
    // meter
    g.setColour (brown.withAlpha (0.2f));
    g.fillRoundedRectangle (meterBounds.toFloat(), 3.0f);
    float level = juce::jlimit (0.0f, 1.0f, proc.outPeak.load());
    g.setColour (gold);
    g.fillRoundedRectangle (meterBounds.withWidth ((int) (meterBounds.getWidth() * level)).toFloat(), 3.0f);

    g.setColour (gold.withAlpha (0.8f));
    g.fillRect (bounds.getX() + 18, 108, bounds.getWidth() - 36, 2);

    // MACROS title (right column)
    g.setColour (brown.withAlpha (0.8f));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("—  M A C R O S  —", bounds.getRight() - 300, 122, 282, 20, juce::Justification::centred);

    drawDisplay (g);
}

void ZtlAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromLeft (34); area.removeFromRight (34);
    meterBounds = { area.getRight() - 190, 74, 150, 8 };
    area.removeFromTop (116);

    auto keyboardArea = area.removeFromBottom (118);
    keyboard.setBounds (keyboardArea.reduced (14, 8));
    area.removeFromBottom (6);

    // left column: categories + preset list
    auto left = area.removeFromLeft (372).reduced (14, 4);
    auto catRow = left.removeFromTop (30);
    int cw = catRow.getWidth() / 6;
    for (int i = 0; i < 6; ++i)
        catBtns[(size_t) i].setBounds (catRow.removeFromLeft (cw).reduced (2, 2));
    left.removeFromTop (6);
    auto navRow = left.removeFromBottom (34);
    prevBtn.setBounds (navRow.removeFromLeft (70).reduced (2));
    nextBtn.setBounds (navRow.removeFromRight (70).reduced (2));
    presetList.setBounds (left);

    // right column: macros 2x2 + master
    auto right = area.removeFromRight (300).reduced (10, 4);
    right.removeFromTop (26); // MACROS title painted
    auto grid = right.removeFromTop (330);
    juce::Slider* knobs[4] = { &calor, &brillo, &movimiento, &espacio };
    juce::Label* labels[4] = { &calorL, &brilloL, &movimientoL, &espacioL };
    juce::Label* values[4] = { &calorV, &brilloV, &movimientoV, &espacioV };
    for (int row = 0; row < 2; ++row)
    {
        auto r = grid.removeFromTop (165);
        for (int col = 0; col < 2; ++col)
        {
            int i = row * 2 + col;
            auto cell = r.removeFromLeft (r.getWidth() / (2 - col));
            labels[i]->setBounds (cell.removeFromTop (20));
            values[i]->setBounds (cell.removeFromBottom (24));
            knobs[i]->setBounds (cell.reduced (16, 2));
        }
    }
    auto masterCell = right.removeFromTop (120);
    masterL.setBounds (masterCell.removeFromTop (20));
    masterV.setBounds (masterCell.removeFromBottom (22));
    master.setBounds (masterCell.withSizeKeepingCentre (92, 78));

    // centre display
    displayBounds = area.reduced (12, 8);
}
