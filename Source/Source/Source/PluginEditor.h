#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class RVerbLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RVerbLookAndFeel();

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider& slider) override;
};

class DampingGraph : public juce::Component
{
public:
    DampingGraph (juce::AudioProcessorValueTreeState& vts);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;

private:
    juce::AudioProcessorValueTreeState& apvts;
    int draggingNode = 0;
};

class TimeResponseGraph : public juce::Component
{
public:
    TimeResponseGraph (juce::AudioProcessorValueTreeState& vts);
    void paint (juce::Graphics& g) override;

private:
    juce::AudioProcessorValueTreeState& apvts;
};

class ReverbEqGraph : public juce::Component
{
public:
    ReverbEqGraph (juce::AudioProcessorValueTreeState& vts);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;

private:
    juce::AudioProcessorValueTreeState& apvts;
    int draggingNode = 0;
};

class RVerbCloneAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    RVerbCloneAudioProcessorEditor (RVerbCloneAudioProcessor&);
    ~RVerbCloneAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    void timerCallback() override;
    void setupSlider (juce::Slider& s, const juce::String& paramID,
                      std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att);

    RVerbCloneAudioProcessor& audioProcessor;
    RVerbLookAndFeel rverbLaf;

    juce::Slider dampLowFreqBox, dampLowRatioBox, dampHighFreqBox, dampHighRatioBox;
    juce::ComboBox revTypeBox;
    juce::Slider decorrBox;
    juce::Slider eqLowFreqBox, eqLowGainBox, eqHighFreqBox, eqHighGainBox;

    DampingGraph dampingGraph;
    TimeResponseGraph timeGraph;
    ReverbEqGraph eqGraph;

    juce::Slider predelaySlider, timeSlider, sizeSlider, diffusionSlider, decaySlider;
    juce::Slider earlyRefSlider, revLevelSlider, wetDrySlider, gainSlider;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attDampLF, attDampLR, attDampHF, attDampHR;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attRevType;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attDecorr;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attEqLF, attEqLG, attEqHF, attEqHG;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attPredelay, attTime, attSize, attDiff, attDecay;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attEarly, attRevLvl, attWetDry, attGain;

    float displayPeakL = -100.0f;
    float displayPeakR = -100.0f;
    juce::Rectangle<int> clipLedBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RVerbCloneAudioProcessorEditor)
};
