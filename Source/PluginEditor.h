#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class DistanceAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit DistanceAudioProcessorEditor (DistanceAudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    DistanceAudioProcessor& processorRef;

    juce::Slider distanceSlider { juce::Slider::RotaryHorizontalVerticalDrag,
                                  juce::Slider::TextBoxBelow };
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DistanceAudioProcessorEditor)
};
