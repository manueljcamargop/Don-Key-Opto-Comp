#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace donkey::palette
{
inline const juce::Colour kBgStudio      { 0xff0d1017 }; // bgDark (fondo principal sin botones)
inline const juce::Colour kBgPanel       { 0xff151a24 }; // bgPanel (barra superior / paneles)
inline const juce::Colour kSurface       { 0xff1d2432 }; // bgWidget (botones / controles)
inline const juce::Colour kSurfaceDeep   { 0xff0d1017 }; // inset profundo
inline const juce::Colour kHairline      { 0xff2b3548 }; // border
inline const juce::Colour kGridLine      { 0xff1f2737 }; // gridLine
inline const juce::Colour kZeroLine      { 0xff374357 }; // zeroDbLine
inline const juce::Colour kSignalOrange  { 0xfff97316 }; // Naranja Señal (Don - Key EQ)
inline const juce::Colour kAccentAmber   { 0xfffbbf24 }; // accentAmber
inline const juce::Colour kElectricBlue  { 0xff38bdf8 }; // accentCyan
inline const juce::Colour kAccentEmerald { 0xff34d399 }; // accentEmerald
inline const juce::Colour kAccentRose    { 0xfffb7185 }; // accentRose
inline const juce::Colour kPureWhite     { 0xfff1f5f9 }; // textPrimary
inline const juce::Colour kMutedText     { 0xff94a3b8 }; // textSecondary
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
