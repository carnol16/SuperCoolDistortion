#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "DistortionLookAndFeel.h"
#include "RotaryKnob.h"
#include "TransferCurve.h"
#include "MyVisualizer.h"

class AudioPluginFinalAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    AudioPluginFinalAudioProcessorEditor (AudioPluginFinalAudioProcessor&);
    ~AudioPluginFinalAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    AudioPluginFinalAudioProcessor& audioProcessor;

    //declared FIRST so it is destroyed LAST - components must never outlive
    //the LookAndFeel they draw with
    DistortionLookAndFeel lookAndFeel;

    //controls
    juce::ComboBox typeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeAttachment;

    RotaryKnob driveKnob     {audioProcessor.getAPVTS(), "drive",     "Drive", 18.0f};
    RotaryKnob cutoffKnob    {audioProcessor.getAPVTS(), "cutoff",    "Cutoff"};
    RotaryKnob resonanceKnob {audioProcessor.getAPVTS(), "resonance", "Resonance"};
    RotaryKnob mixKnob       {audioProcessor.getAPVTS(), "mix",       "Mix"};
    RotaryKnob outputKnob    {audioProcessor.getAPVTS(), "output",    "Output"};

    juce::ToggleButton autoGainButton {"AUTO GAIN"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoGainAttachment;

    //displays
    TransferCurve transferCurve {audioProcessor.getAPVTS()};
    MyVisualizer scope {audioProcessor.getOutputFIFO()};

    //section boxes (set in resized(), drawn in paint())
    juce::Rectangle<int> headerArea, shapeArea, driveArea, filterArea, scopeArea, outputArea;

    void drawSection (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& caption);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginFinalAudioProcessorEditor)
};
