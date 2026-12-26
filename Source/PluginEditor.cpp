#include "PluginEditor.h"

DistanceAudioProcessorEditor::DistanceAudioProcessorEditor (DistanceAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p),
      attachment (p.apvts, "distance", distanceSlider)
{
    distanceSlider.setNumDecimalPlacesToDisplay (2);

    // 0 вверху, -1 и +1 сходятся внизу: полный круг,
    // старт на 6 часах (-1), через 12 часов (0) — к 6 часам снова (+1)
    distanceSlider.setRotaryParameters (juce::MathConstants<float>::pi,
                                        juce::MathConstants<float>::pi * 3.0f,
                                        true);

    // Белая тема
    distanceSlider.setColour (juce::Slider::backgroundColourId,          juce::Colour (0xfff2f2f2));
    distanceSlider.setColour (juce::Slider::trackColourId,               juce::Colour (0xffdddddd));
    distanceSlider.setColour (juce::Slider::rotarySliderFillColourId,    juce::Colour (0xff2f6fed));
    distanceSlider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xffdddddd));
    distanceSlider.setColour (juce::Slider::thumbColourId,               juce::Colour (0xff222222));
    distanceSlider.setColour (juce::Slider::textBoxTextColourId,         juce::Colour (0xff222222));
    distanceSlider.setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colour (0xfffafafa));
    distanceSlider.setColour (juce::Slider::textBoxOutlineColourId,      juce::Colour (0xffcfcfcf));
    distanceSlider.setColour (juce::Slider::textBoxHighlightColourId,    juce::Colour (0xff2f6fed));

    addAndMakeVisible (distanceSlider);
    setSize (300, 320);
}

void DistanceAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::white);

    g.setColour (juce::Colour (0xff222222));
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("PROXIMITY", getLocalBounds().removeFromTop (40),
                juce::Justification::centred);

    g.setColour (juce::Colour (0xff8a8a8a));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("-1 — отъехал   |   0 — как записано   |   +1 — вплотную",
                getLocalBounds().removeFromBottom (24),
                juce::Justification::centred);
}

void DistanceAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16).withTrimmedTop (40).withTrimmedBottom (24);
    distanceSlider.setBounds (area);
}
