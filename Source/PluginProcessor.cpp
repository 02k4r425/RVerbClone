#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

RVerbCloneAudioProcessor::RVerbCloneAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

RVerbCloneAudioProcessor::~RVerbCloneAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout RVerbCloneAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("dampLowFreq",  "Damp Low Freq",  juce::NormalisableRange<float> (16.0f, 1600.0f, 1.0f, 0.35f), 492.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("dampLowRatio", "Damp Low Ratio", juce::NormalisableRange<float> (0.10f, 2.00f, 0.01f), 1.00f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("dampHighFreq", "Damp High Freq", juce::NormalisableRange<float> (1000.0f, 16000.0f, 1.0f, 0.35f), 2008.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("dampHighRatio","Damp High Ratio",juce::NormalisableRange<float> (0.10f, 2.00f, 0.01f), 0.60f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> ("revType", "Reverb Type",
        juce::StringArray { "Hall 1", "Hall 2", "Room 1", "Room 2", "Chamber", "Church", "Plate 1", "Plate 2", "Reverse", "Gated" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterInt> ("decorr", "Decorrelation", 0, 12, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("eqLowFreq",  "EQ Low Freq",  juce::NormalisableRange<float> (16.0f, 1000.0f, 1.0f, 0.35f), 156.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("eqLowGain",  "EQ Low Gain",  juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("eqHighFreq", "EQ High Freq", juce::NormalisableRange<float> (1000.0f, 16000.0f, 1.0f, 0.35f), 5723.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("eqHighGain", "EQ High Gain", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), -10.7f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("predelay",  "Predelay",  juce::NormalisableRange<float> (0.0f, 160.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("time",      "Time",      juce::NormalisableRange<float> (0.10f, 20.0f, 0.01f, 0.35f), 2.40f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("size",      "Size",      juce::NormalisableRange<float> (1.0f, 100.0f, 0.1f), 100.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("diffusion", "Diffusion", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("decay",     "Decay",     juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("earlyRef", "Early Ref", juce::NormalisableRange<float> (-40.0f, 0.0f, 0.1f), -2.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("revLevel", "Reverb",    juce::NormalisableRange<float> (-40.0f, 0.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("wetDry",   "Wet/Dry",   juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("gain",      "Gain",      juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    return { params.begin(), params.end() };
}

void RVerbCloneAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (samplesPerBlock), 2 };
    preDelayL.prepare (spec);
    preDelayR.prepare (spec);
    erDelayL.prepare (spec);
    erDelayR.prepare (spec);

    for (auto& d : fdnDelays)
    {
        d.setMaximumDelayInSamples (static_cast<int> (sampleRate * 0.5));
        d.prepare (spec);
        d.reset();
    }
    for (int i = 0; i < 4; ++i)
    {
        diffL[i].prepare (spec); diffL[i].reset();
        diffR[i].prepare (spec); diffR[i].reset();
    }

    fdnState.fill (0.0f);
    dampLowState.fill (0.0f);
    dampHighState.fill (0.0f);

    lowShelfEQ.prepare (spec);
    highShelfEQ.prepare (spec);
}

void RVerbCloneAudioProcessor::releaseResources() {}

bool RVerbCloneAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void RVerbCloneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();

    float predelayMs   = apvts.getRawParameterValue ("predelay")->load();
    float rt60         = apvts.getRawParameterValue ("time")->load();
    float sizePct      = apvts.getRawParameterValue ("size")->load() / 100.0f;
    float diffPct      = apvts.getRawParameterValue ("diffusion")->load() / 100.0f;
    float decayShape   = apvts.getRawParameterValue ("decay")->load();
    int   revType      = static_cast<int> (apvts.getRawParameterValue ("revType")->load());
    int   decorrVar    = static_cast<int> (apvts.getRawParameterValue ("decorr")->load());

    float dampLowFreq  = apvts.getRawParameterValue ("dampLowFreq")->load();
    float dampLowRatio = apvts.getRawParameterValue ("dampLowRatio")->load();
    float dampHighFreq = apvts.getRawParameterValue ("dampHighFreq")->load();
    float dampHighRatio= apvts.getRawParameterValue ("dampHighRatio")->load();

    float eqLowFreq    = apvts.getRawParameterValue ("eqLowFreq")->load();
    float eqLowGain    = apvts.getRawParameterValue ("eqLowGain")->load();
    float eqHighFreq   = apvts.getRawParameterValue ("eqHighFreq")->load();
    float eqHighGain   = apvts.getRawParameterValue ("eqHighGain")->load();

    float erGainDb     = apvts.getRawParameterValue ("earlyRef")->load();
    float revGainDb    = apvts.getRawParameterValue ("revLevel")->load();
    float wetMix       = apvts.getRawParameterValue ("wetDry")->load() / 100.0f;
    float outGainDb    = apvts.getRawParameterValue ("gain")->load();

    float erGain  = (erGainDb <= -39.9f) ? 0.0f : juce::Decibels::decibelsToGain (erGainDb);
    float revGain = (revGainDb <= -39.9f) ? 0.0f : juce::Decibels::decibelsToGain (revGainDb);
    float outGain = juce::Decibels::decibelsToGain (outGainDb);

    *lowShelfEQ.state  = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (currentSampleRate, eqLowFreq, 0.707f, juce::Decibels::decibelsToGain (eqLowGain));
    *highShelfEQ.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (currentSampleRate, eqHighFreq, 0.707f, juce::Decibels::decibelsToGain (eqHighGain));

    constexpr std::array<float, 10> typeSizeMult { 1.0f, 1.15f, 0.55f, 0.65f, 0.75f, 1.45f, 0.80f, 0.90f, 1.10f, 0.70f };
    float effectiveSize = juce::jlimit (0.05f, 1.6f, (0.25f + 0.75f * sizePct) * typeSizeMult[revType]);

    constexpr std::array<float, numLines> baseMs { 29.7f, 37.1f, 41.3f, 47.9f, 53.3f, 61.7f, 67.3f, 73.9f };
    std::array<float, numLines> lineSamples;
    std::array<float, numLines> lineGains;

    float shapedRt60 = rt60 * (1.0f + 0.35f * decayShape);

    for (int i = 0; i < numLines; ++i)
    {
        float decorrOffset = (i % 2 == 0 ? 1.0f : -1.0f) * (decorrVar * 0.45f);
        float ms = juce::jmax (5.0f, baseMs[i] * effectiveSize + decorrOffset);
        lineSamples[i] = ms * 0.001f * static_cast<float> (currentSampleRate);
        float delaySec = ms * 0.001f;
        lineGains[i] = std::pow (10.0f, (-3.0f * delaySec) / juce::jmax (0.08f, shapedRt60));
    }

    float lowCoeff  = std::exp (-2.0f * juce::MathConstants<float>::pi * dampLowFreq / static_cast<float> (currentSampleRate));
    float highCoeff = std::exp (-2.0f * juce::MathConstants<float>::pi * dampHighFreq / static_cast<float> (currentSampleRate));

    constexpr std::array<float, 8> erTapsL { 7.0f, 19.0f, 34.0f, 52.0f, 76.0f, 98.0f, 124.0f, 152.0f };
    constexpr std::array<float, 8> erTapsR { 11.0f, 24.0f, 41.0f, 63.0f, 84.0f, 108.0f, 136.0f, 168.0f };
    constexpr std::array<float, 8> erTapGains { 0.85f, -0.72f, 0.64f, -0.55f, 0.48f, -0.40f, 0.33f, -0.26f };

    constexpr std::array<float, 4> diffMsL { 4.7f, 6.3f, 8.9f, 11.3f };
    constexpr std::array<float, 4> diffMsR { 5.1f, 6.8f, 9.4f, 11.9f };
    float diffCoeff = 0.15f + 0.55f * diffPct;

    float preDelaySamples = predelayMs * 0.001f * static_cast<float> (currentSampleRate);

    juce::AudioBuffer<float> wetBuffer (2, numSamples);
    auto* inL = buffer.getReadPointer (0);
    auto* inR = buffer.getReadPointer (1);
    auto* wL  = wetBuffer.getWritePointer (0);
    auto* wR  = wetBuffer.getWritePointer (1);

    for (int n = 0; n < numSamples; ++n)
    {
        preDelayL.pushSample (0, inL[n]);
        preDelayR.pushSample (0, inR[n]);

        float pdL = preDelaySamples > 1.0f ? preDelayL.popSample (0, preDelaySamples, true) : inL[n];
        float pdR = preDelaySamples > 1.0f ? preDelayR.popSample (0, preDelaySamples, true) : inR[n];

        erDelayL.pushSample (0, pdL);
        erDelayR.pushSample (0, pdR);
        float erSumL = 0.0f, erSumR = 0.0f;
        for (int t = 0; t < 8; ++t)
        {
            float dSampL = erTapsL[t] * effectiveSize * 0.001f * static_cast<float> (currentSampleRate);
            float dSampR = erTapsR[t] * effectiveSize * 0.001f * static_cast<float> (currentSampleRate);
            erSumL += erDelayL.popSample (0, juce::jmax (1.0f, dSampL), false) * erTapGains[t];
            erSumR += erDelayR.popSample (0, juce::jmax (1.0f, dSampR), false) * erTapGains[t];
        }
        erSumL *= 0.35f;
        erSumR *= 0.35f;

        float dInL = pdL, dInR = pdR;
        for (int a = 0; a < 4; ++a)
        {
            float delL = diffMsL[a] * 0.001f * static_cast<float> (currentSampleRate);
            float bufL = diffL[a].popSample (0, delL, true);
            float vL = dInL + diffCoeff * bufL;
            diffL[a].pushSample (0, vL);
            dInL = bufL - diffCoeff * vL;

            float delR = diffMsR[a] * 0.001f * static_cast<float> (currentSampleRate);
            float bufR = diffR[a].popSample (0, delR, true);
            float vR = dInR + diffCoeff * bufR;
            diffR[a].pushSample (0, vR);
            dInR = bufR - diffCoeff * vR;
        }

        std::array<float, numLines> readVals;
        for (int i = 0; i < numLines; ++i)
            readVals[i] = fdnDelays[i].popSample (0, lineSamples[i], true);

        float sumAll = 0.0f;
        for (int i = 0; i < numLines; ++i)
            sumAll += readVals[i];
        float householder = sumAll * (2.0f / static_cast<float> (numLines));

        float tailL = 0.0f, tailR = 0.0f;
        for (int i = 0; i < numLines; ++i)
        {
            float mixed = readVals[i] - householder;

            dampLowState[i]  = (1.0f - lowCoeff)  * mixed + lowCoeff  * dampLowState[i];
            dampHighState[i] = (1.0f - highCoeff) * mixed + highCoeff * dampHighState[i];

            float lowBand  = dampLowState[i];
            float highBand = mixed - dampHighState[i];
            float midBand  = mixed - lowBand - highBand;

            float lowFactor  = std::pow (dampLowRatio,  0.35f);
            float highFactor = std::pow (dampHighRatio, 0.35f);

            float damped = midBand + lowBand * lowFactor + highBand * highFactor;
            float inject = (i % 2 == 0) ? dInL : dInR;
            float nextIn = inject * 0.35f + damped * lineGains[i];

            fdnDelays[i].pushSample (0, nextIn);

            if (i % 2 == 0) tailL += readVals[i];
            else            tailR += readVals[i];
        }

        wL[n] = erSumL * erGain + (tailL * 0.35f) * revGain;
        wR[n] = erSumR * erGain + (tailR * 0.35f) * revGain;
    }

    juce::dsp::AudioBlock<float> wetBlock (wetBuffer);
    juce::dsp::ProcessContextReplacing<float> wetCtx (wetBlock);
    lowShelfEQ.process (wetCtx);
    highShelfEQ.process (wetCtx);

    float maxL = 0.0f, maxR = 0.0f;
    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getWritePointer (1);

    for (int n = 0; n < numSamples; ++n)
    {
        float dryL = inL[n];
        float dryR = inR[n];
        outL[n] = ((1.0f - wetMix) * dryL + wetMix * wL[n]) * outGain;
        outR[n] = ((1.0f - wetMix) * dryR + wetMix * wR[n]) * outGain;

        maxL = juce::jmax (maxL, std::abs (outL[n]));
        maxR = juce::jmax (maxR, std::abs (outR[n]));
    }

    float dbL = juce::Decibels::gainToDecibels (maxL, -100.0f);
    float dbR = juce::Decibels::gainToDecibels (maxR, -100.0f);
    peakLevelL.store (dbL);
    peakLevelR.store (dbR);
    if (maxL >= 1.0f || maxR >= 1.0f)
        clipped.store (true);
}

void RVerbCloneAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void RVerbCloneAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* RVerbCloneAudioProcessor::createEditor()
{
    return new RVerbCloneAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RVerbCloneAudioProcessor();
}
