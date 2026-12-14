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
    float currentNeedleNorm = 0.0f;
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
    void updateUiModeVisibility();
    void updateAutoPresetButtons();
    void drawScrew(juce::Graphics& g, float cx, float cy, float radius);

    LA2AAudioProcessor& audioProcessor;
    VintageLA2ALookAndFeel lookAndFeel;

    // Shared header / meter
    juce::TextButton uiModeButton { "AUTO VIEW" };
    juce::ToggleButton bypassButton { "POWER" };
    VUMeterComponent vuMeter;

    // Classic UI controls
    juce::Slider gainSlider;
    juce::Slider peakReductionSlider;
    juce::Slider hfEmphasisSlider;
    juce::Slider mixSlider;
    juce::ComboBox modeSelector;
    juce::ComboBox meterSelector;

    juce::Label gainLabel { {}, "GAIN" };
    juce::Label peakRedLabel { {}, "PEAK REDUCTION" };
    juce::Label modeLabel { {}, "MODE" };
    juce::Label meterLabel { {}, "METER" };
    juce::Label hfLabel { {}, "R37 HF" };
    juce::Label mixLabel { {}, "MIX" };

    // Auto UI controls
    juce::TextButton presetVozBtn { "VOZ\n(-10 dB GR)" };
    juce::TextButton presetPercBtn { "PERCUSION\n(-7 dB GR)" };
    juce::TextButton presetOtrosBtn { "OTROS\n(-5 dB GR)" };
    juce::TextButton analyzeButton { "ANALIZAR SENAL (DAW)" };
    juce::ToggleButton autoLevelButton { "AUTO LEVEL" };
    juce::Label autoStatusLabel;
    juce::Label autoReadoutLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> peakRedAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hfAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> meterAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoLevelAttachment;

    bool isAutoView = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LA2AAudioProcessorEditor)
};
