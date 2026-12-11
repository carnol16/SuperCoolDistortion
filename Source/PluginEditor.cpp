#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace{
    constexpr int defaultWidth  = 760;
    constexpr int defaultHeight = 480;
    constexpr int outerPad      = 14;   //window edge => sections
    constexpr int gap           = 10;   //between sections
    constexpr int captionHeight = 24;   //section caption strip
}

AudioPluginFinalAudioProcessorEditor::AudioPluginFinalAudioProcessorEditor (AudioPluginFinalAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    //every child component inherits this unless it sets its own
    setLookAndFeel (&lookAndFeel);

    //Type selector
    //items must be added BEFORE the attachment is created; reading them from
    //the parameter keeps the menu in sync with createParameterLayout()
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p.getAPVTS().getParameter ("type")))
        typeBox.addItemList (choice->choices, 1);   //ComboBox IDs start at 1
    typeBox.setJustificationType (juce::Justification::centred);
    typeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        p.getAPVTS(), "type", typeBox);
    addAndMakeVisible (typeBox);

    //Auto gain toggle (sits in the OUTPUT section's caption strip)
    autoGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        p.getAPVTS(), "autogain", autoGainButton);
    autoGainButton.setTooltip ("Keeps the level steady as Drive goes up");
    addAndMakeVisible (autoGainButton);

    //Knobs + displays
    for (auto* c : std::initializer_list<juce::Component*> { &driveKnob, &cutoffKnob, &resonanceKnob,
                                                             &mixKnob, &outputKnob,
                                                             &transferCurve, &scope })
        addAndMakeVisible (c);

    //window
    //resizable, locked to the default aspect ratio so the layout never squashes
    setResizable (true, true);
    setResizeLimits (defaultWidth * 4 / 5, defaultHeight * 4 / 5,
                     defaultWidth * 8 / 5, defaultHeight * 8 / 5);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio ((double) defaultWidth / (double) defaultHeight);

    setSize (defaultWidth, defaultHeight);
}

AudioPluginFinalAudioProcessorEditor::~AudioPluginFinalAudioProcessorEditor()
{
    //must detach before lookAndFeel is destroyed
    setLookAndFeel (nullptr);
}


void AudioPluginFinalAudioProcessorEditor::drawSection (juce::Graphics& g, juce::Rectangle<int> area,
                                                        const juce::String& caption)
{
    const auto box = area.toFloat();
    g.setColour (Theme::panel);
    g.fillRoundedRectangle (box, 8.0f);
    g.setColour (Theme::panelEdge);
    g.drawRoundedRectangle (box.reduced (0.5f), 8.0f, 1.0f);

    if (caption.isNotEmpty()){
        g.setColour (Theme::textDim);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (caption, area.withHeight (captionHeight).reduced (12, 0),
                    juce::Justification::centredLeft);
    }
}

void AudioPluginFinalAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background);

    //header: accent dot + title
    auto title = headerArea;
    const auto dot = title.removeFromLeft (14).toFloat().withSizeKeepingCentre (9.0f, 9.0f);
    g.setColour (Theme::accent);
    g.fillEllipse (dot);

    title.removeFromLeft (6);
    g.setColour (Theme::text);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    //JucePlugin_Name comes from PRODUCT_NAME in CMakeLists.txt
    g.drawFittedText (juce::String (JucePlugin_Name).toUpperCase(), title,
                      juce::Justification::centredLeft, 1);

    //section boxes
    drawSection (g, shapeArea,  "SHAPE");
    drawSection (g, driveArea,  {});         //the Drive knob carries its own caption
    drawSection (g, filterArea, "FILTER");
    drawSection (g, scopeArea,  "SCOPE");
    drawSection (g, outputArea, "OUTPUT");
}

void AudioPluginFinalAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().reduced (outerPad);

    //header row: title (painted) + type selector
    headerArea = bounds.removeFromTop (40);
    typeBox.setBounds (headerArea.removeFromRight (220).withSizeKeepingCentre (220, 32));
    bounds.removeFromTop (gap);

    //bottom row: scope | output
    auto bottomRow = bounds.removeFromBottom (juce::roundToInt (bounds.getHeight() * 0.36f));
    bounds.removeFromBottom (gap);

    outputArea = bottomRow.removeFromRight (juce::roundToInt (bottomRow.getWidth() * 0.34f));
    bottomRow.removeFromRight (gap);
    scopeArea = bottomRow;

    //top row: shape | DRIVE | filter
    auto topRow = bounds;
    shapeArea = topRow.removeFromLeft (juce::roundToInt (topRow.getWidth() * 0.32f));
    topRow.removeFromLeft (gap);
    filterArea = topRow.removeFromRight (juce::roundToInt (topRow.getWidth() * 0.30f));
    topRow.removeFromRight (gap);
    driveArea = topRow;


    auto inside = [] (juce::Rectangle<int> area){
        return area.withTrimmedTop (captionHeight).reduced (8, 4);
    };

    transferCurve.setBounds (inside (shapeArea));
    driveKnob.setBounds (driveArea.reduced (16, 12));

    auto filter = inside (filterArea);
    cutoffKnob.setBounds (filter.removeFromTop (filter.getHeight() / 2));
    resonanceKnob.setBounds (filter);

    scope.setBounds (inside (scopeArea));

    //auto gain toggle: right-hand end of the OUTPUT caption strip
    autoGainButton.setBounds (outputArea.withHeight (captionHeight + 4)
                                        .removeFromRight (110).reduced (4, 2));

    auto output = inside (outputArea);
    mixKnob.setBounds (output.removeFromLeft (output.getWidth() / 2));
    outputKnob.setBounds (output);
}
