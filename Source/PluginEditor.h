#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace donkey::palette
{
// Fondos y Chasis (Classic Rack Hardware)
inline const juce::Colour kBgCanvas         { 0xff121212 }; // --bg-canvas
inline const juce::Colour kChassisPrimary   { 0xff3b5d7a }; // --chassis-primary (Azul Pultec Clásico)
inline const juce::Colour kChassisAltBrand  { 0xff0858b0 }; // --chassis-alt-brand
inline const juce::Colour kChassisDarkEdge  { 0xff1e3244 }; // --chassis-dark-edge
inline const juce::Colour kChassisHighlight { 0xff4d7496 }; // --chassis-highlight
inline const juce::Colour kPanelInset       { 0xff16202a }; // --panel-inset

// Controles y Perillas
inline const juce::Colour kKnobBody         { 0xff1a1a1a }; // --knob-body
inline const juce::Colour kKnobCap          { 0xff262626 }; // --knob-cap
inline const juce::Colour kIndicatorMain    { 0xffe8ecf0 }; // --knob-indicator-main
inline const juce::Colour kIndicatorAccent  { 0xffe07a3f }; // --knob-indicator-accent
inline const juce::Colour kButtonSurface    { 0xff23272e }; // --button-surface
inline const juce::Colour kReadoutBg        { 0xff11161d }; // --readout-bg

// Medición y Estados
inline const juce::Colour kVuBgLight        { 0xfff2c572 }; // --vu-bg-light
inline const juce::Colour kVuBgShadow       { 0xffc9963e }; // --vu-bg-shadow
inline const juce::Colour kVuNeedle         { 0xff1c1c1c }; // --vu-needle
inline const juce::Colour kVuDanger         { 0xffd93829 }; // --vu-danger
inline const juce::Colour kLedPowerOn       { 0xffff4d36 }; // --led-power-on

// Tipografía y Líneas
inline const juce::Colour kTextPrimary      { 0xffe8ecf0 }; // --text-primary
inline const juce::Colour kTextSecondary    { 0xffb0beca }; // --text-secondary
inline const juce::Colour kBorderDivider    { 0x735c7d99 }; // --border-divider rgba(92,125,153,0.45)
} // namespace donkey::palette

class DonKeyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DonKeyLookAndFeel();

    void setUiScale(float scale) noexcept { uiScale = juce::jmax(0.5f, scale); }

    juce::Font makeTitleFont(float size, float tracking = 0.04f) const;
    juce::Font makeUiFont(float size, bool semiBold = false, float tracking = 0.04f) const;

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override;
    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    juce::Font getLabelFont(juce::Label& label) override;

private:
    juce::Typeface::Ptr montserratBold;
    juce::Typeface::Ptr interRegular;
    juce::Typeface::Ptr interSemiBold;
    float uiScale = 1.0f;
};

class VUMeterComponent : public juce::Component
{
public:
    enum class MeterMode
    {
        GainReduction = 0,
        OutputLevel = 1
    };

    explicit VUMeterComponent(const DonKeyLookAndFeel& lnf);

    void setValues(float grDb, float outDb, MeterMode mode, bool bypassed);
    void paint(juce::Graphics& g) override;

private:
    const DonKeyLookAndFeel& lookAndFeel;
    float currentNeedleNorm = 0.0f;
    float displayDb = 0.0f;
    MeterMode currentMode = MeterMode::GainReduction;
    bool isBypassed = false;
};

class ThreeWayLeverSwitch : public juce::Component
{
public:
    ThreeWayLeverSwitch(juce::RangedAudioParameter& param, const DonKeyLookAndFeel& lnf);

    void setUiScale(float scale) noexcept { uiScale = juce::jmax(0.5f, scale); repaint(); }
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    int indexFromY(float y) const noexcept;
    void setPosition(int idx, bool completeGesture);

    const DonKeyLookAndFeel& lookAndFeel;
    juce::ParameterAttachment attachment;
    int selectedIndex = 1; // 0 = FAST, 1 = OFF, 2 = SLOW
    float uiScale = 1.0f;
};

class CreditsOverlayComponent : public juce::Component
{
public:
    CreditsOverlayComponent(const juce::Image& logo, const DonKeyLookAndFeel& lnf);

    void setUiScale(float scale);
    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& event) override;

    std::function<void()> onClose;

private:
    juce::Rectangle<float> getCardBounds() const;

    juce::Image logoImage;
    const DonKeyLookAndFeel& lookAndFeel;
    juce::TextButton closeButton { "CERRAR" };
    float uiScale = 1.0f;
};

class LA2AAudioProcessorEditor : public juce::AudioProcessorEditor,
                               private juce::Timer
{
public:
    static constexpr int kBaseWidth = 820;
    static constexpr int kBaseHeight = 360;

    explicit LA2AAudioProcessorEditor(LA2AAudioProcessor&);
    ~LA2AAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateUiModeVisibility();
    void updateAutoPresetButtons();
    void updateMeterButtonState(int modeIndex);
    void drawRackScrew(juce::Graphics& g, float cx, float cy, float radius) const;
    void drawPultecLogo(juce::Graphics& g, juce::Rectangle<float> area) const;

    float getUiScale() const noexcept;
    juce::Point<float> getUiOrigin(float scale) const noexcept;
    juce::Rectangle<int> scaledRect(float x, float y, float w, float h,
                                    float scale, juce::Point<float> origin) const noexcept;

    LA2AAudioProcessor& audioProcessor;
    DonKeyLookAndFeel lookAndFeel;
    juce::Image logoImage;

    // Shared header / meter
    juce::TextButton uiModeButton { "AUTO VIEW" };
    juce::TextButton creditsButton { "CREDITOS" };
    juce::ToggleButton bypassButton { "POWER" };
    VUMeterComponent vuMeter;

    // Classic UI controls
    juce::Slider gainSlider;
    juce::Slider peakReductionSlider;
    juce::TextButton meterToggleButton { "GR" };
    std::unique_ptr<ThreeWayLeverSwitch> attackSwitch;
    std::unique_ptr<ThreeWayLeverSwitch> releaseSwitch;

    juce::Label gainLabel { {}, "GAIN" };
    juce::Label peakRedLabel { {}, "PEAK REDUCTION" };
    juce::Label attackLabel { {}, "ATTACK" };
    juce::Label releaseLabel { {}, "RELEASE" };
    juce::Label meterLabel { {}, "METER" };

    // Auto UI controls
    juce::TextButton presetVozBtn { "VOZ\n(-10 dB GR)" };
    juce::TextButton presetPercBtn { "PERCUSION\n(-7 dB GR)" };
    juce::TextButton presetOtrosBtn { "OTROS\n(-5 dB GR)" };
    juce::TextButton analyzeButton { "ANALIZAR SENAL (DAW)" };
    juce::ToggleButton autoLevelButton { "AUTO LEVEL" };
    juce::Label autoStatusLabel;
    juce::Label autoReadoutLabel;

    CreditsOverlayComponent creditsOverlay;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> peakRedAttachment;
    std::unique_ptr<juce::ParameterAttachment> meterAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoLevelAttachment;

    bool isAutoView = false;
    bool isInitializing = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LA2AAudioProcessorEditor)
};
