#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ManleyRedGreyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ManleyRedGreyLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class VoxBoxRedGreyAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit VoxBoxRedGreyAudioProcessorEditor (VoxBoxRedGreyAudioProcessor&);
    ~VoxBoxRedGreyAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawVuMeter (juce::Graphics& g, juce::Rectangle<float> bounds);
    void setupKnob (juce::Slider& slider, bool isCrimsonAccent, int numSteps = 0);

    VoxBoxRedGreyAudioProcessor& audioProcessor;
    ManleyRedGreyLookAndFeel redGreyLookAndFeel;

    float displayedNeedleDb = 0.0f;

    // Controls declared BEFORE attachments for safe destruction order
    juce::ToggleButton powerButton  { "POWER" };
    juce::ToggleButton lowCutButton { "80Hz CUT" };
    juce::ToggleButton phaseButton  { "180° Ø" };
    juce::ToggleButton compInButton { "COMP IN" };
    juce::ToggleButton eqInButton   { "EQ IN" };
    juce::ToggleButton xfmrButton   { "IRON XFMR" };

    // Preamp
    juce::Slider inputGainKnob;
    juce::Slider driveKnob;

    // Optical Compressor
    juce::Slider compThreshKnob;
    juce::Slider compRatioKnob;
    juce::Slider compAttackKnob;
    juce::Slider compReleaseKnob;

    // 3-Band Passive EQ
    juce::Slider lowFreqKnob;
    juce::Slider lowBoostKnob;
    juce::Slider midFreqKnob;
    juce::Slider midGainKnob;
    juce::Slider highFreqKnob;
    juce::Slider highBoostKnob;

    // De-Esser, Master Output & VU Meter Mode
    juce::Slider deEssFreqKnob;
    juce::Slider deEssKnob;
    juce::Slider outputKnob;
    juce::Slider meterModeKnob;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lowCutAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> phaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> compInAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> eqInAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> xfmrAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> compThreshAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> compRatioAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> compAttackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> compReleaseAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lowFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lowBoostAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> highFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> highBoostAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> deEssFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> deEssAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> meterModeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxBoxRedGreyAudioProcessorEditor)
};
