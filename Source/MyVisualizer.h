

#pragma once

#include <JuceHeader.h>
#include "AudioFIFO.h"
#include "DistortionLookAndFeel.h"

class MyVisualizer : public juce::Component, private juce::Timer{

    public:
        explicit MyVisualizer (AudioFIFO& fifo) : audioFifo_ (fifo){
            uiBuffer_.resize (1024, 0.0f);   //samples drawn per frame
            startTimerHz (60);
        }

        ~MyVisualizer() override{
            stopTimer();
        }

        void paint (juce::Graphics& g) override{
            auto bounds = getLocalBounds().toFloat();

            const float width = bounds.getWidth();
            const float midY = bounds.getHeight() / 2.0f;

            //centre line
            g.setColour (Theme::track);
            g.drawHorizontalLine ((int) midY, 0.0f, width);

            juce::Path wave;
            const auto n = uiBuffer_.size();
            for (size_t i = 0; i < n; ++i){
                const float x = juce::jmap ((float) i, 0.0f, (float) (n - 1), 0.0f, width);
                const float y = midY - juce::jlimit (-1.0f, 1.0f, uiBuffer_[i]) * midY * 0.9f;
                if (i == 0) wave.startNewSubPath (x, y);
                else        wave.lineTo (x, y);
            }

            g.setColour (Theme::accent.withAlpha (0.85f));
            g.strokePath (wave, juce::PathStrokeType (1.5f));
        }

    private:
        void timerCallback() override{
            //only redraw once a full frame of new samples has arrived
            if (audioFifo_.getNumAvailableForReading() >= (int) uiBuffer_.size()){
                audioFifo_.pull (uiBuffer_.data(), (int) uiBuffer_.size());
                repaint();
            }
        }

        AudioFIFO& audioFifo_;
        std::vector<float> uiBuffer_;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MyVisualizer)
};
