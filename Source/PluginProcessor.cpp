#include "PluginProcessor.h"
#include "PluginEditor.h"

DistanceAudioProcessor::DistanceAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
DistanceAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // -1 = отдалились, 0 = как записано, +1 = вплотную.
    // Мёртвая зона вокруг нуля: пока нормализованное значение
    // в пределах 0.03 от центра, оно защёлкивается в 0.
      juce::NormalisableRange<float> range (-1.0f, 1.0f,
        [] (float start, float end, float norm) { return juce::jmap (norm, start, end); },
        [] (float start, float end, float dist) { return (dist - start) / (end - start); },
        [] (float start, float end, float norm) { return std::abs (norm - 0.5f) < 0.03f ? 0.5f : norm; });

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "distance", 1 },
        "Distance",
        range,
        0.0f));
    return layout;
}

void DistanceAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock,
                                  (juce::uint32) getTotalNumInputChannels() };

    for (auto& c : chains)
    {
        c.low.prepare (spec);
        c.peak.prepare (spec);
        c.high.prepare (spec);
        c.air.prepare (spec);
    }

    distance.reset (sampleRate, 0.05); // сглаживание 50 мс
    updateCoefficients (0.0f);
}

void DistanceAudioProcessor::updateCoefficients (float dist)
{
    const float sr = (float) currentSampleRate;

    const float closeness = juce::jlimit (0.0f, 1.0f,  dist);   // 0..1, «вплотную»
    const float farness   = juce::jlimit (0.0f, 1.0f, -dist);   // 0..1, «отъехал»

    // Приросты в дБ: вправо — эффект близости, влево — отдаление
    const float lowGainDb  =   8.0f * closeness - 4.0f * farness;
    const float midGainDb  =  -2.5f * closeness + 2.5f * farness;
    const float highGainDb =  10.0f * closeness - 3.0f * farness;
    const float airGainDb  =   6.0f * closeness - 2.0f * farness;

    auto lowCo  = juce::dsp::IIR::Coefficients<float>::makeLowShelf   (sr,   150.0f, 0.707f, juce::Decibels::decibelsToGain (lowGainDb));
    auto peakCo = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr,  2200.0f, 0.900f, juce::Decibels::decibelsToGain (midGainDb));
    auto highCo = juce::dsp::IIR::Coefficients<float>::makeHighShelf  (sr,  6000.0f, 0.707f, juce::Decibels::decibelsToGain (highGainDb));
    auto airCo  = juce::dsp::IIR::Coefficients<float>::makeHighShelf  (sr, 10000.0f, 0.707f, juce::Decibels::decibelsToGain (airGainDb));

    for (auto& c : chains)
    {
        *c.low.coefficients  = *lowCo;
        *c.peak.coefficients = *peakCo;
        *c.high.coefficients = *highCo;
        *c.air.coefficients  = *airCo;
    }
}

void DistanceAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = juce::jlimit (0, (int) chains.size(), buffer.getNumChannels());
    if (numSamples == 0 || numChannels == 0)
        return;

    distance.setTargetValue (apvts.getRawParameterValue ("distance")->load());
    updateCoefficients (distance.getNextValue());

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* ptr = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            float sample = chains[ch].low.processSample (ptr[i]);
            sample = chains[ch].peak.processSample (sample);
            sample = chains[ch].high.processSample (sample);
            sample = chains[ch].air.processSample (sample);

            // Громкость: ±6 дБ, симметрично
            const float d = distance.getNextValue();
            const float directG = juce::Decibels::decibelsToGain (6.0f * d);

            ptr[i] = sample * directG;
        }
    }
}

juce::AudioProcessorEditor* DistanceAudioProcessor::createEditor()
{
    return new DistanceAudioProcessorEditor (*this);
}

void DistanceAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DistanceAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DistanceAudioProcessor();
}
