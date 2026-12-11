#pragma once

#include <JuceHeader.h>
#include "distortion.h"
#include "DistortionLookAndFeel.h"


//Draws the current waveshaper curve: input level (x axis, -1..1) against
//output level (y axis, -1..1), using the SAME Distortion::shape() the audio
//uses. The dim diagonal is the clean (undistorted) reference.
//Polls Drive/Type at 30 fps and only repaints when one of them changes.
class TransferCurve : public juce::Component, private juce::Timer{

    public:
        explicit TransferCurve (juce::AudioProcessorValueTreeState& apvts)
            : driveParam (apvts.getRawParameterValue ("drive")),
              typeParam (apvts.getRawParameterValue ("type")){
            jassert (driveParam != nullptr && typeParam != nullptr);
            startTimerHz (30);
        }

        ~TransferCurve() override{
            stopTimer();
        }

        void paint (juce::Graphics& g) override{
            const auto area = getLocalBounds().toFloat().reduced (8.0f);
            const float size = juce::jmin (area.getWidth(), area.getHeight());
            const auto plot = area.withSizeKeepingCentre (size, size);

            //map -1..1 onto the square plot (y flipped: +1 at the top)
            auto toX = [&] (float v) { return juce::jmap (v, -1.0f, 1.0f, plot.getX(), plot.getRight()); };
            auto toY = [&] (float v) { return juce::jmap (v, -1.0f, 1.0f, plot.getBottom(), plot.getY()); };

            //grid: axes + quarter lines
            g.setColour (Theme::panelEdge);
            for (float v : { -0.5f, 0.5f }){
                g.drawLine (toX (v), plot.getY(), toX (v), plot.getBottom(), 0.5f);
                g.drawLine (plot.getX(), toY (v), plot.getRight(), toY (v), 0.5f);
            }
            g.setColour (Theme::track);
            g.drawLine (toX (0.0f), plot.getY(), toX (0.0f), plot.getBottom(), 1.0f);
            g.drawLine (plot.getX(), toY (0.0f), plot.getRight(), toY (0.0f), 1.0f);

            //clean reference (output = input)
            g.setColour (Theme::textDim.withAlpha (0.35f));
            g.drawLine (toX (-1.0f), toY (-1.0f), toX (1.0f), toY (1.0f), 1.0f);

            //the curve - enough points to resolve Wrap/Fold at max drive
            constexpr int numPoints = 600;
            juce::Path curve;
            for (int i = 0; i <= numPoints; ++i){
                const float in = -1.0f + 2.0f * (float) i / (float) numPoints;
                const float out = juce::jlimit (-1.0f, 1.0f, Distortion::shape (currentType, in, currentDrive));
                if (i == 0) curve.startNewSubPath (toX (in), toY (out));
                else        curve.lineTo (toX (in), toY (out));
            }

            //soft glow underneath, then the crisp line on top
            g.setColour (Theme::accent.withAlpha (0.18f));
            g.strokePath (curve, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
            g.setColour (Theme::accent);
            g.strokePath (curve, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }

    private:
        void timerCallback() override{
            const float drive = driveParam->load();
            const auto type = static_cast<Distortion::Type> ((int) typeParam->load());

            if (drive != currentDrive || type != currentType){
                currentDrive = drive;
                currentType = type;
                repaint();
            }
        }

        std::atomic<float>* driveParam;
        std::atomic<float>* typeParam;
        float currentDrive {-1.0f};                       //forces the first repaint
        Distortion::Type currentType {Distortion::Type::SoftClip};

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransferCurve)
};
