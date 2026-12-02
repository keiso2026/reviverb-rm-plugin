#include "PluginProcessor.h"
#include "PluginEditor.h"

// Layout (window 680x380, padding 16 -> inner 648x348, y 16..364):
//   title            y 16..46   (30)
//   gap 6
//   selector row     y 52..80   (28): Program label 64 + combo 170,
//                        gap 12, Preset label 56 + combo 190,
//                        ON toggle 76 on the right (rest is slack)
//   gap 10
//   row A            y 90..240  (150): Decay column 200 wide on the left
//                        (its text box is the LED-style numeric seconds
//                        display), gap 12, then Mix / Output / Width,
//                        3 x 145 wide (each: label 20 + slider 130)
//   gap 6
//   row B            y 246..344 (98): Pre-Delay / High Decay / Low Decay /
//                        Diffusion / Low Cut / High Cut, 6 x 108 wide
//                        (6*108 = 648 exactly; each: label 18 + slider 80)
//   version label    y 364..378, right-aligned, in the bottom strip below
//                        the content area (ends 344), so it can never
//                        overlap a knob.
RetroVerbRmAudioProcessorEditor::RetroVerbRmAudioProcessorEditor (RetroVerbRmAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();

    titleLabel.setText ("Retro Verb RM", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);

    programLabel.setText ("Program", juce::dontSendNotification);
    programLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    programLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (programLabel);
    for (const auto& name : { "Ambience", "Room", "Hall", "Plate", "NonLin", "Reverse" })
        programBox.addItem (name, programBox.getNumItems() + 1);
    addAndMakeVisible (programBox);
    programAttachment = std::make_unique<ComboBoxAttachment> (apvts, RetroVerbRmAudioProcessor::programParameterID, programBox);

    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);
    presetBox.addItem ("Init", 1);
    presetBox.addItem ("80s Drum NonLin", 2);
    presetBox.addItem ("Ambience Foley", 3);
    presetBox.addItem ("Reverse Swell", 4);
    presetBox.addItem ("Big Hall 84", 5);
    addAndMakeVisible (presetBox);
    presetAttachment = std::make_unique<ComboBoxAttachment> (apvts, RetroVerbRmAudioProcessor::presetParameterID, presetBox);

    powerToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    powerToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4da3ff));
    const bool effectOn = apvts.getRawParameterValue (RetroVerbRmAudioProcessor::bypassParameterID)->load() < 0.5f;
    powerToggle.setToggleState (effectOn, juce::dontSendNotification);
    powerToggle.onClick = [this]
    {
        const bool on = powerToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (RetroVerbRmAudioProcessor::bypassParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (on ? 0.0f : 1.0f));
            param->endChangeGesture();
        }
    };
    addAndMakeVisible (powerToggle);

    setupRotarySlider (decaySlider.slider, decaySlider.label, "Decay", 90, 20);
    // LED-style numeric seconds display: the Decay slider's text box is
    // styled like the hardware's numeric readout (dark background,
    // green monospace-style digits).
    decaySlider.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0a140a));
    decaySlider.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xff7dff8a));
    decaySlider.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff2a3a2a));
    setupRotarySlider (mixSlider.slider, mixSlider.label, "Mix", 84, 20);
    setupRotarySlider (outputSlider.slider, outputSlider.label, "Output", 84, 20);
    setupRotarySlider (widthSlider.slider, widthSlider.label, "Width", 84, 20);
    setupRotarySlider (preDelaySlider.slider, preDelaySlider.label, "Pre-Delay", 78, 16);
    setupRotarySlider (highDecaySlider.slider, highDecaySlider.label, "High Decay", 78, 16);
    setupRotarySlider (lowDecaySlider.slider, lowDecaySlider.label, "Low Decay", 78, 16);
    setupRotarySlider (diffusionSlider.slider, diffusionSlider.label, "Diffusion", 78, 16);
    setupRotarySlider (lowCutSlider.slider, lowCutSlider.label, "Low Cut", 78, 16);
    setupRotarySlider (highCutSlider.slider, highCutSlider.label, "High Cut", 78, 16);

    decayAttachment     = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::decayParameterID, decaySlider.slider);
    mixAttachment       = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::mixParameterID, mixSlider.slider);
    outputAttachment    = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::outputParameterID, outputSlider.slider);
    widthAttachment     = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::widthParameterID, widthSlider.slider);
    preDelayAttachment  = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::preDelayParameterID, preDelaySlider.slider);
    highDecayAttachment = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::highDecayParameterID, highDecaySlider.slider);
    lowDecayAttachment  = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::lowDecayParameterID, lowDecaySlider.slider);
    diffusionAttachment = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::diffusionParameterID, diffusionSlider.slider);
    lowCutAttachment    = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::lowCutParameterID, lowCutSlider.slider);
    highCutAttachment   = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::highCutParameterID, highCutSlider.slider);

    // Version from the project definition (CMake project VERSION via
    // ProjectInfo), never hard-coded separately.
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (versionLabel);

    setSize (680, 380);
    startTimerHz (10);
}
RetroVerbRmAudioProcessorEditor::~RetroVerbRmAudioProcessorEditor() { stopTimer(); }

void RetroVerbRmAudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label,
                                                         const juce::String& name, int textBoxWidth, int textBoxHeight)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, textBoxWidth, textBoxHeight);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4da3ff));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::whitesmoke);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

void RetroVerbRmAudioProcessorEditor::timerCallback()
{
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbRmAudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerToggle.getToggleState() != effectOn)
        powerToggle.setToggleState (effectOn, juce::dontSendNotification);
}

void RetroVerbRmAudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff202024)); }

void RetroVerbRmAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16); // 648 x 348, y 16..364

    titleLabel.setBounds (area.removeFromTop (30));
    area.removeFromTop (6);

    auto selectorRow = area.removeFromTop (28);
    powerToggle.setBounds (selectorRow.removeFromRight (76));
    programLabel.setBounds (selectorRow.removeFromLeft (64));
    selectorRow.removeFromLeft (6);
    programBox.setBounds (selectorRow.removeFromLeft (170));
    selectorRow.removeFromLeft (12);
    presetLabel.setBounds (selectorRow.removeFromLeft (56));
    selectorRow.removeFromLeft (6);
    presetBox.setBounds (selectorRow.removeFromLeft (190));
    area.removeFromTop (10);

    // Row A (150 high): Decay 200 wide, then 3 knobs across the remaining 436.
    auto rowA = area.removeFromTop (150);
    {
        auto column = rowA.removeFromLeft (200);
        decaySlider.label.setBounds (column.removeFromTop (20));
        decaySlider.slider.setBounds (column.removeFromTop (130));
    }
    rowA.removeFromLeft (12);
    const int knobWidthA = rowA.getWidth() / 3; // 436 / 3 = 145
    for (auto* item : { &mixSlider, &outputSlider, &widthSlider })
    {
        auto column = rowA.removeFromLeft (knobWidthA);
        item->label.setBounds (column.removeFromTop (20));
        item->slider.setBounds (column.removeFromTop (130));
    }
    area.removeFromTop (6);

    // Row B (98 high): 6 knobs across the full width (6 x 108 = 648).
    auto rowB = area.removeFromTop (98);
    const int knobWidthB = rowB.getWidth() / 6; // 648 / 6 = 108
    for (auto* item : { &preDelaySlider, &highDecaySlider, &lowDecaySlider, &diffusionSlider, &lowCutSlider, &highCutSlider })
    {
        auto column = rowB.removeFromLeft (knobWidthB);
        item->label.setBounds (column.removeFromTop (18));
        item->slider.setBounds (column.removeFromTop (80));
    }

    // Bottom-right strip below the content area (content ends at y 344).
    versionLabel.setBounds (getWidth() - 8 - 70, getHeight() - 16, 70, 14);
}
