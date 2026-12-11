#pragma once

#include <JuceHeader.h>

class Distortion{

    public:
        enum class Type{
            HardClip,
            SoftClip,
            Saturation,
            Asymmetric,
            Wavefold,
            Wrap,           //sawtooth wraparound (A5 "Funky1")
            TriangleFold,   //linear foldback (A5 "Funky2")
            QuadSoft        //quadratic soft clip (A5 "Softest")
        };

        Distortion();
        ~Distortion() = default;

        //DSP lifecycle
        void prepare(const juce::dsp::ProcessSpec& spec);
        void reset();
        void process(const juce::dsp::ProcessContextReplacing<float>& context);

        //param setters
        void setType (Type newType);
        void setDrive (float newDrive);
        void setMix (float newMix);
        void setOutputGain (float newOutputGain);
        void setFilterCutoff (float newCutoffHz);
        void setFilterResonance (float newQ);
        void setAutoGain (bool shouldBeEnabled);

        //total delay this processor adds (from oversampling filters), in samples
        //at the host's sample rate - the processor reports this to the DAW
        int getLatencyInSamples() const;

        //the waveshaper curve itself: pure maths, no state, so the GUI can
        //call it too (the transfer-curve display draws exactly what we hear)
        static float shape (Type type, float sample, float drive);

        //gain that brings the wet signal back to the level of a reference
        //sine at -12 dBFS, for the given curve and drive (RMS matched)
        static float computeAutoGain (Type type, float drive);

    private:
        //oversampling factor = 2^order  (1 = 2x, 2 = 4x, 3 = 8x)
        static constexpr size_t oversamplingOrder = 2;   //4x
        //waveshaper transfer function
        float clip (float sample, float currentDrive);

        //does the actual per-sample work; process() splits the host's block
        //into chunks that fit inside dryBuffer and calls this for each one
        void processChunk (juce::dsp::AudioBlock<float>& block);

        //Default mode
        Type currentType {Type::SoftClip};

        //paramsmoothers
        juce::SmoothedValue<float> driveSmoothed;        //ticks at the OVERSAMPLED rate
        juce::SmoothedValue<float> mixSmoothed;          //ticks at the base rate
        juce::SmoothedValue<float> outputGainSmoothed;   //ticks at the base rate

        //scratch buffer for dry/wet blending
        juce::AudioBuffer<float> dryBuffer;
        double sampleRate {44100.0};

        //up/down-samples around the waveshaper to prevent aliasing
        std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;

        //delays the dry signal by the oversampler's latency so dry and wet
        //line up when mixed (otherwise Mix < 100% comb-filters)
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay;
        int latencySamples {0};

        //--- DC blocker (wet path) ---
        //one-pole high-pass: y[n] = x[n] - x[n-1] + R * y[n-1]
        //removes the DC offset asymmetric waveshaping adds (e.g. Asymmetric mode)
        static constexpr float dcCutoffHz = 10.0f;
        float dcCoeff {0.995f};          //R - recalculated from sample rate in prepare()
        std::vector<float> dcPrevIn;     //x[n-1] per channel
        std::vector<float> dcPrevOut;    //y[n-1] per channel

        //--- Resonant low-pass (wet path, after the distortion) ---
        //TPT state-variable filter: stays stable and click-free even when
        //cutoff/Q change every sample, so it's safe to sweep and automate
        juce::dsp::StateVariableTPTFilter<float> toneFilter;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> cutoffSmoothed;  //Hz: multiplicative = even sweep across octaves
        juce::SmoothedValue<float> resonanceSmoothed;
        float maxCutoffHz {20000.0f};    //kept safely below Nyquist in prepare()

        //--- Auto gain (wet path, before the mix) ---
        //recalculated only when type/drive/enabled change, then smoothed
        bool autoGainEnabled {true};
        juce::SmoothedValue<float> autoGainSmoothed;
        Type lastAutoGainType {Type::SoftClip};
        float lastAutoGainDrive {-1.0f};      //-1 forces the first calculation
        bool lastAutoGainEnabled {true};
};
