

#pragma once

#include <JuceHeader.h>
#include "distortion.h"
#include "AudioFIFO.h"

class AudioPluginFinalAudioProcessor  : public juce::AudioProcessor
{
public:
    AudioPluginFinalAudioProcessor();
    ~AudioPluginFinalAudioProcessor() override;

    //gives gui editor access to the parameters
    juce::AudioProcessorValueTreeState& getAPVTS(){
      return apvts;
    }

    //gives the gui's waveform visualizer access to the processed output
    AudioFIFO& getOutputFIFO(){
      return outputFifo;
    }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

private:

    //DSP Object
    Distortion distortion;

    //parameter tree state which handles DAW automation and presets
    juce::AudioProcessorValueTreeState apvts;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    //ring buffer of output samples (left channel) for the visualizer
    AudioFIFO outputFifo {16384};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginFinalAudioProcessor)

};
