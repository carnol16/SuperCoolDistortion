/*
    Lock-free ring buffer: the audio thread pushes samples in,
    the UI thread pulls them out for drawing.
*/

#pragma once

#include <JuceHeader.h>

class AudioFIFO{

    public:
        explicit AudioFIFO (int capacity) : fifo (capacity){
            buffer.resize ((size_t) capacity, 0.0f);
        }

        //Pushes samples into the ring buffer (audio thread)
        //If the buffer is full, the samples that don't fit are dropped
        void push (const float* samples, int numSamples){
            int start1, size1, start2, size2;
            fifo.prepareToWrite (numSamples, start1, size1, start2, size2);

            if (size1 > 0)
                juce::FloatVectorOperations::copy (buffer.data() + start1, samples, size1);

            if (size2 > 0)
                juce::FloatVectorOperations::copy (buffer.data() + start2, samples + size1, size2);

            fifo.finishedWrite (size1 + size2);
        }

        //Pulls samples out of the ring buffer (UI thread)
        //Returns how many samples were actually read
        int pull (float* destBuffer, int numSamplesRequested){
            int start1, size1, start2, size2;
            fifo.prepareToRead (numSamplesRequested, start1, size1, start2, size2);

            if (size1 > 0)
                juce::FloatVectorOperations::copy (destBuffer, buffer.data() + start1, size1);

            if (size2 > 0)
                juce::FloatVectorOperations::copy (destBuffer + size1, buffer.data() + start2, size2);

            const int totalRead = size1 + size2;
            fifo.finishedRead (totalRead);
            return totalRead;
        }

        int getNumAvailableForReading() const { return fifo.getNumReady(); }

        void clear(){
            fifo.reset();
            std::fill (buffer.begin(), buffer.end(), 0.0f);
        }

    private:
        juce::AbstractFifo fifo;
        std::vector<float> buffer;
};
