#include "PluginEditor.h"
#include "BinaryData.h"
#include <cmath>

namespace
{

juce::Image loadOfficialDonKeyLogo()
{
    auto raw = juce::ImageCache::getFromMemory(BinaryData::donkeyaudiologo_png, BinaryData::donkeyaudiologo_pngSize);
    if (!raw.isValid())
        return {};

    // Keep full 2D logo with its built-in negative space; softly key only the flat background
    // so it integrates cleanly on #12141A without altering any equalizer bar or wordmark colors.
    juce::Image img(juce::Image::ARGB, raw.getWidth(), raw.getHeight(), true);
    const auto bg = raw.getPixelAt(2, 2);
    const int bgR = bg.getRed();
    const int bgG = bg.getGreen();
    const int bgB = bg.getBlue();

    juce::Image::BitmapData src(raw, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData dst(img, juce::Image::BitmapData::writeOnly);

    for (int y = 0; y < raw.getHeight(); ++y)
    {
        for (int x = 0; x < raw.getWidth(); ++x)
        {
            const auto c = src.getPixelColour(x, y);
            const int dr = std::abs(static_cast<int>(c.getRed()) - bgR);
            const int dg = std::abs(static_cast<int>(c.getGreen()) - bgG);
            const int db = std::abs(static_cast<int>(c.getBlue()) - bgB);
            const int dist = juce::jmax(dr, dg, db);

            uint8_t alpha = 255;
            if (dist <= 8)
                alpha = 0;
            else if (dist < 22)
                alpha = static_cast<uint8_t>(255 * (dist - 8) / 14);

            dst.setPixelColour(x, y, c.withAlpha(alpha));
        }
    }

    return img;
}

} // namespace

DonKeyLookAndFeel::DonKeyLookAndFeel()
{
    montserratBold = juce::Typeface::createSystemTypefaceFor(BinaryData::MontserratBold_ttf,
                                                             BinaryData::MontserratBold_ttfSize);
    interRegular = juce::Typeface::createSystemTypefaceFor(BinaryData::InterRegular_ttf,
                                                           BinaryData::InterRegular_ttfSize);
    interSemiBold = juce::Typeface::createSystemTypefaceFor(BinaryData::InterSemiBold_ttf,
                                                            BinaryData::InterSemiBold_ttfSize);

    setColour(juce::PopupMenu::backgroundColourId, donkey::palette::kBgPanel);
    setColour(juce::PopupMenu::textColourId, donkey::palette::kPureWhite);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, donkey::palette::kElectricBlue.withAlpha(0.25f));
    setColour(juce::PopupMenu::highlightedTextColourId, donkey::palette::kPureWhite);
}

juce::Font DonKeyLookAndFeel::makeTitleFont(float size, float tracking) const
{
    if (montserratBold != nullptr)
        return juce::Font(juce::FontOptions(montserratBold).withHeight(size).withKerningFactor(tracking));
    return juce::Font(juce::FontOptions(size, juce::Font::bold).withKerningFactor(tracking));
}

juce::Font DonKeyLookAndFeel::makeUiFont(float size, bool semiBold, float tracking) const
{
    const auto& tf = semiBold ? interSemiBold : interRegular;
    if (tf != nullptr)
        return juce::Font(juce::FontOptions(tf).withHeight(size).withKerningFactor(tracking));
    return juce::Font(juce::FontOptions(size, semiBold ? juce::Font::bold : juce::Font::plain).withKerningFactor(tracking));
}

void DonKeyLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider& slider)
{
    const bool isLarge = static_cast<bool>(slider.getProperties().getWithDefault("isLargeKnob", width > 90));
    const auto accent = isLarge ? donkey::palette::kSignalOrange : donkey::palette::kElectricBlue;
    const float pad = (isLarge ? 8.0f : 6.0f) * uiScale;

    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(pad);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Minimalist 2D arc track
    const float arcRadius = radius * 0.90f;
    const float trackThickness = (isLarge ? 3.2f : 2.4f) * uiScale;

    juce::Path trackArc;
    trackArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(donkey::palette::kHairline);
    g.strokePath(trackArc, juce::PathStrokeType(trackThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (sliderPos > 0.001f)
    {
        juce::Path valueArc;
        valueArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(slider.isEnabled() ? accent : donkey::palette::kMutedText);
        g.strokePath(valueArc, juce::PathStrokeType(trackThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Subtle flat tick dots
    const int numTicks = isLarge ? 11 : 7;
    const float tickR = radius * 1.01f;
    const float dotSize = (isLarge ? 2.2f : 1.8f) * uiScale;
    g.setColour(donkey::palette::kHairline.brighter(0.35f));
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        g.fillEllipse(cx + std::cos(a) * tickR - dotSize * 0.5f,
                      cy + std::sin(a) * tickR - dotSize * 0.5f,
                      dotSize, dotSize);
    }

    // Flat 2D matte dial
    const float knobR = radius * 0.72f;
    g.setColour(donkey::palette::kSurface);
    g.fillEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);
    g.setColour(donkey::palette::kHairline);
    g.drawEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f * uiScale);

    // Clean radial pointer
    const float pAngle = angle - juce::MathConstants<float>::halfPi;
    const float pStart = knobR * 0.28f;
    const float pEnd = knobR * 0.84f;
    g.setColour(slider.isEnabled() ? donkey::palette::kPureWhite : donkey::palette::kMutedText);
    g.drawLine(cx + std::cos(pAngle) * pStart, cy + std::sin(pAngle) * pStart,
               cx + std::cos(pAngle) * pEnd, cy + std::sin(pAngle) * pEnd,
               (isLarge ? 2.4f : 1.8f) * uiScale);
}

void DonKeyLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                             const juce::Colour& backgroundColour,
                                             bool shouldDrawButtonAsHighlighted,
                                             bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const float corner = 5.0f * uiScale;

    auto fill = backgroundColour;
    if (shouldDrawButtonAsDown)
        fill = fill.darker(0.15f);
    else if (shouldDrawButtonAsHighlighted)
        fill = fill.brighter(0.08f);

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, corner);

    const auto border = button.getProperties().getWithDefault("accentBorder", false)
                            ? donkey::palette::kSignalOrange
                            : donkey::palette::kHairline;
    g.setColour(border);
    g.drawRoundedRectangle(bounds, corner, 1.0f * uiScale);
}

void DonKeyLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                         bool shouldDrawButtonAsHighlighted,
                                         bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const float corner = 5.0f * uiScale;
    const bool isPower = button.getProperties().getWithDefault("isPowerToggle", false);
    const bool active = isPower ? !button.getToggleState() : button.getToggleState();
    const auto activeColor = isPower ? donkey::palette::kAccentEmerald : donkey::palette::kElectricBlue;

    auto bg = donkey::palette::kSurface;
    if (shouldDrawButtonAsDown)
        bg = bg.darker(0.15f);
    else if (shouldDrawButtonAsHighlighted)
        bg = bg.brighter(0.08f);

    g.setColour(bg);
    g.fillRoundedRectangle(bounds, corner);
    g.setColour(active ? activeColor.withAlpha(0.75f) : donkey::palette::kHairline);
    g.drawRoundedRectangle(bounds, corner, 1.0f * uiScale);

    const float dotSize = juce::jlimit(6.0f, bounds.getHeight() * 0.34f, 8.0f * uiScale);
    const float dotX = bounds.getX() + 10.0f * uiScale;
    const float dotY = bounds.getCentreY() - dotSize * 0.5f;
    g.setColour(active ? activeColor : donkey::palette::kHairline.brighter(0.3f));
    g.fillEllipse(dotX, dotY, dotSize, dotSize);

    const float textX = dotX + dotSize + 7.0f * uiScale;
    g.setColour(active ? donkey::palette::kPureWhite : donkey::palette::kMutedText);
    g.setFont(makeUiFont(juce::jmax(8.5f, 11.0f * uiScale), true, 0.10f));
    g.drawFittedText(button.getButtonText(),
                     juce::Rectangle<int>(juce::roundToInt(textX), 0,
                                          juce::jmax(1, button.getWidth() - juce::roundToInt(textX + 6.0f * uiScale)),
                                          button.getHeight()),
                     juce::Justification::centredLeft, 1);
}

void DonKeyLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                     int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    const float corner = 5.0f * uiScale;

    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(bounds, corner);
    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(bounds, corner, 1.0f * uiScale);

    const float arrowSize = 5.0f * uiScale;
    const float ax = static_cast<float>(width) - 13.0f * uiScale;
    const float ay = static_cast<float>(height) * 0.5f - arrowSize * 0.25f;
    juce::Path arrow;
    arrow.startNewSubPath(ax - arrowSize, ay);
    arrow.lineTo(ax, ay + arrowSize);
    arrow.lineTo(ax + arrowSize, ay);
    g.setColour(donkey::palette::kElectricBlue);
    g.strokePath(arrow, juce::PathStrokeType(1.5f * uiScale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Font DonKeyLookAndFeel::getTextButtonFont(juce::TextButton& button, int buttonHeight)
{
    const bool multiline = button.getButtonText().containsChar('\n');
    const float size = multiline ? static_cast<float>(buttonHeight) * 0.21f
                                 : juce::jmin(11.5f * uiScale, static_cast<float>(buttonHeight) * 0.43f);
    return makeUiFont(juce::jmax(8.5f, size), true, 0.08f);
}

juce::Font DonKeyLookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    return makeUiFont(juce::jmax(8.5f, static_cast<float>(box.getHeight()) * 0.43f), true, 0.06f);
}

juce::Font DonKeyLookAndFeel::getLabelFont(juce::Label& label)
{
    if (dynamic_cast<juce::Slider*>(label.getParentComponent()) != nullptr)
        return makeUiFont(juce::jmax(9.0f, 11.5f * uiScale), true, 0.05f);
    return label.getFont();
}

VUMeterComponent::VUMeterComponent(const DonKeyLookAndFeel& lnf)
    : lookAndFeel(lnf)
{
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
        constexpr float refDbfs = -14.0f;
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
    const float vuScale = juce::jmax(0.4f, bounds.getHeight() / 142.0f);
    const float corner = 6.0f * vuScale;

    // Flat dark studio meter housing (#0D1017 inset on #151A24 body + 1px border)
    g.setColour(donkey::palette::kBgStudio);
    g.fillRoundedRectangle(bounds, corner);
    g.setColour(donkey::palette::kHairline);
    g.drawRoundedRectangle(bounds.reduced(0.5f), corner, 1.0f * vuScale);

    const auto face = bounds.reduced(8.0f * vuScale);
    const float pivotX = face.getCentreX();
    const float pivotY = face.getBottom() + 18.0f * vuScale;
    const float arcRadius = face.getHeight() * 0.88f;
    const float startAngle = -juce::MathConstants<float>::pi * 0.27f;
    const float endAngle = juce::MathConstants<float>::pi * 0.27f;
    const float zeroAngle = startAngle + 0.72f * (endAngle - startAngle);

    juce::Path baseArc;
    baseArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, startAngle, zeroAngle, true);
    g.setColour(isBypassed ? donkey::palette::kZeroLine : donkey::palette::kPureWhite.withAlpha(0.75f));
    g.strokePath(baseArc, juce::PathStrokeType(1.6f * vuScale));

    juce::Path hotArc;
    hotArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, zeroAngle, endAngle, true);
    g.setColour(isBypassed ? donkey::palette::kZeroLine : donkey::palette::kAccentRose);
    g.strokePath(hotArc, juce::PathStrokeType(2.8f * vuScale));

    struct TickInfo { float norm; const char* text; bool isHot; };
    const TickInfo ticks[] = {
        { 0.00f, "-20", false },
        { 0.25f, "-10", false },
        { 0.45f, "-5",  false },
        { 0.60f, "-2",  false },
        { 0.72f, "0",   false },
        { 0.86f, "+1",  true },
        { 1.00f, "+3",  true }
    };

    g.setFont(lookAndFeel.makeUiFont(juce::jmax(7.5f, 10.0f * vuScale), true, 0.04f));
    for (const auto& t : ticks)
    {
        const float a = startAngle + t.norm * (endAngle - startAngle) - juce::MathConstants<float>::halfPi;
        const float tx1 = pivotX + std::cos(a) * (arcRadius - 4.0f * vuScale);
        const float ty1 = pivotY + std::sin(a) * (arcRadius - 4.0f * vuScale);
        const float tx2 = pivotX + std::cos(a) * (arcRadius + 5.0f * vuScale);
        const float ty2 = pivotY + std::sin(a) * (arcRadius + 5.0f * vuScale);
        const auto col = isBypassed ? donkey::palette::kMutedText.withAlpha(0.5f)
                                    : (t.isHot ? donkey::palette::kAccentRose : donkey::palette::kPureWhite);
        g.setColour(col);
        g.drawLine(tx1, ty1, tx2, ty2, 1.3f * vuScale);

        const float lx = pivotX + std::cos(a) * (arcRadius + 15.0f * vuScale);
        const float ly = pivotY + std::sin(a) * (arcRadius + 15.0f * vuScale);
        const float halfW = 14.0f * vuScale;
        const float halfH = 6.0f * vuScale;
        g.drawText(t.text,
                   juce::roundToInt(lx - halfW), juce::roundToInt(ly - halfH),
                   juce::roundToInt(halfW * 2.0f), juce::roundToInt(halfH * 2.0f),
                   juce::Justification::centred);
    }

    const juce::String modeStr = (currentMode == MeterMode::GainReduction) ? "GR" : "LEVEL";
    g.setColour(isBypassed ? donkey::palette::kMutedText
                           : (currentMode == MeterMode::GainReduction ? donkey::palette::kSignalOrange
                                                                      : donkey::palette::kElectricBlue));
    g.setFont(lookAndFeel.makeUiFont(juce::jmax(8.5f, 11.5f * vuScale), true, 0.16f));
    g.drawText(modeStr, face.withTrimmedTop(face.getHeight() * 0.56f).toNearestInt(),
               juce::Justification::centredTop);

    const float needleAngle = startAngle + currentNeedleNorm * (endAngle - startAngle) - juce::MathConstants<float>::halfPi;
    const float nx = pivotX + std::cos(needleAngle) * (arcRadius + 4.0f * vuScale);
    const float ny = pivotY + std::sin(needleAngle) * (arcRadius + 4.0f * vuScale);
    g.setColour(isBypassed ? donkey::palette::kMutedText.withAlpha(0.5f) : donkey::palette::kSignalOrange);
    g.drawLine(pivotX, pivotY - 12.0f * vuScale, nx, ny, 2.0f * vuScale);

    g.setColour(donkey::palette::kBgStudio);
    g.fillRect(face.getX(), face.getBottom() - 8.0f * vuScale, face.getWidth(), 10.0f * vuScale);
}

ThreeWayLeverSwitch::ThreeWayLeverSwitch(juce::RangedAudioParameter& param, const DonKeyLookAndFeel& lnf)
    : lookAndFeel(lnf),
      attachment(param, [this](float val)
      {
          selectedIndex = juce::jlimit(0, 2, juce::roundToInt(val));
          repaint();
      })
{
    setRepaintsOnMouseActivity(true);
    attachment.sendInitialUpdate();
}

int ThreeWayLeverSwitch::indexFromY(float y) const noexcept
{
    const float norm = juce::jlimit(0.0f, 0.999f, y / juce::jmax(1.0f, static_cast<float>(getHeight())));
    return juce::jlimit(0, 2, static_cast<int>(norm * 3.0f));
}

void ThreeWayLeverSwitch::setPosition(int idx, bool completeGesture)
{
    const int clamped = juce::jlimit(0, 2, idx);
    if (clamped == selectedIndex)
        return;

    selectedIndex = clamped;
    if (completeGesture)
        attachment.setValueAsCompleteGesture(static_cast<float>(clamped));
    else
        attachment.setValueAsPartOfGesture(static_cast<float>(clamped));
    repaint();
}

void ThreeWayLeverSwitch::mouseDown(const juce::MouseEvent& event)
{
    attachment.beginGesture();
    setPosition(indexFromY(event.position.y), false);
}

void ThreeWayLeverSwitch::mouseDrag(const juce::MouseEvent& event)
{
    setPosition(indexFromY(event.position.y), false);
}

void ThreeWayLeverSwitch::mouseUp(const juce::MouseEvent&)
{
    attachment.endGesture();
}

void ThreeWayLeverSwitch::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (std::abs(wheel.deltaY) < 0.01f)
        return;

    const int delta = (wheel.deltaY > 0.0f) ? -1 : 1;
    setPosition(selectedIndex + delta, true);
}

void ThreeWayLeverSwitch::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float corner = 5.0f * uiScale;

    g.setColour(donkey::palette::kSurface);
    g.fillRoundedRectangle(bounds, corner);
    g.setColour(donkey::palette::kHairline);
    g.drawRoundedRectangle(bounds.reduced(0.5f), corner, 1.0f * uiScale);

    // Vertical lever channel on the left
    const float slotW = 14.0f * uiScale;
    const float slotPadY = 11.0f * uiScale;
    const float slotX = 9.0f * uiScale;
    const float slotH = bounds.getHeight() - slotPadY * 2.0f;
    const juce::Rectangle<float> slotRect(slotX, slotPadY, slotW, slotH);

    g.setColour(donkey::palette::kSurfaceDeep);
    g.fillRoundedRectangle(slotRect, slotW * 0.5f);
    g.setColour(donkey::palette::kHairline);
    g.drawRoundedRectangle(slotRect, slotW * 0.5f, 1.0f * uiScale);

    const float rowCenters[3] = {
        bounds.getHeight() * 0.21f,
        bounds.getHeight() * 0.50f,
        bounds.getHeight() * 0.79f
    };

    // Subtle detent dots in channel
    const float detentD = 3.0f * uiScale;
    g.setColour(donkey::palette::kHairline.brighter(0.35f));
    for (float cy : rowCenters)
        g.fillEllipse(slotRect.getCentreX() - detentD * 0.5f, cy - detentD * 0.5f, detentD, detentD);

    // Active accent color by position: FAST = Orange, OFF = Muted White, SLOW = Electric Blue
    const juce::Colour activeCol = (selectedIndex == 0) ? donkey::palette::kSignalOrange
                                 : (selectedIndex == 2) ? donkey::palette::kElectricBlue
                                                        : donkey::palette::kMutedText;

    // Flat 2D lever handle + horizontal stem pointing to selected option
    const float leverCy = rowCenters[selectedIndex];
    const float stemW = 10.0f * uiScale;
    const float stemH = 3.0f * uiScale;
    g.setColour(activeCol);
    g.fillRoundedRectangle(slotRect.getCentreX(), leverCy - stemH * 0.5f, stemW, stemH, stemH * 0.5f);

    const float knobD = 11.0f * uiScale;
    g.setColour(activeCol);
    g.fillEllipse(slotRect.getCentreX() - knobD * 0.5f, leverCy - knobD * 0.5f, knobD, knobD);
    g.setColour(donkey::palette::kBgStudio);
    g.drawEllipse(slotRect.getCentreX() - knobD * 0.5f, leverCy - knobD * 0.5f, knobD, knobD, 1.0f * uiScale);

    // Labels: FAST, OFF, SLOW
    static constexpr const char* kLabels[3] = { "FAST", "OFF", "SLOW" };
    const float labelX = slotRect.getRight() + 8.0f * uiScale;
    const float labelW = bounds.getRight() - labelX - 5.0f * uiScale;
    const float rowH = bounds.getHeight() * 0.28f;

    for (int i = 0; i < 3; ++i)
    {
        const bool isSelected = (i == selectedIndex);
        g.setColour(isSelected ? (i == 1 ? donkey::palette::kPureWhite : activeCol) : donkey::palette::kMutedText);
        g.setFont(lookAndFeel.makeUiFont(juce::jmax(8.0f, 9.5f * uiScale), isSelected, 0.12f));
        g.drawText(kLabels[i],
                   juce::roundToInt(labelX),
                   juce::roundToInt(rowCenters[i] - rowH * 0.5f),
                   juce::roundToInt(labelW),
                   juce::roundToInt(rowH),
                   juce::Justification::centredLeft);
    }
}

CreditsOverlayComponent::CreditsOverlayComponent(const juce::Image& logo, const DonKeyLookAndFeel& lnf)
    : logoImage(logo), lookAndFeel(lnf)
{
    closeButton.setColour(juce::TextButton::buttonColourId, donkey::palette::kSurface);
    closeButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kPureWhite);
    closeButton.onClick = [this]
    {
        if (onClose)
            onClose();
    };
    addAndMakeVisible(closeButton);
}

void CreditsOverlayComponent::setUiScale(float scale)
{
    uiScale = juce::jmax(0.5f, scale);
    resized();
    repaint();
}

juce::Rectangle<float> CreditsOverlayComponent::getCardBounds() const
{
    const float cardW = 520.0f * uiScale;
    const float cardH = 252.0f * uiScale;
    return juce::Rectangle<float>((static_cast<float>(getWidth()) - cardW) * 0.5f,
                                  (static_cast<float>(getHeight()) - cardH) * 0.5f,
                                  cardW, cardH);
}

void CreditsOverlayComponent::paint(juce::Graphics& g)
{
    g.fillAll(donkey::palette::kBgStudio.withAlpha(0.84f));

    const auto card = getCardBounds();
    const float corner = 8.0f * uiScale;

    g.setColour(donkey::palette::kBgPanel);
    g.fillRoundedRectangle(card, corner);
    g.setColour(donkey::palette::kHairline);
    g.drawRoundedRectangle(card, corner, 1.0f * uiScale);

    // Subtle 2px top accent line
    juce::ColourGradient accentGrad(donkey::palette::kSignalOrange, card.getX(), card.getY(),
                                    donkey::palette::kElectricBlue, card.getRight(), card.getY(), false);
    g.setGradientFill(accentGrad);
    g.fillRect(card.getX() + 20.0f * uiScale, card.getY() + 1.0f * uiScale,
               card.getWidth() - 40.0f * uiScale, 2.0f * uiScale);

    // Ample negative space around the official 2D logo
    const float pad = 28.0f * uiScale;
    const float logoSize = 148.0f * uiScale;
    const juce::Rectangle<float> logoRect(card.getX() + pad,
                                          card.getY() + (card.getHeight() - logoSize) * 0.5f,
                                          logoSize, logoSize);
    if (logoImage.isValid())
        g.drawImage(logoImage, logoRect, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);

    const float textX = logoRect.getRight() + 24.0f * uiScale;
    const float textW = card.getRight() - pad - textX;
    float curY = card.getY() + 30.0f * uiScale;

    g.setColour(donkey::palette::kPureWhite);
    g.setFont(lookAndFeel.makeTitleFont(19.0f * uiScale, 0.04f));
    g.drawText("Don - key Opto comp", juce::roundToInt(textX), juce::roundToInt(curY),
               juce::roundToInt(textW), juce::roundToInt(24.0f * uiScale),
               juce::Justification::centredLeft);
    curY += 24.0f * uiScale;

    g.setColour(donkey::palette::kElectricBlue);
    g.setFont(lookAndFeel.makeUiFont(10.0f * uiScale, true, 0.16f));
    g.drawText("OPTICAL LEVELING AMPLIFIER  |  V1.0.0", juce::roundToInt(textX), juce::roundToInt(curY),
               juce::roundToInt(textW), juce::roundToInt(16.0f * uiScale),
               juce::Justification::centredLeft);
    curY += 26.0f * uiScale;

    g.setColour(donkey::palette::kPureWhite);
    g.setFont(lookAndFeel.makeUiFont(12.5f * uiScale, true, 0.02f));
    g.drawText("Manuel J. Camargo P.", juce::roundToInt(textX), juce::roundToInt(curY),
               juce::roundToInt(textW), juce::roundToInt(18.0f * uiScale),
               juce::Justification::centredLeft);
    curY += 18.0f * uiScale;

    g.setColour(donkey::palette::kSignalOrange);
    g.setFont(lookAndFeel.makeUiFont(11.0f * uiScale, true, 0.14f));
    g.drawText("DON - KEY AUDIO", juce::roundToInt(textX), juce::roundToInt(curY),
               juce::roundToInt(textW), juce::roundToInt(16.0f * uiScale),
               juce::Justification::centredLeft);
    curY += 26.0f * uiScale;

    g.setColour(donkey::palette::kMutedText);
    g.setFont(lookAndFeel.makeUiFont(11.0f * uiScale, false, 0.01f));
    g.drawFittedText("DSP: Celda optica T4B, etapa de tubos 12AX7A / 12BH7, filtro sidechain R37 y autocalibracion.",
                     juce::roundToInt(textX), juce::roundToInt(curY),
                     juce::roundToInt(textW), juce::roundToInt(36.0f * uiScale),
                     juce::Justification::topLeft, 3);
    curY += 40.0f * uiScale;

    g.setColour(donkey::palette::kMutedText.withAlpha(0.75f));
    g.setFont(lookAndFeel.makeUiFont(10.0f * uiScale, false, 0.08f));
    g.drawText("JUCE 9.0.7  |  VST3 / STANDALONE", juce::roundToInt(textX), juce::roundToInt(curY),
               juce::roundToInt(textW), juce::roundToInt(16.0f * uiScale),
               juce::Justification::centredLeft);
}

void CreditsOverlayComponent::resized()
{
    const auto card = getCardBounds();
    const float btnW = 92.0f * uiScale;
    const float btnH = 26.0f * uiScale;
    const float pad = 20.0f * uiScale;
    closeButton.setBounds(juce::roundToInt(card.getRight() - pad - btnW),
                          juce::roundToInt(card.getBottom() - pad - btnH),
                          juce::roundToInt(btnW),
                          juce::roundToInt(btnH));
}

void CreditsOverlayComponent::mouseUp(const juce::MouseEvent& event)
{
    if (!getCardBounds().contains(event.position) && onClose)
        onClose();
}

LA2AAudioProcessorEditor::LA2AAudioProcessorEditor(LA2AAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      logoImage(loadOfficialDonKeyLogo()),
      vuMeter(lookAndFeel),
      creditsOverlay(logoImage, lookAndFeel)
{
    const int initialWidth = audioProcessor.getEditorWidth();
    const int initialHeight = audioProcessor.getEditorHeight();

    setResizable(true, true);
    setResizeLimits(574, 252, 1968, 864);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));

    auto setupKnob = [this](juce::Slider& s, juce::Label& l, bool isLarge)
    {
        s.getProperties().set("isLargeKnob", isLarge);
        s.setLookAndFeel(&lookAndFeel);
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, isLarge ? 64 : 50, 18);
        s.setColour(juce::Slider::textBoxTextColourId, donkey::palette::kPureWhite);
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s.setColour(juce::Slider::textBoxBackgroundColourId, donkey::palette::kSurface);
        addAndMakeVisible(s);

        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, isLarge ? donkey::palette::kPureWhite : donkey::palette::kElectricBlue);
        addAndMakeVisible(l);
    };

    setupKnob(gainSlider, gainLabel, true);
    setupKnob(peakReductionSlider, peakRedLabel, true);

    meterToggleButton.setLookAndFeel(&lookAndFeel);
    meterToggleButton.setColour(juce::TextButton::buttonColourId, donkey::palette::kSurface);
    meterToggleButton.onClick = [this]
    {
        if (meterAttachment != nullptr)
        {
            const auto* meterParam = audioProcessor.getAPVTS().getRawParameterValue("meter_mode");
            const int cur = meterParam != nullptr ? juce::jlimit(0, 1, juce::roundToInt(meterParam->load())) : 0;
            const int next = (cur == 0) ? 1 : 0;
            meterAttachment->setValueAsCompleteGesture(static_cast<float>(next));
        }
    };
    addAndMakeVisible(meterToggleButton);

    meterLabel.setJustificationType(juce::Justification::centred);
    meterLabel.setColour(juce::Label::textColourId, donkey::palette::kElectricBlue);
    addAndMakeVisible(meterLabel);

    bypassButton.getProperties().set("isPowerToggle", true);
    bypassButton.setLookAndFeel(&lookAndFeel);
    addAndMakeVisible(bypassButton);

    uiModeButton.setLookAndFeel(&lookAndFeel);
    uiModeButton.setColour(juce::TextButton::buttonColourId, donkey::palette::kSurface);
    uiModeButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kPureWhite);
    uiModeButton.onClick = [this]
    {
        isAutoView = !isAutoView;
        if (auto* param = audioProcessor.getAPVTS().getParameter("ui_mode"))
            param->setValueNotifyingHost(isAutoView ? 1.0f : 0.0f);
        updateUiModeVisibility();
    };
    addAndMakeVisible(uiModeButton);

    creditsButton.setLookAndFeel(&lookAndFeel);
    creditsButton.setColour(juce::TextButton::buttonColourId, donkey::palette::kSurface);
    creditsButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kElectricBlue);
    creditsButton.onClick = [this]
    {
        creditsOverlay.setVisible(true);
        creditsOverlay.toFront(true);
    };
    addAndMakeVisible(creditsButton);

    auto setupPresetBtn = [this](juce::TextButton& btn, la2a::AutoPreset preset)
    {
        btn.setLookAndFeel(&lookAndFeel);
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

    analyzeButton.setLookAndFeel(&lookAndFeel);
    analyzeButton.getProperties().set("accentBorder", true);
    analyzeButton.setColour(juce::TextButton::buttonColourId, donkey::palette::kAccentEmerald);
    analyzeButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kBgStudio);
    analyzeButton.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("auto_analyze"))
        {
            const bool currentlyAnalyzing = param->getValue() >= 0.5f;
            param->setValueNotifyingHost(currentlyAnalyzing ? 0.0f : 1.0f);
        }
    };
    addAndMakeVisible(analyzeButton);

    autoLevelButton.setLookAndFeel(&lookAndFeel);
    addAndMakeVisible(autoLevelButton);

    autoStatusLabel.setJustificationType(juce::Justification::centred);
    autoStatusLabel.setColour(juce::Label::textColourId, donkey::palette::kPureWhite);
    autoStatusLabel.setColour(juce::Label::backgroundColourId, donkey::palette::kBgPanel);
    autoStatusLabel.setText("Listo: selecciona preset y pulsa Analizar", juce::dontSendNotification);
    addAndMakeVisible(autoStatusLabel);

    autoReadoutLabel.setJustificationType(juce::Justification::centred);
    autoReadoutLabel.setColour(juce::Label::textColourId, donkey::palette::kElectricBlue);
    addAndMakeVisible(autoReadoutLabel);

    addAndMakeVisible(vuMeter);

    creditsOverlay.setLookAndFeel(&lookAndFeel);
    creditsOverlay.onClose = [this] { creditsOverlay.setVisible(false); };
    addChildComponent(creditsOverlay);

    auto& apvts = audioProcessor.getAPVTS();

    if (auto* atkParam = apvts.getParameter("attack_speed"))
    {
        attackSwitch = std::make_unique<ThreeWayLeverSwitch>(*atkParam, lookAndFeel);
        addAndMakeVisible(*attackSwitch);
    }
    attackLabel.setJustificationType(juce::Justification::centred);
    attackLabel.setColour(juce::Label::textColourId, donkey::palette::kElectricBlue);
    addAndMakeVisible(attackLabel);

    if (auto* relParam = apvts.getParameter("release_speed"))
    {
        releaseSwitch = std::make_unique<ThreeWayLeverSwitch>(*relParam, lookAndFeel);
        addAndMakeVisible(*releaseSwitch);
    }
    releaseLabel.setJustificationType(juce::Justification::centred);
    releaseLabel.setColour(juce::Label::textColourId, donkey::palette::kElectricBlue);
    addAndMakeVisible(releaseLabel);

    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "gain", gainSlider);
    peakRedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "peak_reduction", peakReductionSlider);
    if (auto* meterParam = apvts.getParameter("meter_mode"))
    {
        meterAttachment = std::make_unique<juce::ParameterAttachment>(*meterParam, [this](float val)
        {
            updateMeterButtonState(juce::jlimit(0, 1, juce::roundToInt(val)));
        });
        meterAttachment->sendInitialUpdate();
    }
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bypass", bypassButton);
    autoLevelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "auto_level", autoLevelButton);

    if (const auto* uiParam = apvts.getRawParameterValue("ui_mode"))
        isAutoView = uiParam->load() >= 0.5f;

    setSize(initialWidth, initialHeight);

    updateAutoPresetButtons();
    updateUiModeVisibility();
    isInitializing = false;
    startTimerHz(30);
}

LA2AAudioProcessorEditor::~LA2AAudioProcessorEditor()
{
    stopTimer();
    gainSlider.setLookAndFeel(nullptr);
    peakReductionSlider.setLookAndFeel(nullptr);
    meterToggleButton.setLookAndFeel(nullptr);
    bypassButton.setLookAndFeel(nullptr);
    uiModeButton.setLookAndFeel(nullptr);
    creditsButton.setLookAndFeel(nullptr);
    presetVozBtn.setLookAndFeel(nullptr);
    presetPercBtn.setLookAndFeel(nullptr);
    presetOtrosBtn.setLookAndFeel(nullptr);
    analyzeButton.setLookAndFeel(nullptr);
    autoLevelButton.setLookAndFeel(nullptr);
    creditsOverlay.setLookAndFeel(nullptr);
}

float LA2AAudioProcessorEditor::getUiScale() const noexcept
{
    return juce::jmax(0.5f, juce::jmin(static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth),
                                       static_cast<float>(getHeight()) / static_cast<float>(kBaseHeight)));
}

juce::Point<float> LA2AAudioProcessorEditor::getUiOrigin(float scale) const noexcept
{
    const float usedW = static_cast<float>(kBaseWidth) * scale;
    const float usedH = static_cast<float>(kBaseHeight) * scale;
    return { (static_cast<float>(getWidth()) - usedW) * 0.5f,
             (static_cast<float>(getHeight()) - usedH) * 0.5f };
}

juce::Rectangle<int> LA2AAudioProcessorEditor::scaledRect(float x, float y, float w, float h,
                                                          float scale, juce::Point<float> origin) const noexcept
{
    return { juce::roundToInt(origin.x + x * scale),
             juce::roundToInt(origin.y + y * scale),
             juce::roundToInt(w * scale),
             juce::roundToInt(h * scale) };
}

void LA2AAudioProcessorEditor::updateUiModeVisibility()
{
    uiModeButton.setButtonText(isAutoView ? "CLASSIC VIEW" : "AUTO VIEW");
    uiModeButton.getProperties().set("accentBorder", isAutoView);
    uiModeButton.setColour(juce::TextButton::buttonColourId,
                           isAutoView ? donkey::palette::kSignalOrange.withAlpha(0.18f) : donkey::palette::kSurface);
    uiModeButton.setColour(juce::TextButton::textColourOffId,
                           isAutoView ? donkey::palette::kSignalOrange : donkey::palette::kPureWhite);

    gainSlider.setVisible(!isAutoView);
    gainLabel.setVisible(!isAutoView);
    peakReductionSlider.setVisible(!isAutoView);
    peakRedLabel.setVisible(!isAutoView);
    attackLabel.setVisible(!isAutoView);
    if (attackSwitch != nullptr)
        attackSwitch->setVisible(!isAutoView);
    releaseLabel.setVisible(!isAutoView);
    if (releaseSwitch != nullptr)
        releaseSwitch->setVisible(!isAutoView);
    meterToggleButton.setVisible(!isAutoView);
    meterLabel.setVisible(!isAutoView);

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

void LA2AAudioProcessorEditor::updateMeterButtonState(int modeIndex)
{
    const bool isLevel = (modeIndex != 0);
    meterToggleButton.setButtonText(isLevel ? "LEVEL" : "GR");
    meterToggleButton.getProperties().set("accentBorder", !isLevel);
    meterToggleButton.setColour(juce::TextButton::buttonColourId, donkey::palette::kSurface);
    meterToggleButton.setColour(juce::TextButton::textColourOffId,
                                isLevel ? donkey::palette::kElectricBlue : donkey::palette::kSignalOrange);
    meterToggleButton.repaint();
}

void LA2AAudioProcessorEditor::updateAutoPresetButtons()
{
    const auto* presetParam = audioProcessor.getAPVTS().getRawParameterValue("auto_preset");
    const int idx = presetParam != nullptr ? juce::jlimit(0, 2, static_cast<int>(std::round(presetParam->load()))) : 0;

    auto styleBtn = [](juce::TextButton& b, bool active)
    {
        b.getProperties().set("accentBorder", active);
        b.setColour(juce::TextButton::buttonColourId,
                    active ? donkey::palette::kSignalOrange.withAlpha(0.18f) : donkey::palette::kSurface);
        b.setColour(juce::TextButton::textColourOffId,
                    active ? donkey::palette::kPureWhite : donkey::palette::kMutedText);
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

    const int modeIdx = meterParam != nullptr ? juce::jlimit(0, 1, juce::roundToInt(meterParam->load())) : 0;
    const bool bypassed = bypassParam != nullptr && bypassParam->load() >= 0.5f;
    const bool analyzing = analyzeParam != nullptr && analyzeParam->load() >= 0.5f;
    const bool autoLevel = autoLevelParam != nullptr && autoLevelParam->load() >= 0.5f;
    const int presetIdx = presetParam != nullptr ? juce::jlimit(0, 2, static_cast<int>(std::round(presetParam->load()))) : 0;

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
            analyzeButton.setColour(juce::TextButton::buttonColourId, donkey::palette::kAccentRose);
            analyzeButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kBgStudio);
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
            analyzeButton.setColour(juce::TextButton::buttonColourId, donkey::palette::kAccentEmerald);
            analyzeButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kBgStudio);
            if (status == static_cast<int>(la2a::AutoCalibrator::Status::Done))
                autoStatusLabel.setText("Calibrado! Objetivo -" + juce::String(targetGr, 0) + " dB GR  |  Actual: -"
                                            + juce::String(currentGr, 1) + " dB",
                                        juce::dontSendNotification);
            else
                autoStatusLabel.setText("Objetivo: -" + juce::String(targetGr, 0) + " dB GR  |  GR Actual: -"
                                            + juce::String(currentGr, 1) + " dB",
                                        juce::dontSendNotification);
        }

        autoReadoutLabel.setText("PEAK RED: " + juce::String(peakVal, 1)
                                     + "   |   GAIN: " + juce::String(gainVal, 1)
                                     + (autoLevel ? " (AUTO)" : ""),
                                 juce::dontSendNotification);
    }

    vuMeter.setValues(audioProcessor.getGainReductionDb(),
                      audioProcessor.getOutputLevelDb(),
                      isAutoView ? VUMeterComponent::MeterMode::GainReduction
                                 : static_cast<VUMeterComponent::MeterMode>(modeIdx),
                      bypassed);
}

void LA2AAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Main body (#151A24 Slate Navy)
    g.fillAll(donkey::palette::kBgPanel);

    const float scale = getUiScale();
    const auto origin = getUiOrigin(scale);

    // Top bar (#0D1017 deep black + 1px #2B3548 border)
    const float headerBottom = origin.y + 76.0f * scale;
    g.setColour(donkey::palette::kBgStudio);
    g.fillRect(0.0f, 0.0f, static_cast<float>(getWidth()), headerBottom);
    g.setColour(donkey::palette::kHairline);
    g.fillRect(0.0f, headerBottom, static_cast<float>(getWidth()), juce::jmax(1.0f, scale));

    g.saveState();
    g.addTransform(juce::AffineTransform::scale(scale).translated(origin.x, origin.y));

    // Official flat 2D Don-Key Audio logo with generous negative space
    if (logoImage.isValid())
    {
        const juce::Rectangle<float> logoRect(26.0f, 7.0f, 64.0f, 64.0f);
        g.drawImage(logoImage, logoRect, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    }

    // Header title (#F1F5F9) & author subtitle ("By Manuel Camargo" in #F97316) matching Don - Key EQ
    g.setColour(donkey::palette::kPureWhite);
    g.setFont(lookAndFeel.makeTitleFont(18.0f, 0.02f));
    g.drawText(isAutoView ? "Don - key Opto comp  [AUTO]" : "Don - key Opto comp",
               98, 17, 360, 22, juce::Justification::centredLeft);

    g.setColour(donkey::palette::kSignalOrange);
    g.setFont(lookAndFeel.makeUiFont(11.0f, true, 0.04f));
    g.drawText("By Manuel Camargo",
               98, 41, 360, 15, juce::Justification::centredLeft);

    g.restoreState();
}

void LA2AAudioProcessorEditor::resized()
{
    if (!isInitializing && getWidth() > 0 && getHeight() > 0)
        audioProcessor.setEditorSize(getWidth(), getHeight());

    const float scale = getUiScale();
    const auto origin = getUiOrigin(scale);
    lookAndFeel.setUiScale(scale);

    auto scaleUiLabel = [this, scale](juce::Label& l, float baseSize, bool semiBold, float tracking)
    {
        l.setFont(lookAndFeel.makeUiFont(juce::jmax(8.5f, baseSize * scale), semiBold, tracking));
    };

    scaleUiLabel(gainLabel, 11.5f, true, 0.16f);
    scaleUiLabel(peakRedLabel, 11.5f, true, 0.16f);
    scaleUiLabel(attackLabel, 10.0f, true, 0.16f);
    scaleUiLabel(releaseLabel, 10.0f, true, 0.16f);
    scaleUiLabel(meterLabel, 10.0f, true, 0.16f);
    scaleUiLabel(autoStatusLabel, 11.5f, false, 0.02f);
    scaleUiLabel(autoReadoutLabel, 10.5f, true, 0.12f);

    const int largeBoxW = juce::roundToInt(64.0f * scale);
    const int boxH = juce::roundToInt(19.0f * scale);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, largeBoxW, boxH);
    peakReductionSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, largeBoxW, boxH);

    uiModeButton.setBounds(scaledRect(486, 24, 110, 28, scale, origin));
    creditsButton.setBounds(scaledRect(606, 24, 90, 28, scale, origin));
    bypassButton.setBounds(scaledRect(706, 24, 86, 28, scale, origin));

    if (!isAutoView)
    {
        gainLabel.setBounds(scaledRect(34, 102, 136, 18, scale, origin));
        gainSlider.setBounds(scaledRect(34, 124, 136, 174, scale, origin));

        attackLabel.setBounds(scaledRect(186, 114, 78, 18, scale, origin));
        if (attackSwitch != nullptr)
        {
            attackSwitch->setUiScale(scale);
            attackSwitch->setBounds(scaledRect(186, 138, 78, 102, scale, origin));
        }

        vuMeter.setBounds(scaledRect(282, 100, 256, 152, scale, origin));

        releaseLabel.setBounds(scaledRect(556, 114, 78, 18, scale, origin));
        if (releaseSwitch != nullptr)
        {
            releaseSwitch->setUiScale(scale);
            releaseSwitch->setBounds(scaledRect(556, 138, 78, 102, scale, origin));
        }

        peakRedLabel.setBounds(scaledRect(650, 102, 136, 18, scale, origin));
        peakReductionSlider.setBounds(scaledRect(650, 124, 136, 174, scale, origin));

        meterLabel.setBounds(scaledRect(356, 266, 108, 16, scale, origin));
        meterToggleButton.setBounds(scaledRect(356, 286, 108, 28, scale, origin));
    }
    else
    {
        presetVozBtn.setBounds(scaledRect(40, 104, 138, 58, scale, origin));
        presetPercBtn.setBounds(scaledRect(188, 104, 138, 58, scale, origin));
        presetOtrosBtn.setBounds(scaledRect(336, 104, 138, 58, scale, origin));

        analyzeButton.setBounds(scaledRect(40, 180, 286, 44, scale, origin));
        autoLevelButton.setBounds(scaledRect(338, 180, 136, 44, scale, origin));

        autoStatusLabel.setBounds(scaledRect(40, 242, 434, 38, scale, origin));
        autoReadoutLabel.setBounds(scaledRect(40, 290, 434, 28, scale, origin));

        vuMeter.setBounds(scaledRect(506, 124, 274, 168, scale, origin));
    }

    creditsOverlay.setBounds(getLocalBounds());
    creditsOverlay.setUiScale(scale);
}
