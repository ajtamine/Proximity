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
        [] (float norm) { return norm * 2.0f - 1.0f; },
        [] (float d)    { return (d + 1.0f) / 2.0f; },
        [] (float norm) { return std::abs (norm - 0.5f) < 0.03f ? 0.5f : norm; });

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

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 1 };
    
    for (auto& c : chains)
    {
        *c.low.coefficients  = *lowCo;
        *c.peak.coefficients = *peakCo;
        *c.high.coefficients = *highCo;
        *c.air.coefficients  = *airCo;
    }

    distance.reset (sampleRate, 0.05); // сглаживание 50 мс
    updateCoefficients (distance.getCurrentValue());
}

void DistanceAudioProcessor::updateCoefficients (float d)
{
    const double sr = currentSampleRate;
    const float ad = std::abs (d); // 0..1 — насколько сдвинулись от нейтрали

    // Симметричные кривые: знак d — направление, |d| — сила эффекта.
    const float lowGainDb  =  8.0f * d;   // ±8 дБ на 150 Гц (proximity effect)
    const float midGainDb  = -2.5f * d;   // ∓2,5 дБ на 2,2 кГц
    const float highGainDb = 10.0f * d;   // ±10 дБ на 6 кГц

    auto lowCo  = juce::dsp::IIR::Coefficients<float>::makeLowShelf  (sr,  150.0, 0.8f, juce::Decibels::decibelsToGain (lowGainDb));
    auto peakCo = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, 2200.0, 0.9f, juce::Decibels::decibelsToGain (midGainDb));
    auto highCo = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, 6000.0, 0.8f, juce::Decibels::decibelsToGain (highGainDb));

    // Поглощение воздуха: срез lowpass опускается по квадратичной кривой,
    // в обе стороны от нейтрали (симметрично).
    const float airCutoffHz = 20000.0f - 12000.0f * ad * ad;
    auto airCo = juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, (double) airCutoffHz, 0.7f);

    for (auto& c : chains)
    {
        c.low.setCoefficients  (lowCo);
        c.peak.setCoefficients (peakCo);
        c.high.setCoefficients (highCo);
        c.air.setCoefficients  (airCo);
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
            const float d = distance.getNextValue();

            float sample = chains[ch].low.processSample (ptr[i]);
            sample = chains[ch].peak.processSample (sample);
            sample = chains[ch].high.processSample (sample);
            sample = chains[ch].air.processSample (sample);

            // Громкость: ±6 дБ, симметрично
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
