#include "PluginEditor.h"
#include <cmath>

void VintageLA2ALookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                              juce::Slider& slider)
{
    const bool isLarge = width > 90;
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const int numTicks = isLarge ? 11 : 9;
    const float tickOuter = radius + 4.0f;
    const float tickInner = radius - 1.5f;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        g.setColour(juce::Colour(0xff1e2226).withAlpha(0.8f));
        g.drawLine(cx + std::cos(a) * tickInner, cy + std::sin(a) * tickInner,
                   cx + std::cos(a) * tickOuter, cy + std::sin(a) * tickOuter,
                   isLarge ? 1.8f : 1.2f);
    }

    const float knobR = radius * 0.80f;
    g.setColour(juce::Colours::black.withAlpha(0.42f));
    g.fillEllipse(cx - knobR + 2.0f, cy - knobR + 4.0f, knobR * 2.0f, knobR * 2.0f);

    g.setColour(juce::Colour(0xff18191b));
    g.fillEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);
    g.setColour(juce::Colour(0xff3a3d42));
    g.drawEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.4f);

    const float capR = knobR * 0.72f;
    juce::ColourGradient capGrad(juce::Colour(0xff2c2f33), cx - capR * 0.4f, cy - capR * 0.4f,
                                 juce::Colour(0xff111214), cx + capR * 0.5f, cy + capR * 0.5f, true);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    if (isLarge)
    {
        const float centerR = capR * 0.42f;
        juce::ColourGradient alumGrad(juce::Colour(0xffd0d4d8), cx - centerR, cy - centerR,
                                      juce::Colour(0xff80868d), cx + centerR, cy + centerR, false);
        g.setGradientFill(alumGrad);
        g.fillEllipse(cx - centerR, cy - centerR, centerR * 2.0f, centerR * 2.0f);
    }

    const float pAngle = angle - juce::MathConstants<float>::halfPi;
    const float pStart = isLarge ? capR * 0.45f : capR * 0.25f;
    const float pEnd = knobR * 0.92f;
    g.setColour(slider.isEnabled() ? juce::Colour(0xfff5f0e1) : juce::Colours::grey);
    g.drawLine(cx + std::cos(pAngle) * pStart, cy + std::sin(pAngle) * pStart,
               cx + std::cos(pAngle) * pEnd, cy + std::sin(pAngle) * pEnd,
               isLarge ? 3.0f : 2.2f);
}

void VUMeterComponent::setValues(float grDb, float outDb, MeterMode mode, bool bypassed)
{
    currentMode = mode;
    isBypassed = bypassed;

    if (bypassed)
    {
        currentNeedleNorm = (mode == MeterMode::GainReduction) ? 0.72f : 0.0f;
        displayDb = 0.0f;
        repaint();
        return;
    }

    if (mode == MeterMode::GainReduction)
    {
        displayDb = -grDb;
        const float norm = 0.72f - (grDb / 20.0f) * 0.72f;
        currentNeedleNorm = juce::jlimit(0.0f, 0.75f, norm);
    }
    else
    {
        const float refDbfs = (mode == MeterMode::OutputPlus4) ? -14.0f : -8.0f;
        const float vu = outDb - refDbfs;
        displayDb = vu;
        if (vu <= 0.0f)
            currentNeedleNorm = juce::jlimit(0.0f, 0.72f, ((vu + 20.0f) / 20.0f) * 0.72f);
        else
            currentNeedleNorm = juce::jlimit(0.72f, 1.0f, 0.72f + (vu / 3.0f) * 0.28f);
    }

    repaint();
}

void VUMeterComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    g.setColour(juce::Colour(0xff141618));
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(juce::Colour(0xff494e54));
    g.drawRoundedRectangle(bounds.reduced(1.0f), 6.0f, 1.5f);

    const auto face = bounds.reduced(8.0f);

    juce::ColourGradient faceGrad(
        isBypassed ? juce::Colour(0xff8c8575) : juce::Colour(0xfff8e6b8),
        face.getCentreX(), face.getY(),
        isBypassed ? juce::Colour(0xff6b6558) : juce::Colour(0xffd9bc7a),
        face.getCentreX(), face.getBottom(),
        false);
    g.setGradientFill(faceGrad);
    g.fillRoundedRectangle(face, 3.0f);

    const float pivotX = face.getCentreX();
    const float pivotY = face.getBottom() + 18.0f;
    const float arcRadius = face.getHeight() * 0.88f;
    const float startAngle = -juce::MathConstants<float>::pi * 0.27f;
    const float endAngle = juce::MathConstants<float>::pi * 0.27f;
    const float zeroAngle = startAngle + 0.72f * (endAngle - startAngle);

    juce::Path blackArc;
    blackArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, startAngle, zeroAngle, true);
    g.setColour(juce::Colour(0xff231f20));
    g.strokePath(blackArc, juce::PathStrokeType(2.0f));

    juce::Path redArc;
    redArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, zeroAngle, endAngle, true);
    g.setColour(juce::Colour(0xffb82420));
    g.strokePath(redArc, juce::PathStrokeType(3.2f));

    struct TickInfo { float norm; const char* text; bool isRed; };
    const TickInfo ticks[] = {
        { 0.00f, "-20", false },
        { 0.25f, "-10", false },
        { 0.45f, "-5",  false },
        { 0.60f, "-2",  false },
        { 0.72f, "0",   false },
        { 0.86f, "+1",  true },
        { 1.00f, "+3",  true }
    };

    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    for (const auto& t : ticks)
    {
        const float a = startAngle + t.norm * (endAngle - startAngle) - juce::MathConstants<float>::halfPi;
        const float tx1 = pivotX + std::cos(a) * (arcRadius - 4.0f);
        const float ty1 = pivotY + std::sin(a) * (arcRadius - 4.0f);
        const float tx2 = pivotX + std::cos(a) * (arcRadius + 5.0f);
        const float ty2 = pivotY + std::sin(a) * (arcRadius + 5.0f);
        g.setColour(t.isRed ? juce::Colour(0xffb82420) : juce::Colour(0xff231f20));
        g.drawLine(tx1, ty1, tx2, ty2, 1.5f);

        const float lx = pivotX + std::cos(a) * (arcRadius + 14.0f);
        const float ly = pivotY + std::sin(a) * (arcRadius + 14.0f);
        g.drawText(t.text, static_cast<int>(lx - 14), static_cast<int>(ly - 6), 28, 12,
                   juce::Justification::centred);
    }

    g.setColour(juce::Colour(0xff2b2623));
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    const juce::String modeStr = (currentMode == MeterMode::GainReduction) ? "GR"
                                 : (currentMode == MeterMode::OutputPlus4 ? "VU +4" : "VU +10");
    g.drawText(modeStr, face.withTrimmedTop(face.getHeight() * 0.52f).toNearestInt(),
               juce::Justification::centredTop);

    const float needleAngle = startAngle + currentNeedleNorm * (endAngle - startAngle) - juce::MathConstants<float>::halfPi;
    const float nx = pivotX + std::cos(needleAngle) * (arcRadius + 4.0f);
    const float ny = pivotY + std::sin(needleAngle) * (arcRadius + 4.0f);
    g.setColour(juce::Colour(0xff1a1718));
    g.drawLine(pivotX, pivotY - 12.0f, nx, ny, 2.0f);

    g.setColour(juce::Colour(0xff141618));
    g.fillRect(face.getX(), face.getBottom() - 10.0f, face.getWidth(), 12.0f);
}

LA2AAudioProcessorEditor::LA2AAudioProcessorEditor(LA2AAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(760, 320);

    auto setupKnob = [this](juce::Slider& s, juce::Label& l, bool isLarge)
    {
        s.setLookAndFeel(&lookAndFeel);
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, isLarge ? 64 : 50, 18);
        s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff1e2226));
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0x22000000));
        addAndMakeVisible(s);

        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, juce::Colour(0xff181b1e));
        l.setFont(juce::Font(juce::FontOptions(isLarge ? 13.0f : 11.0f, juce::Font::bold)));
        addAndMakeVisible(l);
    };

    setupKnob(gainSlider, gainLabel, true);
    setupKnob(peakReductionSlider, peakRedLabel, true);
    setupKnob(hfEmphasisSlider, hfLabel, false);
    setupKnob(mixSlider, mixLabel, false);

    modeSelector.addItem("COMPRESS", 1);
    modeSelector.addItem("LIMIT", 2);
    modeSelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff23272c));
    modeSelector.setColour(juce::ComboBox::textColourId, juce::Colour(0xfff0ece1));
    modeSelector.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff4c525a));
    addAndMakeVisible(modeSelector);

    modeLabel.setJustificationType(juce::Justification::centred);
    modeLabel.setColour(juce::Label::textColourId, juce::Colour(0xff181b1e));
    modeLabel.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    addAndMakeVisible(modeLabel);

    meterSelector.addItem("GR", 1);
    meterSelector.addItem("+4 dB", 2);
    meterSelector.addItem("+10 dB", 3);
    meterSelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff23272c));
    meterSelector.setColour(juce::ComboBox::textColourId, juce::Colour(0xfff0ece1));
    meterSelector.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff4c525a));
    addAndMakeVisible(meterSelector);

    meterLabel.setJustificationType(juce::Justification::centred);
    meterLabel.setColour(juce::Label::textColourId, juce::Colour(0xff181b1e));
    meterLabel.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    addAndMakeVisible(meterLabel);

    bypassButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff181b1e));
    bypassButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xffb82420));
    addAndMakeVisible(bypassButton);

    // UI Mode toggle button (CLASSIC / AUTO)
    uiModeButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff23272c));
    uiModeButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff0ece1));
    uiModeButton.onClick = [this]
    {
        isAutoView = !isAutoView;
        if (auto* param = audioProcessor.getAPVTS().getParameter("ui_mode"))
            param->setValueNotifyingHost(isAutoView ? 1.0f : 0.0f);
        updateUiModeVisibility();
    };
    addAndMakeVisible(uiModeButton);

    // Auto UI Controls
    auto setupPresetBtn = [this](juce::TextButton& btn, la2a::AutoPreset preset)
    {
        btn.onClick = [this, preset]
        {
            audioProcessor.applyAutoPreset(preset);
            updateAutoPresetButtons();
        };
        addAndMakeVisible(btn);
    };

    setupPresetBtn(presetVozBtn, la2a::AutoPreset::Voz);
    setupPresetBtn(presetPercBtn, la2a::AutoPreset::Percusion);
    setupPresetBtn(presetOtrosBtn, la2a::AutoPreset::Otros);

    analyzeButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1f4e3d));
    analyzeButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff5f0e1));
    analyzeButton.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("auto_analyze"))
        {
            const bool currentlyAnalyzing = param->getValue() >= 0.5f;
            param->setValueNotifyingHost(currentlyAnalyzing ? 0.0f : 1.0f);
        }
    };
    addAndMakeVisible(analyzeButton);

    autoLevelButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff181b1e));
    autoLevelButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff1f6f50));
    addAndMakeVisible(autoLevelButton);

    autoStatusLabel.setJustificationType(juce::Justification::centred);
    autoStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xfff0ece1));
    autoStatusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xff191c20));
    autoStatusLabel.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
    autoStatusLabel.setText("Listo: selecciona preset y pulsa Analizar", juce::dontSendNotification);
    addAndMakeVisible(autoStatusLabel);

    autoReadoutLabel.setJustificationType(juce::Justification::centred);
    autoReadoutLabel.setColour(juce::Label::textColourId, juce::Colour(0xff181b1e));
    autoReadoutLabel.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    addAndMakeVisible(autoReadoutLabel);

    addAndMakeVisible(vuMeter);

    auto& apvts = audioProcessor.getAPVTS();
    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "gain", gainSlider);
    peakRedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "peak_reduction", peakReductionSlider);
    hfAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "hf_emphasis", hfEmphasisSlider);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mix", mixSlider);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "mode", modeSelector);
    meterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "meter_mode", meterSelector);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bypass", bypassButton);
    autoLevelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "auto_level", autoLevelButton);

    if (const auto* uiParam = apvts.getRawParameterValue("ui_mode"))
        isAutoView = uiParam->load() >= 0.5f;

    updateAutoPresetButtons();
    updateUiModeVisibility();
    startTimerHz(30);
}

LA2AAudioProcessorEditor::~LA2AAudioProcessorEditor()
{
    stopTimer();
    gainSlider.setLookAndFeel(nullptr);
    peakReductionSlider.setLookAndFeel(nullptr);
    hfEmphasisSlider.setLookAndFeel(nullptr);
    mixSlider.setLookAndFeel(nullptr);
}

void LA2AAudioProcessorEditor::updateUiModeVisibility()
{
    uiModeButton.setButtonText(isAutoView ? "CLASSIC VIEW" : "AUTO VIEW");
    uiModeButton.setColour(juce::TextButton::buttonColourId,
                           isAutoView ? juce::Colour(0xff8c3b1a) : juce::Colour(0xff23272c));

    // Classic controls
    gainSlider.setVisible(!isAutoView);
    gainLabel.setVisible(!isAutoView);
    peakReductionSlider.setVisible(!isAutoView);
    peakRedLabel.setVisible(!isAutoView);
    hfEmphasisSlider.setVisible(!isAutoView);
    hfLabel.setVisible(!isAutoView);
    mixSlider.setVisible(!isAutoView);
    mixLabel.setVisible(!isAutoView);
    modeSelector.setVisible(!isAutoView);
    modeLabel.setVisible(!isAutoView);
    meterSelector.setVisible(!isAutoView);
    meterLabel.setVisible(!isAutoView);

    // Auto controls
    presetVozBtn.setVisible(isAutoView);
    presetPercBtn.setVisible(isAutoView);
    presetOtrosBtn.setVisible(isAutoView);
    analyzeButton.setVisible(isAutoView);
    autoLevelButton.setVisible(isAutoView);
    autoStatusLabel.setVisible(isAutoView);
    autoReadoutLabel.setVisible(isAutoView);

    resized();
    repaint();
}

void LA2AAudioProcessorEditor::updateAutoPresetButtons()
{
    const auto* presetParam = audioProcessor.getAPVTS().getRawParameterValue("auto_preset");
    const int idx = presetParam != nullptr ? juce::jlimit(0, 2, static_cast<int>(std::round(presetParam->load()))) : 0;

    auto styleBtn = [](juce::TextButton& b, bool active)
    {
        b.setColour(juce::TextButton::buttonColourId,
                    active ? juce::Colour(0xffb84a20) : juce::Colour(0xff23272c));
        b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff5f0e1));
    };

    styleBtn(presetVozBtn, idx == 0);
    styleBtn(presetPercBtn, idx == 1);
    styleBtn(presetOtrosBtn, idx == 2);
}

void LA2AAudioProcessorEditor::timerCallback()
{
    auto& apvts = audioProcessor.getAPVTS();
    const auto* meterParam = apvts.getRawParameterValue("meter_mode");
    const auto* bypassParam = apvts.getRawParameterValue("bypass");
    const auto* analyzeParam = apvts.getRawParameterValue("auto_analyze");
    const auto* autoLevelParam = apvts.getRawParameterValue("auto_level");
    const auto* presetParam = apvts.getRawParameterValue("auto_preset");

    const int modeIdx = meterParam != nullptr ? static_cast<int>(meterParam->load()) : 0;
    const bool bypassed = bypassParam != nullptr && bypassParam->load() >= 0.5f;
    const bool analyzing = analyzeParam != nullptr && analyzeParam->load() >= 0.5f;
    const bool autoLevel = autoLevelParam != nullptr && autoLevelParam->load() >= 0.5f;
    const int presetIdx = presetParam != nullptr ? juce::jlimit(0, 2, static_cast<int>(std::round(presetParam->load()))) : 0;

    // Sync calibrated Peak Reduction & Auto Level Gain into APVTS so DAW & Classic knobs reflect them
    const int status = audioProcessor.getAutoStatus();
    if (analyzing)
    {
        const float calPeak = audioProcessor.getCalibratedPeakReduction();
        if (auto* p = apvts.getParameter("peak_reduction"))
            p->setValueNotifyingHost(calPeak / 100.0f);

        if (status == static_cast<int>(la2a::AutoCalibrator::Status::Done))
        {
            if (auto* ap = apvts.getParameter("auto_analyze"))
                ap->setValueNotifyingHost(0.0f);
        }
    }

    if (autoLevel)
    {
        const float autoGain = audioProcessor.getAutoLevelGain();
        if (auto* gp = apvts.getParameter("gain"))
            gp->setValueNotifyingHost(autoGain / 100.0f);
    }

    // Update Auto UI status text
    if (isAutoView)
    {
        updateAutoPresetButtons();

        const float targetGr = la2a::getAutoPresetConfig(static_cast<la2a::AutoPreset>(presetIdx)).targetGrDb;
        const float currentGr = audioProcessor.getGainReductionDb();
        const float peakVal = apvts.getRawParameterValue("peak_reduction")->load();
        const float gainVal = apvts.getRawParameterValue("gain")->load();

        if (analyzing)
        {
            analyzeButton.setButtonText("DETENER ANALISIS");
            analyzeButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffb82420));
            if (status == static_cast<int>(la2a::AutoCalibrator::Status::WaitingForSignal))
                autoStatusLabel.setText("Esperando audio del DAW (dale Play)...", juce::dontSendNotification);
            else
            {
                const int pct = static_cast<int>(audioProcessor.getAutoProgress() * 100.0f);
                autoStatusLabel.setText("Analizando senal... " + juce::String(pct) + "%  |  GR: -"
                                            + juce::String(currentGr, 1) + " dB / -"
                                            + juce::String(targetGr, 0) + " dB",
                                        juce::dontSendNotification);
            }
        }
        else
        {
            analyzeButton.setButtonText("ANALIZAR SENAL (DAW)");
            analyzeButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1f4e3d));
            if (status == static_cast<int>(la2a::AutoCalibrator::Status::Done))
                autoStatusLabel.setText("Calibrado! Objetivo -" + juce::String(targetGr, 0) + " dB GR  |  Actual: -"
                                            + juce::String(currentGr, 1) + " dB",
                                        juce::dontSendNotification);
            else
                autoStatusLabel.setText("Objetivo: -" + juce::String(targetGr, 0) + " dB GR  |  GR Actual: -"
                                            + juce::String(currentGr, 1) + " dB",
                                        juce::dontSendNotification);
        }

        autoReadoutLabel.setText("Peak Red: " + juce::String(peakVal, 1)
                                     + "   |   Gain: " + juce::String(gainVal, 1)
                                     + (autoLevel ? " (AUTO)" : ""),
                                 juce::dontSendNotification);
    }

    vuMeter.setValues(audioProcessor.getGainReductionDb(),
                      audioProcessor.getOutputLevelDb(),
                      isAutoView ? VUMeterComponent::MeterMode::GainReduction
                                 : static_cast<VUMeterComponent::MeterMode>(modeIdx),
                      bypassed);
}

void LA2AAudioProcessorEditor::drawScrew(juce::Graphics& g, float cx, float cy, float radius)
{
    g.setColour(juce::Colour(0xff6b7076));
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    g.setColour(juce::Colour(0xff2c3035));
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);
    g.drawLine(cx - radius * 0.65f, cy - radius * 0.35f,
               cx + radius * 0.65f, cy + radius * 0.35f, 1.4f);
}

void LA2AAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient plateGrad(juce::Colour(0xffb9bec4), 0.0f, 0.0f,
                                   juce::Colour(0xff969ca3), 0.0f, bounds.getHeight(), false);
    g.setGradientFill(plateGrad);
    g.fillAll();

    g.setColour(juce::Colours::white.withAlpha(0.05f));
    for (int y = 0; y < getHeight(); y += 3)
        g.drawHorizontalLine(y, 0.0f, bounds.getWidth());

    g.setColour(juce::Colour(0xff34383d));
    g.drawRect(bounds.reduced(10.0f), 2.0f);

    drawScrew(g, 24.0f, 24.0f, 7.0f);
    drawScrew(g, bounds.getWidth() - 24.0f, 24.0f, 7.0f);
    drawScrew(g, 24.0f, bounds.getHeight() - 24.0f, 7.0f);
    drawScrew(g, bounds.getWidth() - 24.0f, bounds.getHeight() - 24.0f, 7.0f);

    // Header badge
    g.setColour(juce::Colour(0xff191c20));
    g.fillRoundedRectangle(210.0f, 18.0f, 340.0f, 34.0f, 4.0f);
    g.setColour(juce::Colour(0xfff2ede0));
    g.setFont(juce::Font(juce::FontOptions(17.0f, juce::Font::bold)));
    g.drawText(isAutoView ? "TELETRONIX  LA-2A  [AUTO]" : "TELETRONIX  LA-2A",
               210, 18, 340, 21, juce::Justification::centred);
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::plain)));
    g.setColour(juce::Colour(0xffc9c3b4));
    g.drawText("OPTICAL LEVELING AMPLIFIER", 210, 36, 340, 14, juce::Justification::centred);

    // Pilot jewel lamp
    const auto* bypassParam = audioProcessor.getAPVTS().getRawParameterValue("bypass");
    const bool isActive = !(bypassParam != nullptr && bypassParam->load() >= 0.5f);
    const float lampCx = 684.0f;
    const float lampCy = 52.0f;
    if (isActive)
    {
        g.setColour(juce::Colour(0xffff3b1f).withAlpha(0.35f));
        g.fillEllipse(lampCx - 16.0f, lampCy - 16.0f, 32.0f, 32.0f);
    }
    g.setColour(juce::Colour(0xff2b2e33));
    g.fillEllipse(lampCx - 10.0f, lampCy - 10.0f, 20.0f, 20.0f);
    g.setColour(isActive ? juce::Colour(0xffff522b) : juce::Colour(0xff5a2218));
    g.fillEllipse(lampCx - 7.0f, lampCy - 7.0f, 14.0f, 14.0f);
}

void LA2AAudioProcessorEditor::resized()
{
    uiModeButton.setBounds(48, 22, 110, 26);
    bypassButton.setBounds(642, 72, 90, 26);

    if (!isAutoView)
    {
        modeLabel.setBounds(48, 56, 110, 18);
        modeSelector.setBounds(48, 76, 110, 26);

        vuMeter.setBounds(250, 62, 260, 142);

        gainLabel.setBounds(82, 112, 130, 20);
        gainSlider.setBounds(82, 132, 130, 136);

        peakRedLabel.setBounds(548, 112, 130, 20);
        peakReductionSlider.setBounds(548, 132, 130, 136);

        meterLabel.setBounds(240, 218, 90, 18);
        meterSelector.setBounds(240, 238, 90, 26);

        hfLabel.setBounds(350, 208, 76, 16);
        hfEmphasisSlider.setBounds(350, 224, 76, 76);

        mixLabel.setBounds(440, 208, 76, 16);
        mixSlider.setBounds(440, 224, 76, 76);
    }
    else
    {
        // Left side: 3 Presets + Analyze + Auto Level
        presetVozBtn.setBounds(48, 70, 126, 54);
        presetPercBtn.setBounds(184, 70, 126, 54);
        presetOtrosBtn.setBounds(320, 70, 126, 54);

        analyzeButton.setBounds(48, 140, 250, 42);
        autoLevelButton.setBounds(314, 140, 132, 42);

        autoStatusLabel.setBounds(48, 198, 398, 34);
        autoReadoutLabel.setBounds(48, 244, 398, 26);

        // Right side: Live VU Meter
        vuMeter.setBounds(470, 112, 250, 148);
    }
}
