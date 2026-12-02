#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class RetroVerbRmAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RetroVerbRmAudioProcessorEditor (RetroVerbRmAudioProcessor& processor);
    ~RetroVerbRmAudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    void timerCallback() override;
    void setupRotarySlider (juce::Slider& slider, juce::Label& label,
                            const juce::String& name, int textBoxWidth, int textBoxHeight);
    RetroVerbRmAudioProcessor& audioProcessor;
    juce::Label titleLabel, programLabel, presetLabel, versionLabel;
    juce::ComboBox programBox, presetBox;
    juce::ToggleButton powerToggle { "ON" };
    struct SliderWithLabel { juce::Slider slider; juce::Label label; };
    SliderWithLabel decaySlider, preDelaySlider, highDecaySlider, lowDecaySlider,
                    diffusionSlider, lowCutSlider, highCutSlider, widthSlider, mixSlider, outputSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment, preDelayAttachment, highDecayAttachment,
                                      lowDecayAttachment, diffusionAttachment, lowCutAttachment,
                                      highCutAttachment, widthAttachment, mixAttachment, outputAttachment;
    std::unique_ptr<ComboBoxAttachment> programAttachment, presetAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerbRmAudioProcessorEditor)
};
