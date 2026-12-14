#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class VintageLA2ALookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;
};

class VUMeterComponent : public juce::Component
{
public:
    enum class MeterMode
    {
        GainReduction = 0,
        OutputPlus4 = 1,
        OutputPlus10 = 2
    };

    void setValues(float grDb, float outDb, MeterMode mode, bool bypassed);
    void paint(juce::Graphics& g) override;

private:
    float currentNeedleNorm = 0.0f; // 0.0 = left (-20), 0.72 = 0 VU, 1.0 = +3 VU
    float displayDb = 0.0f;
    MeterMode currentMode = MeterMode::GainReduction;
    bool isBypassed = false;
};

class LA2AAudioProcessorEditor : public juce::AudioProcessorEditor,
                               private juce::Timer
{
public:
    explicit LA2AAudioProcessorEditor(LA2AAudioProcessor&);
    ~LA2AAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawScrew(juce::Graphics& g, float cx, float cy, float radius);

    LA2AAudioProcessor& audioProcessor;
    VintageLA2ALookAndFeel lookAndFeel;

    VUMeterComponent vuMeter;

    juce::Slider gainSlider;
    juce::Slider peakReductionSlider;
    juce::Slider hfEmphasisSlider;
    juce::Slider mixSlider;

    juce::ComboBox modeSelector;
    juce::ComboBox meterSelector;
    juce::ToggleButton bypassButton { "POWER" };

    juce::Label gainLabel { {}, "GAIN" };
    juce::Label peakRedLabel { {}, "PEAK REDUCTION" };
    juce::Label modeLabel { {}, "MODE" };
    juce::Label meterLabel { {}, "METER" };
    juce::Label hfLabel { {}, "R37 HF" };
    juce::Label mixLabel { {}, "MIX" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> peakRedAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hfAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> meterAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LA2AAudioProcessorEditor)
};
