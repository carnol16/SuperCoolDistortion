#include "distortion.h"
#include <cmath>

Distortion::Distortion(){
  driveSmoothed.setCurrentAndTargetValue (1.0f);
  mixSmoothed.setCurrentAndTargetValue (1.0f);
  outputGainSmoothed.setCurrentAndTargetValue (1.0f);
  cutoffSmoothed.setCurrentAndTargetValue (20000.0f);
  resonanceSmoothed.setCurrentAndTargetValue (juce::MathConstants<float>::sqrt2 * 0.5f);   //0.707 = no peak
  autoGainSmoothed.setCurrentAndTargetValue (1.0f);

  toneFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
}

void Distortion::prepare(const juce::dsp::ProcessSpec& spec){
  sampleRate = spec.sampleRate;

  //Oversampler 
  //FIR equiripple = linear phase: every frequency is delayed by the same
  //amount, so the wet signal lines up cleanly with the delayed dry signal.
  //(IIR would be lower latency but smears phase, which colours the Mix knob.)
  //useIntegerLatency = true rounds the latency to a whole number of samples
  //so the dry delay and the DAW's compensation can match it exactly.
  oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
      spec.numChannels,
      oversamplingOrder,
      juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
      true,    //max quality
      true);   //integer latency
  oversampler->initProcessing (spec.maximumBlockSize);

  latencySamples = (int) std::round (oversampler->getLatencyInSamples());

  //Dry delay (matches oversampler latency)
  dryDelay.prepare (spec);
  dryDelay.setMaximumDelayInSamples (std::max (1, latencySamples));
  dryDelay.setDelay ((float) latencySamples);

  // Smoothers
  //smoothing ramp to avoid zipper noise when adjusting params
  //drive is read once per OVERSAMPLED sample, so its ramp must use that rate
  constexpr double rampTimeSec = 0.02;
  const double oversampledRate = sampleRate * (double) oversampler->getOversamplingFactor();
  driveSmoothed.reset (oversampledRate, rampTimeSec);
  mixSmoothed.reset (sampleRate, rampTimeSec);
  outputGainSmoothed.reset (sampleRate, rampTimeSec);

  //preallocate dry buffer for dry/wet blending
  dryBuffer.setSize ((int) spec.numChannels, (int) spec.maximumBlockSize);

  //DC blocker
  //R = e^(-2*pi*fc/fs) puts the -3 dB point at dcCutoffHz regardless of
  //sample rate (a fixed R like 0.995 would move the cutoff when fs changes)
  dcCoeff = (float) std::exp (-juce::MathConstants<double>::twoPi * dcCutoffHz / sampleRate);
  dcPrevIn.assign (spec.numChannels, 0.0f);
  dcPrevOut.assign (spec.numChannels, 0.0f);

  //Resonant low-pass
  maxCutoffHz = (float) (sampleRate * 0.45);
  toneFilter.prepare (spec);
  cutoffSmoothed.reset (sampleRate, rampTimeSec);
  resonanceSmoothed.reset (sampleRate, rampTimeSec);

  //Auto gain
  //a slightly longer ramp than the knobs so level changes feel natural
  autoGainSmoothed.reset (sampleRate, 0.05);
  lastAutoGainDrive = -1.0f;   //recalculate on the next block
  cutoffSmoothed.setCurrentAndTargetValue (juce::jmin (cutoffSmoothed.getTargetValue(), maxCutoffHz));
}

void Distortion::reset(){
  driveSmoothed.setCurrentAndTargetValue (driveSmoothed.getTargetValue());
  mixSmoothed.setCurrentAndTargetValue (mixSmoothed.getTargetValue());
  outputGainSmoothed.setCurrentAndTargetValue (outputGainSmoothed.getTargetValue());

  dryBuffer.clear();

  if (oversampler != nullptr)
    oversampler->reset();
  dryDelay.reset();

  std::fill (dcPrevIn.begin(), dcPrevIn.end(), 0.0f);
  std::fill (dcPrevOut.begin(), dcPrevOut.end(), 0.0f);

  cutoffSmoothed.setCurrentAndTargetValue (cutoffSmoothed.getTargetValue());
  resonanceSmoothed.setCurrentAndTargetValue (resonanceSmoothed.getTargetValue());
  toneFilter.reset();

  autoGainSmoothed.setCurrentAndTargetValue (autoGainSmoothed.getTargetValue());
}

int Distortion::getLatencyInSamples() const{
  return latencySamples;
}

void Distortion::setType (Type newType){
  currentType = newType;
}

void Distortion::setDrive (float newDrive){
  driveSmoothed.setTargetValue (std::max (0.1f, newDrive));
}

void Distortion::setMix(float newMix){
  mixSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, newMix));
}

void Distortion::setOutputGain (float newOutputGain){
  outputGainSmoothed.setTargetValue (std::max (0.0f, newOutputGain));
}

void Distortion::setFilterCutoff (float newCutoffHz){
  //must stay > 0 (multiplicative smoothing) and < Nyquist (TPT filter)
  cutoffSmoothed.setTargetValue (juce::jlimit (20.0f, maxCutoffHz, newCutoffHz));
}

void Distortion::setFilterResonance (float newQ){
  //TPT filter requires resonance > 0
  resonanceSmoothed.setTargetValue (std::max (0.1f, newQ));
}

void Distortion::setAutoGain (bool shouldBeEnabled){
  autoGainEnabled = shouldBeEnabled;
}

float Distortion::computeAutoGain (Type type, float drive){
  //Run one cycle of a -12 dBFS sine through the curve and compare loudness
  //(RMS) in vs out. The mean is removed from the output first, because the
  //DC blocker strips any offset before we'd hear it (matters for Asymmetric).
  //64 points is plenty for a level estimate and costs ~64 shape() calls,
  //only when Type/Drive actually change.
  constexpr int numPoints = 64;
  constexpr float referenceAmp = 0.25f;   //-12 dBFS peak: a typical mix-level signal

  float sumIn = 0.0f, sumOut = 0.0f, sumOutSq = 0.0f;
  for (int i = 0; i < numPoints; ++i){
    const float phase = juce::MathConstants<float>::twoPi * (float) i / (float) numPoints;
    const float in = referenceAmp * std::sin (phase);
    const float out = shape (type, in, drive);
    sumIn += in * in;
    sumOut += out;
    sumOutSq += out * out;
  }

  const float rmsIn = std::sqrt (sumIn / numPoints);
  const float meanOut = sumOut / numPoints;
  const float varOut = sumOutSq / numPoints - meanOut * meanOut;
  const float rmsOut = std::sqrt (std::max (varOut, 1.0e-9f));

  //limits: never boost more than +12 dB or cut more than -30 dB
  return juce::jlimit (0.0316f, 4.0f, rmsIn / rmsOut);
}

float Distortion::clip (float sample, float currentDrive){
  return shape (currentType, sample, currentDrive);
}

float Distortion::shape (Type type, float sample, float drive){
  const float driven = sample * drive;

  switch (type){
    case Type::HardClip:
      return juce::jlimit (-1.0f, 1.0f, driven);

    case Type::SoftClip:
      return std::tanh (driven);
    
    case Type::Saturation:
      if (driven > 1.5f) return 1.0f;
      if (driven < -1.5f) return -1.0f;
      return driven - (std::pow (driven, 3.0f) / 6.75f);

    case Type::Asymmetric:
      return (driven >= 0.0f) ? std::tanh (driven) : std::tanh (driven * 0.6f);
    
    case Type::Wavefold:
      return std::sin (driven * juce::MathConstants<float>::halfPi);

    case Type::Wrap: {
      //anything past +/-1 wraps around to the other side (period 2)
      //fmod keeps the sign of its input, so shift negatives into [0, 2) first
      float t = std::fmod (driven + 1.0f, 2.0f);
      if (t < 0.0f) t += 2.0f;
      return t - 1.0f;
    }

    case Type::TriangleFold: {
      //anything past +/-1 reflects back like a mirror (triangle wave, period 4)
      float t = std::fmod (driven + 1.0f, 4.0f);
      if (t < 0.0f) t += 4.0f;
      return 1.0f - std::abs (t - 2.0f);
    }

    case Type::QuadSoft:
      //2x - x|x| inside [-1, 1], flat at +/-1 outside (smooth, no kink at the edge)
      if (std::abs (driven) <= 1.0f)
        return 2.0f * driven - driven * std::abs (driven);
      return (driven > 0.0f) ? 1.0f : -1.0f;

    default:
      return driven;
  }
}

void Distortion::process (const juce::dsp::ProcessContextReplacing<float>& context){
  if (context.isBypassed)
    return;

  auto& outputBlock = context.getOutputBlock();

  //Auto gain: recalculate the target only when something that affects it
  //changed (once per host block at most). Uses the drive TARGET, so the gain
  //ramp heads to where the drive is going rather than lagging behind it.
  const float driveTarget = driveSmoothed.getTargetValue();
  if (currentType != lastAutoGainType || driveTarget != lastAutoGainDrive
      || autoGainEnabled != lastAutoGainEnabled){
    lastAutoGainType = currentType;
    lastAutoGainDrive = driveTarget;
    lastAutoGainEnabled = autoGainEnabled;
    autoGainSmoothed.setTargetValue (autoGainEnabled ? computeAutoGain (currentType, driveTarget) : 1.0f);
  }

  //Guard: dryBuffer was sized in prepare() for maximumBlockSize samples and
  //spec.numChannels channels. Some hosts occasionally break that promise.
  //Instead of resizing (which allocates memory on the audio thread), we:
  //  - process the block in chunks no longer than dryBuffer, and
  //  - only process the channels dryBuffer has room for.
  const size_t maxChunk = (size_t) dryBuffer.getNumSamples();
  const size_t numChannels = std::min (outputBlock.getNumChannels(),
                                       (size_t) dryBuffer.getNumChannels());

  //prepare() hasn't been called yet - nothing safe to do
  if (maxChunk == 0 || numChannels == 0)
    return;

  //Debug-only heads-up: extra channels pass through unprocessed
  jassert (outputBlock.getNumChannels() <= (size_t) dryBuffer.getNumChannels());

  auto activeChannels = outputBlock.getSubsetChannelBlock (0, numChannels);
  const size_t totalSamples = activeChannels.getNumSamples();

  for (size_t start = 0; start < totalSamples; start += maxChunk){
    const size_t chunkSize = std::min (maxChunk, totalSamples - start);
    auto chunk = activeChannels.getSubBlock (start, chunkSize);
    processChunk (chunk);
  }
}

//Processes a block that is guaranteed to fit inside dryBuffer
void Distortion::processChunk (juce::dsp::AudioBlock<float>& outputBlock){
  const size_t numChannels = outputBlock.getNumChannels();
  const size_t numSamples = outputBlock.getNumSamples();

  //DRY PATH (base rate)
  //copy the clean input, then delay it by the oversampler's latency so it
  //stays time-aligned with the wet signal
  for (size_t ch = 0; ch < numChannels; ++ch){
    const float* in = outputBlock.getChannelPointer (ch);
    float* dry = dryBuffer.getWritePointer ((int) ch);

    for (size_t i = 0; i < numSamples; ++i){
      dryDelay.pushSample ((int) ch, in[i]);
      dry[i] = dryDelay.popSample ((int) ch);
    }
  }

  //UPSAMPLE (base rate -> N x rate)
  auto upBlock = oversampler->processSamplesUp (outputBlock);
  const size_t numUpSamples = upBlock.getNumSamples();

  //DRIVE + WAVESHAPE (oversampled rate)
  //this is the only nonlinear stage, so it's the only one that needs the
  //extra headroom above the original Nyquist frequency
  for (size_t i = 0; i < numUpSamples; ++i){
    const float drive = driveSmoothed.getNextValue();

    for (size_t ch = 0; ch < numChannels; ++ch){
      float* up = upBlock.getChannelPointer (ch);
      up[i] = clip (up[i], drive);
    }
  }

  //DOWNSAMPLE (N x rate -> base rate)
  //the built-in anti-aliasing filter removes harmonics above the original
  //Nyquist BEFORE decimating, so they can't fold back as aliasing
  oversampler->processSamplesDown (outputBlock);

  //DC BLOCKER (base rate, wet only)
  //asymmetric curves push the waveform off-centre; this one-pole high-pass
  //pulls it back to zero. Runs on every type so switching types never
  //causes a jump. At 10 Hz it's inaudible on normal material.
  for (size_t ch = 0; ch < numChannels; ++ch){
    float* wet = outputBlock.getChannelPointer (ch);
    float x1 = dcPrevIn[ch];
    float y1 = dcPrevOut[ch];

    for (size_t i = 0; i < numSamples; ++i){
      const float x = wet[i];
      const float y = x - x1 + dcCoeff * y1;
      x1 = x;
      y1 = y;
      wet[i] = y;
    }

    dcPrevIn[ch] = x1;
    dcPrevOut[ch] = y1;
  }

  //RESONANT LOW-PASS (base rate, wet only)
  //tames the fizz the distortion adds; Q > 0.707 adds a peak at the cutoff.
  //Placed after the distortion (and on wet only) so it shapes the distorted
  //tone without touching the clean signal blended in by Mix.
  //Cutoff/Q are updated once per sample (shared by all channels).
  for (size_t i = 0; i < numSamples; ++i){
    toneFilter.setCutoffFrequency (cutoffSmoothed.getNextValue());
    toneFilter.setResonance (resonanceSmoothed.getNextValue());

    for (size_t ch = 0; ch < numChannels; ++ch){
      float* wet = outputBlock.getChannelPointer (ch);
      wet[i] = toneFilter.processSample ((int) ch, wet[i]);
    }
  }

  //AUTO GAIN + MIX + OUTPUT GAIN (base rate)
  //auto gain only touches the wet signal: the dry signal is already at the
  //input level, so at Mix 50% both halves arrive at roughly the same loudness
  for (size_t i = 0; i < numSamples; ++i){
    const float autoGain = autoGainSmoothed.getNextValue();
    const float mix = mixSmoothed.getNextValue();
    const float out = outputGainSmoothed.getNextValue();

    for (size_t ch = 0; ch < numChannels; ++ch){
      float* channelData = outputBlock.getChannelPointer (ch);
      const float wetSample = channelData[i] * autoGain;
      const float drySample = dryBuffer.getSample ((int) ch, (int) i);

      channelData[i] = ((1.0f - mix) * drySample + mix * wetSample) * out;
    }
  }
}
