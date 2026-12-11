/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "distortion.h"

//==============================================================================
AudioPluginFinalAudioProcessor::AudioPluginFinalAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                      #endif
                       ),
       apvts (*this, nullptr, "Parameters", createParameterLayout())
#endif
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AudioPluginFinalAudioProcessor::createParameterLayout(){
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    //Drive: 1.0x to 50.0x multiplier, skewed so 10x sits at the middle of the knob
    juce::NormalisableRange<float> driveRange (1.0f, 50.0f, 0.01f);
    driveRange.setSkewForCentre (10.0f);
    //(the string functions below only change how values are DISPLAYED/typed in
    // the GUI and DAW - the stored values, ranges and IDs are unchanged)
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID {"drive", 1}, "Drive", driveRange, 1.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + "x"; })));

    //Mix: 0.0 - 1.0, shown as 0 - 100 %
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID {"mix", 1}, "Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
            .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.0f; })));

    //Output Gain: 0.0 to 2.0 (1.0 unity gain), shown in dB
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID {"output", 1}, "Output",
        juce::NormalisableRange<float> (0.0f, 2.0f, 0.01f), 1.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) {
                if (v <= 0.0001f) return juce::String ("-inf dB");
                return juce::String (juce::Decibels::gainToDecibels (v), 1) + " dB"; })
            .withValueFromStringFunction ([] (const juce::String& s) {
                return juce::Decibels::decibelsToGain (s.getFloatValue()); })));
    
    //Distortion Type selection
    //Order must match Distortion::Type
    juce::StringArray types {"Hard Clip", "Soft Clip", "Saturation", "Asymmetric", "Wavefold",
                             "Wrap", "Triangle Fold", "Quad Soft"};
    params.push_back (std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID {"type", 1}, "Type", types, 1)); //Default = Soft Clip

    //Filter Cutoff: 20 Hz - 20 kHz, skewed so 1 kHz sits at the middle of the knob
    //Default fully open (no filtering)
    juce::NormalisableRange<float> cutoffRange (20.0f, 20000.0f, 1.0f);
    cutoffRange.setSkewForCentre (1000.0f);
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID {"cutoff", 1}, "Filter Cutoff", cutoffRange, 20000.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) {
                if (v < 1000.0f) return juce::String (juce::roundToInt (v)) + " Hz";
                return juce::String (v / 1000.0f, 2) + " kHz"; })
            .withValueFromStringFunction ([] (const juce::String& s) {
                //accept "800", "800 Hz", "1.5k", "1.5 kHz"
                const float n = s.getFloatValue();
                return s.containsIgnoreCase ("k") ? n * 1000.0f : n; })));

    //Filter Resonance (Q): 0.1 - 10, skewed so 1.5 sits at the middle
    //0.707 = flat (no peak), higher = sharper peak at the cutoff
    juce::NormalisableRange<float> qRange (0.1f, 10.0f, 0.01f);
    qRange.setSkewForCentre (1.5f);
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID {"resonance", 1}, "Filter Q", qRange,
        juce::MathConstants<float>::sqrt2 * 0.5f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2); })));

    //Auto Gain: keeps the wet level roughly constant as Drive goes up
    params.push_back (std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID {"autogain", 1}, "Auto Gain", true));

    return {params.begin(), params.end()};
}

AudioPluginFinalAudioProcessor::~AudioPluginFinalAudioProcessor()
{
}

const juce::String AudioPluginFinalAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AudioPluginFinalAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginFinalAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginFinalAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AudioPluginFinalAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int AudioPluginFinalAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int AudioPluginFinalAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AudioPluginFinalAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String AudioPluginFinalAudioProcessor::getProgramName (int index)
{
    return {};
}

void AudioPluginFinalAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

void AudioPluginFinalAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    // initialisation that you need..

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32> (getTotalNumOutputChannels());

    distortion.prepare (spec);
    distortion.reset();

    //tell the DAW how late our output is (oversampling filters) so it can
    //shift this track back into time with everything else
    setLatencySamples (distortion.getLatencyInSamples());

    outputFifo.clear();
}

void AudioPluginFinalAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AudioPluginFinalAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void AudioPluginFinalAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // In case we have more outputs than inputs, this code clears any output
    // channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    // This is here to avoid people getting screaming feedback
    // when they first compile a plugin, but obviously you don't need to keep
    // this code if your algorithm always overwrites all the output channels.
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    //fetch values
    auto drive = apvts.getRawParameterValue ("drive")->load();
    auto mix   = apvts.getRawParameterValue ("mix")->load();
    auto out   = apvts.getRawParameterValue ("output")->load();
    auto type  = static_cast<int> (apvts.getRawParameterValue ("type")->load());
    auto cutoff    = apvts.getRawParameterValue ("cutoff")->load();
    auto resonance = apvts.getRawParameterValue ("resonance")->load();

    //update param
    distortion.setDrive (drive);
    distortion.setMix (mix);
    distortion.setOutputGain (out);
    distortion.setType (static_cast<Distortion::Type> (type));
    distortion.setFilterCutoff (cutoff);
    distortion.setFilterResonance (resonance);
    distortion.setAutoGain (apvts.getRawParameterValue ("autogain")->load() > 0.5f);

    //Process audio buffer through distortion class
    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    distortion.process (context);

    //send the processed left channel to the GUI visualizer (lock-free)
    if (buffer.getNumChannels() > 0)
        outputFifo.push (buffer.getReadPointer (0), buffer.getNumSamples());
}

bool AudioPluginFinalAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* AudioPluginFinalAudioProcessor::createEditor()
{
    return new AudioPluginFinalAudioProcessorEditor (*this);
}

void AudioPluginFinalAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AudioPluginFinalAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginFinalAudioProcessor();
}
