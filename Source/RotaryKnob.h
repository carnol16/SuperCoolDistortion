#pragma once

#include <JuceHeader.h>
#include "DistortionLookAndFeel.h"

//A rotary knob with a caption above and a value readout below, bound to one
//APVTS parameter. Colours/drawing come from DistortionLookAndFeel.
//  - drag up/down (or left/right) to change
//  - double-click to reset to the parameter's default
//  - click the readout to type a value (e.g. "1.5k" for cutoff, "-6" for output)
class RotaryKnob : public juce::Component{

    public:
        RotaryKnob (juce::AudioProcessorValueTreeState& apvts,
                    const juce::String& paramId,
                    const juce::String& captionText,
                    float captionSize = 13.0f)
            : attachment (apvts, paramId, slider){

            slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 20);
            slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,   //7 o'clock
                                        juce::MathConstants<float>::pi * 2.75f,   //5 o'clock
                                        true);
            slider.setMouseDragSensitivity (200);   //pixels for full range
            slider.setVelocityBasedMode (false);

            //double-click resets to the parameter's default value
            if (auto* param = apvts.getParameter (paramId))
                slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));

            addAndMakeVisible (slider);

            caption.setText (captionText.toUpperCase(), juce::dontSendNotification);
            caption.setFont (juce::FontOptions (captionSize, juce::Font::bold));
            caption.setJustificationType (juce::Justification::centred);
            caption.setColour (juce::Label::textColourId, Theme::textDim);
            caption.setInterceptsMouseClicks (false, false);
            addAndMakeVisible (caption);
        }

        void resized() override{
            auto bounds = getLocalBounds();
            caption.setBounds (bounds.removeFromTop ((int) (caption.getFont().getHeight() + 6.0f)));
            slider.setBounds (bounds);
        }

    private:
        //attachment must be declared AFTER slider so it's destroyed first
        juce::Slider slider;
        juce::Label caption;
        juce::AudioProcessorValueTreeState::SliderAttachment attachment;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RotaryKnob)
};
