#include "PluginEditor.h"
#include <cmath>

namespace RVerbColors
{
    const juce::Colour outerSilver     { 0xffb8bcc2 };
    const juce::Colour outerDarkEdge   { 0xff4a4e54 };
    const juce::Colour topToolbarBg    { 0xff2b2e33 };
    const juce::Colour panelBlueTop    { 0xff09253d };
    const juce::Colour panelBlueBot    { 0xff041220 };
    const juce::Colour screenBg        { 0xff02091c };
    const juce::Colour cyanText        { 0xff5fd3f3 };
    const juce::Colour orangeAmber     { 0xffe08010 };
    const juce::Colour boxFill         { 0xff07131e };
    const juce::Colour boxBorder       { 0xff546a7b };
}

RVerbLookAndFeel::RVerbLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, RVerbColors::orangeAmber);
    setColour (juce::Slider::textBoxBackgroundColourId, RVerbColors::boxFill);
    setColour (juce::Slider::textBoxOutlineColourId, RVerbColors::boxBorder);
    setColour (juce::ComboBox::backgroundColourId, RVerbColors::boxFill);
    setColour (juce::ComboBox::textColourId, RVerbColors::orangeAmber);
    setColour (juce::ComboBox::outlineColourId, RVerbColors::boxBorder);
    setColour (juce::ComboBox::arrowColourId, juce::Colours::lightgrey);
}

void RVerbLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float, float,
                                         juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearVertical)
        return;

    float centerX = x + width * 0.5f;
    float trackTop = y + 12.0f;
    float trackBot = y + height - 12.0f;

    g.setColour (juce::Colour (0xff01060c));
    g.fillRect (centerX - 2.0f, trackTop, 4.0f, trackBot - trackTop);
    g.setColour (juce::Colour (0xff2b4358));
    g.drawRect (centerX - 2.0f, trackTop, 4.0f, trackBot - trackTop, 1.0f);

    float thumbW = 46.0f;
    float thumbH = 20.0f;
    float clampedY = juce::jlimit (trackTop, trackBot - thumbH, sliderPos - thumbH * 0.5f);
    juce::Rectangle<float> thumbRect (centerX - thumbW * 0.5f, clampedY, thumbW, thumbH);

    g.setColour (juce::Colour (0xff78838e));
    g.fillRect (thumbRect);
    g.setColour (juce::Colour (0xff1a222b));
    g.drawRect (thumbRect, 1.0f);

    auto inner = thumbRect.reduced (2.0f);
    g.setColour (RVerbColors::boxFill);
    g.fillRect (inner);

    juce::String valText;
    if (slider.getName() == "Decay" && std::abs (slider.getValue()) < 0.03)
        valText = "Linear";
    else
        valText = juce::String (slider.getValue(), slider.getNumDecimalPlaces());

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText (valText, inner, juce::Justification::centred, false);
}

DampingGraph::DampingGraph (juce::AudioProcessorValueTreeState& vts) : apvts (vts) {}

void DampingGraph::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.fillAll (RVerbColors::screenBg);
    g.setColour (juce::Colour (0xff3c5266));
    g.drawRect (b, 1.0f);

    g.setColour (RVerbColors::cyanText);
    g.setFont (juce::FontOptions (11.5f));
    g.drawText ("Reverb Damping (Hz)", b.reduced (6, 3), juce::Justification::topLeft, false);

    float lf = apvts.getRawParameterValue ("dampLowFreq")->load();
    float lr = apvts.getRawParameterValue ("dampLowRatio")->load();
    float hf = apvts.getRawParameterValue ("dampHighFreq")->load();
    float hr = apvts.getRawParameterValue ("dampHighRatio")->load();

    auto freqToX = [&] (float f) {
        float norm = (std::log10 (juce::jlimit (16.0f, 16000.0f, f)) - std::log10 (16.0f)) / (std::log10 (16000.0f) - std::log10 (16.0f));
        return b.getX() + norm * b.getWidth();
    };
    auto ratioToY = [&] (float r) {
        float midY = b.getY() + b.getHeight() * 0.48f;
        return midY - (r - 1.0f) * (b.getHeight() * 0.35f);
    };

    float x1 = freqToX (lf), y1 = ratioToY (lr);
    float x2 = freqToX (hf), y2 = ratioToY (hr);

    juce::Path curve;
    curve.startNewSubPath (b.getX(), y1);
    for (float x = b.getX(); x <= b.getRight(); x += 3.0f)
    {
        float tLow  = 1.0f / (1.0f + std::exp ((x - x1) * 0.08f));
        float tHigh = 1.0f / (1.0f + std::exp ((x2 - x) * 0.08f));
        float y = ratioToY (1.0f) + (y1 - ratioToY (1.0f)) * tLow + (y2 - ratioToY (1.0f)) * tHigh;
        curve.lineTo (x, y);
    }

    juce::Path fillPath (curve);
    fillPath.lineTo (b.getRight(), b.getBottom() - 14.0f);
    fillPath.lineTo (b.getX(), b.getBottom() - 14.0f);
    fillPath.closeSubPath();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0x662266aa), 0, b.getY() + 25.0f,
                                             juce::Colour (0x220a2244), 0, b.getBottom(), false));
    g.fillPath (fillPath);

    g.setColour (juce::Colour (0xff4ca3dd));
    g.strokePath (curve, juce::PathStrokeType (1.8f));

    for (auto pt : { juce::Point<float> (x1, y1), juce::Point<float> (x2, y2) })
    {
        g.setColour (juce::Colours::white);
        g.drawEllipse (pt.x - 4.5f, pt.y - 4.5f, 9.0f, 9.0f, 1.3f);
        g.fillEllipse (pt.x - 1.5f, pt.y - 1.5f, 3.0f, 3.0f);
    }

    g.setColour (juce::Colours::lightgrey);
    g.setFont (juce::FontOptions (10.0f));
    const char* freqs[] = { "16", "62", "250", "1k", "4k", "16k" };
    float fVals[] = { 16.0f, 62.0f, 250.0f, 1000.0f, 4000.0f, 16000.0f };
    for (int i = 0; i < 6; ++i)
        g.drawText (freqs[i], static_cast<int> (freqToX (fVals[i])) - 12, static_cast<int> (b.getBottom() - 13), 24, 12, juce::Justification::centred);
}

void DampingGraph::mouseDown (const juce::MouseEvent& e)
{
    draggingNode = (e.position.x < getWidth() * 0.5f) ? 1 : 2;
    mouseDrag (e);
}

void DampingGraph::mouseDrag (const juce::MouseEvent& e)
{
    float normX = juce::jlimit (0.0f, 1.0f, e.position.x / static_cast<float> (getWidth()));
    float freq = std::pow (10.0f, std::log10 (16.0f) + normX * (std::log10 (16000.0f) - std::log10 (16.0f)));
    float midY = getHeight() * 0.48f;
    float ratio = juce::jlimit (0.1f, 2.0f, 1.0f - (e.position.y - midY) / (getHeight() * 0.35f));

    if (draggingNode == 1)
    {
        if (auto* p = apvts.getParameter ("dampLowFreq"))  p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (16.0f, 1600.0f, freq)));
        if (auto* p = apvts.getParameter ("dampLowRatio")) p->setValueNotifyingHost (p->convertTo0to1 (ratio));
    }
    else if (draggingNode == 2)
    {
        if (auto* p = apvts.getParameter ("dampHighFreq"))  p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (1000.0f, 16000.0f, freq)));
        if (auto* p = apvts.getParameter ("dampHighRatio")) p->setValueNotifyingHost (p->convertTo0to1 (ratio));
    }
}

TimeResponseGraph::TimeResponseGraph (juce::AudioProcessorValueTreeState& vts) : apvts (vts) {}

void TimeResponseGraph::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.fillAll (RVerbColors::screenBg);
    g.setColour (juce::Colour (0xff3c5266));
    g.drawRect (b, 1.0f);

    float predelay = apvts.getRawParameterValue ("predelay")->load();
    float rt60     = apvts.getRawParameterValue ("time")->load();
    float size     = apvts.getRawParameterValue ("size")->load() / 100.0f;
    float erDb     = apvts.getRawParameterValue ("earlyRef")->load();
    float revDb    = apvts.getRawParameterValue ("revLevel")->load();

    float maxMs = 200.0f;
    auto msToX = [&] (float ms) { return b.getX() + (juce::jlimit (0.0f, maxMs, ms) / maxMs) * b.getWidth(); };

    float baseY = b.getBottom() - 15.0f;
    float topY  = b.getY() + 20.0f;
    float revHeight = juce::jlimit (0.05f, 1.0f, (revDb + 40.0f) / 40.0f) * (baseY - topY);

    float startX = msToX (predelay);
    float peakX  = msToX (predelay + 28.0f * (0.3f + 0.7f * size));
    float endY   = baseY - revHeight * std::exp (-0.2f / juce::jmax (0.15f, rt60));

    juce::Path env;
    env.startNewSubPath (startX, baseY);
    env.lineTo (peakX, baseY - revHeight);
    env.lineTo (b.getRight() - 1.0f, endY);
    env.lineTo (b.getRight() - 1.0f, baseY);
    env.closeSubPath();

    g.setColour (juce::Colour (0xcccf6a08));
    g.fillPath (env);
    g.setColour (juce::Colour (0xffff9922));
    g.strokePath (env, juce::PathStrokeType (1.5f));

    float erScale = juce::jlimit (0.0f, 1.0f, (erDb + 40.0f) / 40.0f);
    constexpr float erTimes[] = { 7.0f, 19.0f, 34.0f, 52.0f, 76.0f, 98.0f, 124.0f, 152.0f, 178.0f };
    g.setColour (juce::Colour (0xffffb833));
    for (int i = 0; i < 9; ++i)
    {
        float tx = msToX (predelay + erTimes[i] * (0.3f + 0.7f * size));
        float tickH = (16.0f - i * 1.1f) * erScale;
        g.drawLine (tx, baseY, tx, baseY - tickH, 1.8f);
    }

    g.setColour (RVerbColors::cyanText);
    g.setFont (juce::FontOptions (11.5f));
    g.drawText ("Time Response (ms)", b.reduced (6, 3), juce::Justification::topLeft, false);

    g.setColour (juce::Colours::lightgrey);
    g.setFont (juce::FontOptions (10.0f));
    const int marks[] = { 20, 40, 80, 100, 120, 140, 160, 180 };
    for (int m : marks)
        g.drawText (juce::String (m), static_cast<int> (msToX (static_cast<float> (m))) - 12, static_cast<int> (b.getBottom() - 13), 24, 12, juce::Justification::centred);
}

ReverbEqGraph::ReverbEqGraph (juce::AudioProcessorValueTreeState& vts) : apvts (vts) {}

void ReverbEqGraph::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.fillAll (RVerbColors::screenBg);
    g.setColour (juce::Colour (0xff3c5266));
    g.drawRect (b, 1.0f);

    g.setColour (RVerbColors::cyanText);
    g.setFont (juce::FontOptions (11.5f));
    g.drawText ("Reverb Eq (Hz)", b.reduced (6, 3), juce::Justification::topLeft, false);

    float lf = apvts.getRawParameterValue ("eqLowFreq")->load();
    float lg = apvts.getRawParameterValue ("eqLowGain")->load();
    float hf = apvts.getRawParameterValue ("eqHighFreq")->load();
    float hg = apvts.getRawParameterValue ("eqHighGain")->load();

    auto freqToX = [&] (float f) {
        float norm = (std::log10 (juce::jlimit (16.0f, 16000.0f, f)) - std::log10 (16.0f)) / (std::log10 (16000.0f) - std::log10 (16.0f));
        return b.getX() + norm * b.getWidth();
    };
    float midY = b.getY() + b.getHeight() * 0.42f;
    auto gainToY = [&] (float db) { return midY - (db / 24.0f) * (b.getHeight() * 0.38f); };

    g.setColour (juce::Colour (0x66aaccff));
    for (float x = b.getX() + 2; x < b.getRight() - 2; x += 4.0f)
        g.fillRect (x, midY, 2.0f, 1.0f);

    float x1 = freqToX (lf), y1 = gainToY (lg);
    float x2 = freqToX (hf), y2 = gainToY (hg);

    juce::Path curve;
    curve.startNewSubPath (b.getX(), y1);
    for (float x = b.getX(); x <= b.getRight(); x += 3.0f)
    {
        float tLow  = 1.0f / (1.0f + std::exp ((x - x1) * 0.08f));
        float tHigh = 1.0f / (1.0f + std::exp ((x2 - x) * 0.08f));
        float y = midY + (y1 - midY) * tLow + (y2 - midY) * tHigh;
        curve.lineTo (x, y);
    }

    g.setColour (juce::Colour (0xff4ca3dd));
    g.strokePath (curve, juce::PathStrokeType (1.8f));

    g.setColour (juce::Colour (0xffff8800));
    g.fillEllipse (x1 - 4.0f, y1 - 4.0f, 8.0f, 8.0f);
    g.setColour (juce::Colour (0xff00ffcc));
    g.fillEllipse (x2 - 4.0f, y2 - 4.0f, 8.0f, 8.0f);

    g.setColour (juce::Colours::lightgrey);
    g.setFont (juce::FontOptions (10.0f));
    const char* freqs[] = { "16", "62", "250", "1k", "4k", "16k" };
    float fVals[] = { 16.0f, 62.0f, 250.0f, 1000.0f, 4000.0f, 16000.0f };
    for (int i = 0; i < 6; ++i)
        g.drawText (freqs[i], static_cast<int> (freqToX (fVals[i])) - 12, static_cast<int> (b.getBottom() - 13), 24, 12, juce::Justification::centred);
}

void ReverbEqGraph::mouseDown (const juce::MouseEvent& e)
{
    draggingNode = (e.position.x < getWidth() * 0.5f) ? 1 : 2;
    mouseDrag (e);
}

void ReverbEqGraph::mouseDrag (const juce::MouseEvent& e)
{
    float normX = juce::jlimit (0.0f, 1.0f, e.position.x / static_cast<float> (getWidth()));
    float freq = std::pow (10.0f, std::log10 (16.0f) + normX * (std::log10 (16000.0f) - std::log10 (16.0f)));
    float midY = getHeight() * 0.42f;
    float gain = juce::jlimit (-24.0f, 12.0f, -(e.position.y - midY) / (getHeight() * 0.38f) * 24.0f);

    if (draggingNode == 1)
    {
        if (auto* p = apvts.getParameter ("eqLowFreq")) p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (16.0f, 1000.0f, freq)));
        if (auto* p = apvts.getParameter ("eqLowGain")) p->setValueNotifyingHost (p->convertTo0to1 (gain));
    }
    else if (draggingNode == 2)
    {
        if (auto* p = apvts.getParameter ("eqHighFreq")) p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (1000.0f, 16000.0f, freq)));
        if (auto* p = apvts.getParameter ("eqHighGain")) p->setValueNotifyingHost (p->convertTo0to1 (gain));
    }
}

RVerbCloneAudioProcessorEditor::RVerbCloneAudioProcessorEditor (RVerbCloneAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p),
      dampingGraph (p.apvts), timeGraph (p.apvts), eqGraph (p.apvts)
{
    setLookAndFeel (&rverbLaf);
    setSize (780, 410);

    auto setupBox = [&] (juce::Slider& s, const juce::String& id,
                         std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att,
                         const juce::String& prefix = "")
    {
        s.setSliderStyle (juce::Slider::LinearBarVertical);
        s.setSliderSnapsToMousePosition (false);
        s.setMouseDragSensitivity (160);
        if (prefix.isNotEmpty())
            s.setTextValueSuffix ("");
        addAndMakeVisible (s);
        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, id, s);
    };

    setupBox (dampLowFreqBox,  "dampLowFreq",  attDampLF);
    setupBox (dampLowRatioBox, "dampLowRatio", attDampLR);
    setupBox (dampHighFreqBox, "dampHighFreq", attDampHF);
    setupBox (dampHighRatioBox,"dampHighRatio",attDampHR);

    revTypeBox.addItemList ({ "Hall 1", "Hall 2", "Room 1", "Room 2", "Chamber", "Church", "Plate 1", "Plate 2", "Reverse", "Gated" }, 1);
    addAndMakeVisible (revTypeBox);
    attRevType = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "revType", revTypeBox);

    decorrBox.textFromValueFunction = [] (double v) { return "Var: " + juce::String (static_cast<int> (v)); };
    setupBox (decorrBox, "decorr", attDecorr);

    setupBox (eqLowFreqBox,  "eqLowFreq",  attEqLF);
    setupBox (eqLowGainBox,  "eqLowGain",  attEqLG);
    setupBox (eqHighFreqBox, "eqHighFreq", attEqHF);
    setupBox (eqHighGainBox, "eqHighGain", attEqHG);

    addAndMakeVisible (dampingGraph);
    addAndMakeVisible (timeGraph);
    addAndMakeVisible (eqGraph);

    decaySlider.setName ("Decay");
    setupSlider (predelaySlider,  "predelay",  attPredelay);
    setupSlider (timeSlider,      "time",      attTime);
    setupSlider (sizeSlider,      "size",      attSize);
    setupSlider (diffusionSlider, "diffusion", attDiff);
    setupSlider (decaySlider,     "decay",     attDecay);

    setupSlider (earlyRefSlider,  "earlyRef",  attEarly);
    setupSlider (revLevelSlider,  "revLevel",  attRevLvl);
    setupSlider (wetDrySlider,    "wetDry",    attWetDry);
    setupSlider (gainSlider,      "gain",      attGain);

    startTimerHz (30);
}

RVerbCloneAudioProcessorEditor::~RVerbCloneAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void RVerbCloneAudioProcessorEditor::setupSlider (juce::Slider& s, const juce::String& paramID,
                                                  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att)
{
    s.setSliderStyle (juce::Slider::LinearVertical);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (s);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, paramID, s);
}

void RVerbCloneAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    g.fillAll (RVerbColors::outerSilver);
    g.setColour (RVerbColors::outerDarkEdge);
    g.drawRect (b, 2.0f);

    auto topBar = b.removeFromTop (24.0f);
    g.setColour (RVerbColors::topToolbarBg);
    g.fillRect (topBar);
    g.setColour (juce::Colour (0xff15181c));
    g.fillRect (110.0f, 4.0f, 390.0f, 16.0f);
    g.setColour (juce::Colours::lightgrey);
    g.setFont (juce::FontOptions (11.5f));
    g.drawText ("Setup A", 110, 4, 390, 16, juce::Justification::centred);

    auto botBar = b.removeFromBottom (22.0f);
    g.setColour (juce::Colour (0xff9da3ab));
    g.fillRect (botBar);
    g.setColour (juce::Colour (0xff1c2026));
    g.fillRect (botBar.getRight() - 210.0f, botBar.getY() + 2.0f, 195.0f, 18.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (12.5f, juce::Font::boldItalic));
    g.drawText ("Renaissance Reverberator", static_cast<int> (botBar.getRight() - 205), static_cast<int> (botBar.getY() + 2), 185, 18, juce::Justification::centred);

    auto mainPanel = b.reduced (14.0f, 8.0f);
    g.setGradientFill (juce::ColourGradient (RVerbColors::panelBlueTop, 0, mainPanel.getY(),
                                             RVerbColors::panelBlueBot, 0, mainPanel.getBottom(), false));
    g.fillRect (mainPanel);

    g.setColour (juce::Colour (0xffd5dae0));
    g.drawRect (mainPanel, 2.0f);
    g.setColour (juce::Colour (0xff3a424c));
    g.drawRect (mainPanel.reduced (2.0f), 1.5f);

    g.setColour (juce::Colour (0x0cffffff));
    for (float y = mainPanel.getY() + 4.0f; y < mainPanel.getBottom() - 4.0f; y += 3.0f)
        g.fillRect (mainPanel.getX() + 4.0f, y, mainPanel.getWidth() - 8.0f, 1.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (11.0f));
    int topLabelY = static_cast<int> (mainPanel.getY() + 8);
    g.drawText ("Freq",  44,  topLabelY, 44, 14, juce::Justification::centred);
    g.drawText ("Ratio", 92,  topLabelY, 44, 14, juce::Justification::centred);
    g.drawText ("Freq",  140, topLabelY, 44, 14, juce::Justification::centred);
    g.drawText ("Ratio", 188, topLabelY, 44, 14, juce::Justification::centred);

    g.drawText ("Reverb type",   275, topLabelY, 130, 14, juce::Justification::centred);
    g.drawText ("Decorrelation", 435, topLabelY, 80,  14, juce::Justification::centred);

    g.drawText ("Freq", 542, topLabelY, 44, 14, juce::Justification::centred);
    g.drawText ("Gain", 590, topLabelY, 44, 14, juce::Justification::centred);
    g.drawText ("Freq", 638, topLabelY, 44, 14, juce::Justification::centred);
    g.drawText ("Gain", 686, topLabelY, 44, 14, juce::Justification::centred);

    juce::Rectangle<float> propsBox (38.0f, 212.0f, 395.0f, 134.0f);
    g.setColour (juce::Colour (0x44020a14));
    g.fillRect (propsBox);
    g.setColour (juce::Colour (0xff4e6880));
    g.drawRect (propsBox, 1.2f);

    int lblY = 217;
    g.setColour (juce::Colours::white);
    g.drawText ("Predelay",  44,  lblY, 72, 14, juce::Justification::centred);
    g.drawText ("Time",      122, lblY, 72, 14, juce::Justification::centred);
    g.drawText ("Size",      200, lblY, 72, 14, juce::Justification::centred);
    g.drawText ("Diffusion", 278, lblY, 72, 14, juce::Justification::centred);
    g.drawText ("Decay",     356, lblY, 72, 14, juce::Justification::centred);

    g.drawText ("Early ref.", 444, lblY, 64, 14, juce::Justification::centred);
    g.drawText ("Reverb",     506, lblY, 64, 14, juce::Justification::centred);
    g.drawText ("Wet/dry",    568, lblY, 64, 14, juce::Justification::centred);
    g.drawText ("Gain",       630, lblY, 64, 14, juce::Justification::centred);

    g.setColour (juce::Colour (0xff1a1d21));
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText ("Reverb properties", 38,  366, 395, 16, juce::Justification::centred);
    g.drawText ("Reverb levels",     444, 366, 250, 16, juce::Justification::centred);

    int meterX = 706;
    int meterTop = 230;
    int meterH = 104;
    clipLedBounds = { meterX + 5, 214, 14, 10 };

    g.setColour (audioProcessor.clipped.load() ? juce::Colours::red : juce::Colour (0xff550808));
    g.fillEllipse (clipLedBounds.toFloat());
    g.setColour (juce::Colours::black);
    g.drawEllipse (clipLedBounds.toFloat(), 1.0f);

    auto drawMeterBar = [&] (int x, float db)
    {
        g.setColour (juce::Colour (0xff01060c));
        g.fillRect (x, meterTop, 6, meterH);
        g.setColour (juce::Colour (0xff3c5266));
        g.drawRect (x, meterTop, 6, meterH, 1);

        float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        int fillH = static_cast<int> (norm * (meterH - 2));
        if (fillH > 0)
        {
            g.setColour (db > -3.0f ? juce::Colours::red : (db > -12.0f ? juce::Colours::yellow : juce::Colours::limegreen));
            g.fillRect (x + 1, meterTop + meterH - 1 - fillH, 4, fillH);
        }
    };

    drawMeterBar (meterX + 2,  displayPeakL);
    drawMeterBar (meterX + 14, displayPeakR);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (9.5f));
    g.drawText (juce::String (displayPeakL, 1), meterX - 16, 336, 32, 12, juce::Justification::right);
    g.drawText (juce::String (displayPeakR, 1), meterX + 16, 336, 32, 12, juce::Justification::left);
}

void RVerbCloneAudioProcessorEditor::resized()
{
    int boxY = 56;
    int boxH = 18;

    dampLowFreqBox .setBounds (44,  boxY, 44, boxH);
    dampLowRatioBox.setBounds (92,  boxY, 44, boxH);
    dampHighFreqBox.setBounds (140, boxY, 44, boxH);
    dampHighRatioBox.setBounds(188, boxY, 44, boxH);

    revTypeBox     .setBounds (275, boxY, 130, boxH);
    decorrBox      .setBounds (443, boxY, 64,  boxH);

    eqLowFreqBox   .setBounds (542, boxY, 44, boxH);
    eqLowGainBox   .setBounds (590, boxY, 44, boxH);
    eqHighFreqBox  .setBounds (638, boxY, 44, boxH);
    eqHighGainBox  .setBounds (686, boxY, 44, boxH);

    int graphY = 82;
    int graphH = 120;
    dampingGraph.setBounds (38,  graphY, 184, graphH);
    timeGraph   .setBounds (226, graphY, 314, graphH);
    eqGraph     .setBounds (544, graphY, 198, graphH);

    int faderY = 232;
    int faderH = 110;
    predelaySlider .setBounds (44,  faderY, 72, faderH);
    timeSlider     .setBounds (122, faderY, 72, faderH);
    sizeSlider     .setBounds (200, faderY, 72, faderH);
    diffusionSlider.setBounds (278, faderY, 72, faderH);
    decaySlider    .setBounds (356, faderY, 72, faderH);

    earlyRefSlider .setBounds (444, faderY, 64, faderH);
    revLevelSlider .setBounds (506, faderY, 64, faderH);
    wetDrySlider   .setBounds (568, faderY, 64, faderH);
    gainSlider     .setBounds (630, faderY, 64, faderH);
}

void RVerbCloneAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    if (clipLedBounds.expanded (4).contains (e.getPosition()))
        audioProcessor.clipped.store (false);
}

void RVerbCloneAudioProcessorEditor::timerCallback()
{
    float pL = audioProcessor.peakLevelL.load();
    float pR = audioProcessor.peakLevelR.load();
    displayPeakL = juce::jmax (pL, displayPeakL - 1.5f);
    displayPeakR = juce::jmax (pR, displayPeakR - 1.5f);

    dampingGraph.repaint();
    timeGraph.repaint();
    eqGraph.repaint();
    repaint();
}
