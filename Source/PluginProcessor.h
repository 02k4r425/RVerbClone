#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <array>

class RVerbCloneAudioProcessor : public juce::AudioProcessor
{
public:
    RVerbCloneAudioProcessor();
    ~RVerbCloneAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float> peakLevelL { -100.0f };
    std::atomic<float> peakLevelR { -100.0f };
    std::atomic<bool> clipped { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> preDelayL { 48000 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> preDelayR { 48000 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> erDelayL { 48000 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> erDelayR { 48000 };

    static constexpr int numLines = 8;
    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>, numLines> fdnDelays;
    std::array<float, numLines> fdnState {};
    std::array<float, numLines> dampLowState {};
    std::array<float, numLines> dampHighState {};

    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>, 4> diffL {
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>(8192),
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>(8192),
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>(8192),
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>(8192)
    };
    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>, 4> diffR {
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>(8192),
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>(8192),
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>(8192),
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>(8192)
    };

    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> lowShelfEQ;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> highShelfEQ;

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RVerbCloneAudioProcessor)
};
