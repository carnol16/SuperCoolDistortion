#pragma once

#include <JuceHeader.h>


//Colour palette
namespace Theme{
    inline const juce::Colour background   {0xff131519};   //window
    inline const juce::Colour panel        {0xff1c1f26};   //section boxes
    inline const juce::Colour panelEdge    {0xff2a2e37};   //section outlines
    inline const juce::Colour track        {0xff2f343e};   //unfilled knob arc
    inline const juce::Colour knobTop      {0xff3a3f4a};   //knob body gradient
    inline const juce::Colour knobBottom   {0xff23272f};
    inline const juce::Colour accent       {0xffff7a3d};   //value arcs, curve, waveform
    inline const juce::Colour text         {0xffe8e9ec};
    inline const juce::Colour textDim      {0xff8b919c};   //captions
}

//Custom drawing for knobs, combo boxes and popup menus.
//The editor installs this with setLookAndFeel(), and every child component
//inherits it automatically.
class DistortionLookAndFeel : public juce::LookAndFeel_V4{

    public:
        DistortionLookAndFeel(){
            setColour (juce::ResizableWindow::backgroundColourId, Theme::background);

            setColour (juce::Slider::textBoxTextColourId, Theme::text);
            setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
            setColour (juce::Slider::textBoxHighlightColourId, Theme::accent.withAlpha (0.3f));

            setColour (juce::Label::textColourId, Theme::text);
            setColour (juce::Label::textWhenEditingColourId, Theme::text);
            setColour (juce::TextEditor::backgroundColourId, Theme::panel);
            setColour (juce::TextEditor::outlineColourId, Theme::accent);
            setColour (juce::TextEditor::focusedOutlineColourId, Theme::accent);

            setColour (juce::ComboBox::backgroundColourId, Theme::panel);
            setColour (juce::ComboBox::outlineColourId, Theme::panelEdge);
            setColour (juce::ComboBox::focusedOutlineColourId, Theme::accent);
            setColour (juce::ComboBox::textColourId, Theme::text);
            setColour (juce::ComboBox::arrowColourId, Theme::accent);

            setColour (juce::PopupMenu::backgroundColourId, Theme::panel);
            setColour (juce::PopupMenu::textColourId, Theme::text);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::accent.withAlpha (0.25f));
            setColour (juce::PopupMenu::highlightedTextColourId, Theme::text);

            setColour (juce::ToggleButton::textColourId, Theme::textDim);
            setColour (juce::ToggleButton::tickColourId, Theme::accent);
            setColour (juce::ToggleButton::tickDisabledColourId, Theme::track);
        }

        //Toggle buttons: small pill switch + caption
        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                               bool highlighted, bool /*down*/) override{
            auto bounds = button.getLocalBounds().toFloat();
            const bool on = button.getToggleState();

            //pill on the left
            const float pillH = juce::jmin (14.0f, bounds.getHeight() - 4.0f);
            const float pillW = pillH * 1.8f;
            auto pill = bounds.removeFromLeft (pillW + 4.0f).withSizeKeepingCentre (pillW, pillH);

            g.setColour (on ? Theme::accent : Theme::track);
            g.fillRoundedRectangle (pill, pillH * 0.5f);

            const float thumbD = pillH - 4.0f;
            const float thumbX = on ? pill.getRight() - thumbD - 2.0f : pill.getX() + 2.0f;
            g.setColour (Theme::text);
            g.fillEllipse (thumbX, pill.getY() + 2.0f, thumbD, thumbD);

            //caption on the right
            g.setColour (on || highlighted ? Theme::text : Theme::textDim);
            g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            g.drawText (button.getButtonText(), bounds.withTrimmedLeft (4.0f),
                        juce::Justification::centredLeft);
        }

        //Knobs
        //Layers, back to front: grey track arc -> orange value arc ->
        //shaded knob body -> pointer line
        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float startAngle, float endAngle,
                               juce::Slider& slider) override{
            auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
            const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
            bounds = bounds.withSizeKeepingCentre (size, size);

            const auto centre = bounds.getCentre();
            const float radius = size * 0.5f;
            const float arcThickness = juce::jmax (3.0f, radius * 0.11f);
            const float arcRadius = radius - arcThickness * 0.5f;
            const float angle = startAngle + sliderPos * (endAngle - startAngle);
            const bool hovered = slider.isMouseOverOrDragging();

            //track (full range)
            juce::Path trackArc;
            trackArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                    startAngle, endAngle, true);
            g.setColour (Theme::track);
            g.strokePath (trackArc, juce::PathStrokeType (arcThickness,
                          juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            //value (start => current)
            if (sliderPos > 0.0f){
                juce::Path valueArc;
                valueArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                        startAngle, angle, true);
                const auto colour = slider.isEnabled() ? Theme::accent : Theme::textDim;
                g.setColour (hovered ? colour.brighter (0.15f) : colour);
                g.strokePath (valueArc, juce::PathStrokeType (arcThickness,
                              juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }

            //knob body: top-to-bottom gradient reads as a lit, raised surface
            const float bodyRadius = arcRadius - arcThickness * 1.4f;
            const auto body = juce::Rectangle<float> (bodyRadius * 2.0f, bodyRadius * 2.0f).withCentre (centre);

            g.setGradientFill (juce::ColourGradient (Theme::knobTop, centre.x, body.getY(),
                                                     Theme::knobBottom, centre.x, body.getBottom(), false));
            g.fillEllipse (body);

            g.setColour (juce::Colours::white.withAlpha (hovered ? 0.12f : 0.06f));
            g.drawEllipse (body.reduced (0.5f), 1.0f);

            //pointer: a rounded line from near the edge toward the centre
            const float pointerWidth = juce::jmax (2.0f, bodyRadius * 0.08f);
            const float pointerLength = bodyRadius * 0.5f;
            juce::Path pointer;
            pointer.addRoundedRectangle (-pointerWidth * 0.5f, -bodyRadius + bodyRadius * 0.15f,
                                         pointerWidth, pointerLength, pointerWidth * 0.5f);
            g.setColour (Theme::text);
            g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
        }

        // Fonts
        juce::Font getComboBoxFont (juce::ComboBox&) override{
            return juce::FontOptions (15.0f, juce::Font::bold);
        }

        juce::Font getPopupMenuFont() override{
            return juce::FontOptions (15.0f);
        }
};
