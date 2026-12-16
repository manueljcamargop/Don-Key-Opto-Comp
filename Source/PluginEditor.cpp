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

void drawRealisticRackButton(juce::Graphics& g, juce::Rectangle<float> bounds,
                             float corner, float uiScale,
                             bool highlighted, bool down)
{
    g.setColour(donkey::palette::kPanelInset);
    g.fillRoundedRectangle(bounds, corner);

    const auto inner = bounds.reduced(1.3f * uiScale);
    const float innerCorner = juce::jmax(1.0f, corner - 1.0f * uiScale);

    auto topCol = donkey::palette::kButtonSurface.brighter(0.10f);
    auto botCol = donkey::palette::kReadoutBg;
    if (down)
    {
        topCol = donkey::palette::kReadoutBg;
        botCol = donkey::palette::kBgCanvas;
    }
    else if (highlighted)
    {
        topCol = topCol.brighter(0.12f);
        botCol = donkey::palette::kButtonSurface;
    }

    juce::ColourGradient grad(topCol, inner.getCentreX(), inner.getY(),
                              botCol, inner.getCentreX(), inner.getBottom(), false);
    grad.addColour(0.55, donkey::palette::kButtonSurface);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(inner, innerCorner);

    g.setColour(donkey::palette::kBorderDivider);
    g.drawRoundedRectangle(inner, innerCorner, 1.0f * uiScale);

    // Subtle top metallic reflection
    g.setColour(donkey::palette::kTextPrimary.withAlpha(0.12f));
    g.drawHorizontalLine(juce::roundToInt(inner.getY() + 1.2f * uiScale),
                         inner.getX() + 4.0f * uiScale,
                         inner.getRight() - 4.0f * uiScale);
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

    setColour(juce::PopupMenu::backgroundColourId, donkey::palette::kPanelInset);
    setColour(juce::PopupMenu::textColourId, donkey::palette::kTextPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, donkey::palette::kIndicatorAccent.withAlpha(0.28f));
    setColour(juce::PopupMenu::highlightedTextColourId, donkey::palette::kTextPrimary);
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
    const float pad = 6.0f * uiScale;
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(pad);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Scale markings around knob: endpoints accent, center 12 o'clock warm gold, others text primary
    const int numTicks = isLarge ? 11 : 9;
    const float tickInner = radius - 1.5f * uiScale;
    const float tickOuter = radius + 4.0f * uiScale;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        const bool isEndpoint = (i == 0 || i == numTicks - 1);
        const bool isCenter = (i == numTicks / 2);

        const auto tickCol = isEndpoint ? donkey::palette::kIndicatorAccent
                                        : (isCenter ? donkey::palette::kVuBgLight
                                                    : donkey::palette::kTextPrimary.withAlpha(0.80f));
        const float strokeW = (isLarge ? ((isEndpoint || isCenter) ? 2.1f : 1.4f) : 1.3f) * uiScale;
        g.setColour(tickCol);
        g.drawLine(cx + std::cos(a) * tickInner, cy + std::sin(a) * tickInner,
                   cx + std::cos(a) * tickOuter, cy + std::sin(a) * tickOuter,
                   strokeW);
    }

    const float knobR = radius * 0.80f;

    // Soft shadow onto chassis
    g.setColour(donkey::palette::kChassisDarkEdge.withAlpha(0.68f));
    g.fillEllipse(cx - knobR + 2.5f * uiScale, cy - knobR + 5.0f * uiScale, knobR * 2.0f, knobR * 2.0f);

    // Fluted / ribbed black skirt (--knob-body #1a1a1a)
    const int flutes = isLarge ? 12 : 10;
    const float fluteDepth = (isLarge ? 2.2f : 1.4f) * uiScale;
    const int steps = flutes * 8;
    juce::Path skirtPath;
    for (int i = 0; i <= steps; ++i)
    {
        const float theta = angle + (static_cast<float>(i) / static_cast<float>(steps)) * juce::MathConstants<float>::twoPi;
        const float wave = 0.5f + 0.5f * std::cos(static_cast<float>(flutes) * (theta - angle));
        const float r = knobR - fluteDepth * (1.0f - wave);
        const float px = cx + std::cos(theta) * r;
        const float py = cy + std::sin(theta) * r;
        if (i == 0)
            skirtPath.startNewSubPath(px, py);
        else
            skirtPath.lineTo(px, py);
    }
    skirtPath.closeSubPath();

    juce::ColourGradient skirtGrad(donkey::palette::kKnobCap, cx - knobR * 0.4f, cy - knobR * 0.5f,
                                   donkey::palette::kBgCanvas, cx + knobR * 0.6f, cy + knobR * 0.6f, true);
    g.setGradientFill(skirtGrad);
    g.fillPath(skirtPath);
    g.setColour(donkey::palette::kBorderDivider);
    g.strokePath(skirtPath, juce::PathStrokeType(1.1f * uiScale));

    // Knob body dome (--knob-body #1a1a1a)
    const float bodyR = knobR * 0.84f;
    juce::ColourGradient bodyGrad(donkey::palette::kKnobCap, cx - bodyR * 0.4f, cy - bodyR * 0.4f,
                                  donkey::palette::kKnobBody, cx + bodyR * 0.6f, cy + bodyR * 0.6f, true);
    g.setGradientFill(bodyGrad);
    g.fillEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    // Satin cap (--knob-cap #262626)
    const float capR = bodyR * 0.78f;
    juce::ColourGradient capGrad(donkey::palette::kKnobCap.brighter(0.12f), cx - capR * 0.35f, cy - capR * 0.35f,
                                 donkey::palette::kKnobBody, cx + capR * 0.55f, cy + capR * 0.55f, true);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    g.setColour(donkey::palette::kTextPrimary.withAlpha(0.10f));
    juce::Path topSpec;
    topSpec.addCentredArc(cx, cy, capR * 0.92f, capR * 0.92f, 0.0f,
                          -juce::MathConstants<float>::pi * 0.35f,
                          juce::MathConstants<float>::pi * 0.35f, true);
    g.strokePath(topSpec, juce::PathStrokeType(1.0f * uiScale));

    // Machined center insert on large knobs
    if (isLarge)
    {
        const float centerR = capR * 0.42f;
        juce::ColourGradient cenGrad(donkey::palette::kButtonSurface.brighter(0.18f), cx - centerR, cy - centerR,
                                     donkey::palette::kKnobBody, cx + centerR, cy + centerR, false);
        g.setGradientFill(cenGrad);
        g.fillEllipse(cx - centerR, cy - centerR, centerR * 2.0f, centerR * 2.0f);
        g.setColour(donkey::palette::kBorderDivider);
        g.drawEllipse(cx - centerR, cy - centerR, centerR * 2.0f, centerR * 2.0f, 0.9f * uiScale);
    }

    // Indicator pointer: --knob-indicator-main (#e8ecf0) with --knob-indicator-accent (#e07a3f) outer tip
    const float pAngle = angle - juce::MathConstants<float>::halfPi;
    const float pStart = isLarge ? capR * 0.46f : capR * 0.22f;
    const float pMid = bodyR * 0.72f;
    const float pEnd = bodyR * 0.94f;
    const float x1 = cx + std::cos(pAngle) * pStart;
    const float y1 = cy + std::sin(pAngle) * pStart;
    const float xm = cx + std::cos(pAngle) * pMid;
    const float ym = cy + std::sin(pAngle) * pMid;
    const float x2 = cx + std::cos(pAngle) * pEnd;
    const float y2 = cy + std::sin(pAngle) * pEnd;

    g.setColour(donkey::palette::kBgCanvas.withAlpha(0.85f));
    g.drawLine(x1 + 0.8f * uiScale, y1 + 1.0f * uiScale,
               x2 + 0.8f * uiScale, y2 + 1.0f * uiScale,
               (isLarge ? 3.4f : 2.5f) * uiScale);

    g.setColour(slider.isEnabled() ? donkey::palette::kIndicatorMain : donkey::palette::kTextSecondary);
    g.drawLine(x1, y1, xm, ym, (isLarge ? 2.8f : 2.1f) * uiScale);
    g.setColour(slider.isEnabled() ? donkey::palette::kIndicatorAccent : donkey::palette::kTextSecondary);
    g.drawLine(xm, ym, x2, y2, (isLarge ? 2.8f : 2.1f) * uiScale);
}

void DonKeyLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                             const juce::Colour&,
                                             bool shouldDrawButtonAsHighlighted,
                                             bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const float corner = 5.0f * uiScale;

    drawRealisticRackButton(g, bounds, corner, uiScale, shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);

    // Integrated LED bar for active states (1 = #e07a3f accent / #ff4d36, 2 = #f2c572 gold)
    const int ledMode = static_cast<int>(button.getProperties().getWithDefault("activeLed", 0));
    if (ledMode > 0)
    {
        const auto ledCol = (ledMode == 2) ? donkey::palette::kVuBgLight : donkey::palette::kIndicatorAccent;
        const auto inner = bounds.reduced(1.3f * uiScale);
        const float barW = juce::jmax(12.0f * uiScale, inner.getWidth() - 16.0f * uiScale);
        const float barX = inner.getCentreX() - barW * 0.5f;

        g.setColour(ledCol.withAlpha(0.32f));
        g.fillRoundedRectangle(barX - 2.0f * uiScale, inner.getY() + 1.8f * uiScale,
                               barW + 4.0f * uiScale, 4.6f * uiScale, 2.3f * uiScale);

        g.setColour(ledCol);
        g.fillRoundedRectangle(barX, inner.getY() + 2.6f * uiScale,
                               barW, 2.6f * uiScale, 1.3f * uiScale);
    }
}

void DonKeyLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                         bool shouldDrawButtonAsHighlighted,
                                         bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const float corner = 5.0f * uiScale;
    const bool isPower = button.getProperties().getWithDefault("isPowerToggle", false);
    const bool active = isPower ? !button.getToggleState() : button.getToggleState();
    const auto ledColor = isPower ? donkey::palette::kLedPowerOn : donkey::palette::kVuBgLight;

    drawRealisticRackButton(g, bounds, corner, uiScale, shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);

    const auto inner = bounds.reduced(1.3f * uiScale);
    const float ledR = juce::jlimit(3.0f, inner.getHeight() * 0.22f, 4.3f * uiScale);
    const float ledCx = inner.getX() + 13.0f * uiScale;
    const float ledCy = inner.getCentreY();

    g.setColour(donkey::palette::kReadoutBg);
    g.fillEllipse(ledCx - (ledR + 1.5f * uiScale), ledCy - (ledR + 1.5f * uiScale),
                  (ledR + 1.5f * uiScale) * 2.0f, (ledR + 1.5f * uiScale) * 2.0f);

    if (active)
    {
        g.setColour(ledColor.withAlpha(0.35f));
        g.fillEllipse(ledCx - (ledR + 3.2f * uiScale), ledCy - (ledR + 3.2f * uiScale),
                      (ledR + 3.2f * uiScale) * 2.0f, (ledR + 3.2f * uiScale) * 2.0f);
        g.setColour(ledColor);
    }
    else
    {
        g.setColour(juce::Colour(0xff2c1b18));
    }
    g.fillEllipse(ledCx - ledR, ledCy - ledR, ledR * 2.0f, ledR * 2.0f);

    const float textX = ledCx + ledR + 7.0f * uiScale;
    g.setColour(active ? donkey::palette::kTextPrimary : donkey::palette::kTextSecondary);
    g.setFont(makeUiFont(juce::jmax(8.5f, 11.0f * uiScale), true, 0.08f));
    g.drawFittedText(button.getButtonText(),
                     juce::Rectangle<int>(juce::roundToInt(textX), 0,
                                          juce::jmax(1, button.getWidth() - juce::roundToInt(textX + 5.0f * uiScale)),
                                          button.getHeight()),
                     juce::Justification::centredLeft, 1);
}

void DonKeyLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                     int, int, int, int, juce::ComboBox&)
{
    const auto bounds = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    drawRealisticRackButton(g, bounds, 4.5f * uiScale, uiScale, false, isButtonDown);

    const float arrowSize = 4.5f * uiScale;
    const float ax = static_cast<float>(width) - 13.0f * uiScale;
    const float ay = static_cast<float>(height) * 0.5f - arrowSize * 0.25f;
    juce::Path arrow;
    arrow.startNewSubPath(ax - arrowSize, ay);
    arrow.lineTo(ax, ay + arrowSize);
    arrow.lineTo(ax + arrowSize, ay);
    g.setColour(donkey::palette::kTextPrimary);
    g.strokePath(arrow, juce::PathStrokeType(1.5f * uiScale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Font DonKeyLookAndFeel::getTextButtonFont(juce::TextButton& button, int buttonHeight)
{
    const bool multiline = button.getButtonText().containsChar('\n');
    const float size = multiline ? static_cast<float>(buttonHeight) * 0.21f
                                 : juce::jmin(11.5f * uiScale, static_cast<float>(buttonHeight) * 0.43f);
    return makeUiFont(juce::jmax(8.5f, size), true, 0.07f);
}

juce::Font DonKeyLookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    return makeUiFont(juce::jmax(8.5f, static_cast<float>(box.getHeight()) * 0.43f), true, 0.06f);
}

juce::Font DonKeyLookAndFeel::getLabelFont(juce::Label& label)
{
    if (dynamic_cast<juce::Slider*>(label.getParentComponent()) != nullptr)
        return makeUiFont(juce::jmax(9.0f, 11.2f * uiScale), true, 0.04f);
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

    // Recessed bezel (--panel-inset #16202a with --border-divider)
    g.setColour(donkey::palette::kPanelInset);
    g.fillRoundedRectangle(bounds, corner);
    g.setColour(donkey::palette::kBorderDivider);
    g.drawRoundedRectangle(bounds.reduced(0.5f), corner, 1.4f * vuScale);

    const auto face = bounds.reduced(8.0f * vuScale);
    juce::ColourGradient faceGrad(
        isBypassed ? donkey::palette::kVuBgLight.withMultipliedSaturation(0.35f).darker(0.35f) : donkey::palette::kVuBgLight,
        face.getCentreX(), face.getY(),
        isBypassed ? donkey::palette::kVuBgShadow.withMultipliedSaturation(0.35f).darker(0.35f) : donkey::palette::kVuBgShadow,
        face.getCentreX(), face.getBottom(),
        false);
    g.setGradientFill(faceGrad);
    g.fillRoundedRectangle(face, 3.0f * vuScale);

    const float pivotX = face.getCentreX();
    const float pivotY = face.getBottom() + 18.0f * vuScale;
    const float arcRadius = face.getHeight() * 0.88f;
    const float startAngle = -juce::MathConstants<float>::pi * 0.27f;
    const float endAngle = juce::MathConstants<float>::pi * 0.27f;
    const float zeroAngle = startAngle + 0.72f * (endAngle - startAngle);

    juce::Path baseArc;
    baseArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, startAngle, zeroAngle, true);
    g.setColour(donkey::palette::kVuNeedle);
    g.strokePath(baseArc, juce::PathStrokeType(2.0f * vuScale));

    // Danger zone (--vu-danger #d93829)
    juce::Path hotArc;
    hotArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, zeroAngle, endAngle, true);
    g.setColour(donkey::palette::kVuDanger);
    g.strokePath(hotArc, juce::PathStrokeType(3.2f * vuScale));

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
        g.setColour(t.isHot ? donkey::palette::kVuDanger : donkey::palette::kVuNeedle);
        g.drawLine(tx1, ty1, tx2, ty2, 1.5f * vuScale);

        const float lx = pivotX + std::cos(a) * (arcRadius + 14.0f * vuScale);
        const float ly = pivotY + std::sin(a) * (arcRadius + 14.0f * vuScale);
        const float halfW = 14.0f * vuScale;
        const float halfH = 6.0f * vuScale;
        g.drawText(t.text,
                   juce::roundToInt(lx - halfW), juce::roundToInt(ly - halfH),
                   juce::roundToInt(halfW * 2.0f), juce::roundToInt(halfH * 2.0f),
                   juce::Justification::centred);
    }

    const juce::String modeStr = (currentMode == MeterMode::GainReduction) ? "GR" : "LEVEL";
    g.setColour(donkey::palette::kVuNeedle);
    g.setFont(lookAndFeel.makeUiFont(juce::jmax(8.5f, 12.5f * vuScale), true, 0.14f));
    g.drawText(modeStr, face.withTrimmedTop(face.getHeight() * 0.54f).toNearestInt(),
               juce::Justification::centredTop);

    const float needleAngle = startAngle + currentNeedleNorm * (endAngle - startAngle) - juce::MathConstants<float>::halfPi;
    const float nx = pivotX + std::cos(needleAngle) * (arcRadius + 4.0f * vuScale);
    const float ny = pivotY + std::sin(needleAngle) * (arcRadius + 4.0f * vuScale);
    g.setColour(donkey::palette::kVuNeedle);
    g.drawLine(pivotX, pivotY - 12.0f * vuScale, nx, ny, 2.0f * vuScale);

    // Subtle glass reflection in upper half
    const auto glassRect = face.withHeight(face.getHeight() * 0.48f);
    juce::ColourGradient glassGrad(juce::Colours::white.withAlpha(0.18f), glassRect.getCentreX(), glassRect.getY(),
                                   juce::Colours::white.withAlpha(0.0f), glassRect.getCentreX(), glassRect.getBottom(), false);
    g.setGradientFill(glassGrad);
    g.fillRoundedRectangle(glassRect, 3.0f * vuScale);

    g.setColour(donkey::palette::kPanelInset);
    g.fillRect(face.getX(), face.getBottom() - 9.0f * vuScale, face.getWidth(), 11.0f * vuScale);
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
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    drawRealisticRackButton(g, bounds, 5.0f * uiScale, uiScale, isMouseOver(), false);

    // Recessed lever slot (--readout-bg #11161d)
    const float slotW = 14.0f * uiScale;
    const float slotPadY = 12.0f * uiScale;
    const float slotX = 9.0f * uiScale;
    const float slotH = bounds.getHeight() - slotPadY * 2.0f;
    const juce::Rectangle<float> slotRect(slotX, slotPadY, slotW, slotH);

    g.setColour(donkey::palette::kReadoutBg);
    g.fillRoundedRectangle(slotRect, slotW * 0.5f);
    g.setColour(donkey::palette::kBorderDivider);
    g.drawRoundedRectangle(slotRect, slotW * 0.5f, 1.0f * uiScale);

    const float rowCenters[3] = {
        bounds.getHeight() * 0.21f,
        bounds.getHeight() * 0.50f,
        bounds.getHeight() * 0.79f
    };

    const float detentD = 3.0f * uiScale;
    g.setColour(donkey::palette::kBorderDivider);
    for (float cy : rowCenters)
        g.fillEllipse(slotRect.getCentreX() - detentD * 0.5f, cy - detentD * 0.5f, detentD, detentD);

    const juce::Colour activeCol = (selectedIndex == 0) ? donkey::palette::kIndicatorAccent
                                 : (selectedIndex == 2) ? donkey::palette::kVuBgLight
                                                        : donkey::palette::kIndicatorMain;

    // 3D toggle lever stem & anodized bat tip
    const float leverCy = rowCenters[selectedIndex];
    const float stemW = 10.0f * uiScale;
    const float stemH = 3.2f * uiScale;
    g.setColour(donkey::palette::kBorderDivider);
    g.fillRoundedRectangle(slotRect.getCentreX(), leverCy - stemH * 0.5f, stemW, stemH, stemH * 0.5f);

    const float knobD = 11.5f * uiScale;
    const float kx = slotRect.getCentreX() - knobD * 0.5f;
    const float ky = leverCy - knobD * 0.5f;
    juce::ColourGradient batGrad(donkey::palette::kKnobCap.brighter(0.20f), kx, ky,
                                 donkey::palette::kBgCanvas, kx + knobD, ky + knobD, true);
    g.setGradientFill(batGrad);
    g.fillEllipse(kx, ky, knobD, knobD);
    g.setColour(activeCol);
    g.drawEllipse(kx, ky, knobD, knobD, 1.3f * uiScale);

    const float innerDot = 4.2f * uiScale;
    g.setColour(activeCol);
    g.fillEllipse(slotRect.getCentreX() - innerDot * 0.5f, leverCy - innerDot * 0.5f, innerDot, innerDot);

    static constexpr const char* kLabels[3] = { "FAST", "OFF", "SLOW" };
    const float labelX = slotRect.getRight() + 8.0f * uiScale;
    const float labelW = bounds.getRight() - labelX - 5.0f * uiScale;
    const float rowH = bounds.getHeight() * 0.28f;

    for (int i = 0; i < 3; ++i)
    {
        const bool isSelected = (i == selectedIndex);
        g.setColour(isSelected ? activeCol : donkey::palette::kTextSecondary);
        g.setFont(lookAndFeel.makeUiFont(juce::jmax(8.0f, 9.5f * uiScale), isSelected, 0.11f));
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
    closeButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kTextPrimary);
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
    g.fillAll(donkey::palette::kBgCanvas.withAlpha(0.82f));

    const auto card = getCardBounds();
    const float corner = 8.0f * uiScale;

    drawRealisticRackButton(g, card, corner, uiScale, false, false);

    juce::ColourGradient accentGrad(donkey::palette::kIndicatorAccent, card.getX(), card.getY(),
                                    donkey::palette::kVuBgLight, card.getRight(), card.getY(), false);
    g.setGradientFill(accentGrad);
    g.fillRect(card.getX() + 20.0f * uiScale, card.getY() + 2.0f * uiScale,
               card.getWidth() - 40.0f * uiScale, 2.2f * uiScale);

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

    g.setColour(donkey::palette::kTextPrimary);
    g.setFont(lookAndFeel.makeTitleFont(19.0f * uiScale, 0.04f));
    g.drawText("Don - key Opto comp", juce::roundToInt(textX), juce::roundToInt(curY),
               juce::roundToInt(textW), juce::roundToInt(24.0f * uiScale),
               juce::Justification::centredLeft);
    curY += 24.0f * uiScale;

    g.setColour(donkey::palette::kTextSecondary);
    g.setFont(lookAndFeel.makeUiFont(10.0f * uiScale, true, 0.16f));
    g.drawText("OPTICAL LEVELING AMPLIFIER  |  V1.0.0", juce::roundToInt(textX), juce::roundToInt(curY),
               juce::roundToInt(textW), juce::roundToInt(16.0f * uiScale),
               juce::Justification::centredLeft);
    curY += 26.0f * uiScale;

    g.setColour(donkey::palette::kTextPrimary);
    g.setFont(lookAndFeel.makeUiFont(12.5f * uiScale, true, 0.02f));
    g.drawText("By Manuel Camargo", juce::roundToInt(textX), juce::roundToInt(curY),
               juce::roundToInt(textW), juce::roundToInt(18.0f * uiScale),
               juce::Justification::centredLeft);
    curY += 18.0f * uiScale;

    g.setColour(donkey::palette::kIndicatorAccent);
    g.setFont(lookAndFeel.makeUiFont(11.0f * uiScale, true, 0.14f));
    g.drawText("DON - KEY AUDIO", juce::roundToInt(textX), juce::roundToInt(curY),
               juce::roundToInt(textW), juce::roundToInt(16.0f * uiScale),
               juce::Justification::centredLeft);
    curY += 26.0f * uiScale;

    g.setColour(donkey::palette::kTextSecondary);
    g.setFont(lookAndFeel.makeUiFont(11.0f * uiScale, false, 0.01f));
    g.drawFittedText("DSP: Celda optica T4B (Fast/Off/Slow), etapa de tubos 12AX7A / 12BH7 y autocalibracion.",
                     juce::roundToInt(textX), juce::roundToInt(curY),
                     juce::roundToInt(textW), juce::roundToInt(36.0f * uiScale),
                     juce::Justification::topLeft, 3);
    curY += 40.0f * uiScale;

    g.setColour(donkey::palette::kTextSecondary.withAlpha(0.70f));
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
        s.setColour(juce::Slider::textBoxTextColourId, donkey::palette::kTextPrimary);
        s.setColour(juce::Slider::textBoxOutlineColourId, donkey::palette::kBorderDivider);
        s.setColour(juce::Slider::textBoxBackgroundColourId, donkey::palette::kReadoutBg);
        addAndMakeVisible(s);

        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, donkey::palette::kTextPrimary);
        addAndMakeVisible(l);
    };

    setupKnob(gainSlider, gainLabel, true);
    setupKnob(peakReductionSlider, peakRedLabel, true);

    meterToggleButton.setLookAndFeel(&lookAndFeel);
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
    meterLabel.setColour(juce::Label::textColourId, donkey::palette::kTextPrimary);
    addAndMakeVisible(meterLabel);

    bypassButton.getProperties().set("isPowerToggle", true);
    bypassButton.setLookAndFeel(&lookAndFeel);
    addAndMakeVisible(bypassButton);

    uiModeButton.setLookAndFeel(&lookAndFeel);
    uiModeButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kTextPrimary);
    uiModeButton.onClick = [this]
    {
        isAutoView = !isAutoView;
        if (auto* param = audioProcessor.getAPVTS().getParameter("ui_mode"))
            param->setValueNotifyingHost(isAutoView ? 1.0f : 0.0f);
        updateUiModeVisibility();
    };
    addAndMakeVisible(uiModeButton);

    creditsButton.setLookAndFeel(&lookAndFeel);
    creditsButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kTextSecondary);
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
    analyzeButton.getProperties().set("activeLed", 2);
    analyzeButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kTextPrimary);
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
    autoStatusLabel.setColour(juce::Label::textColourId, donkey::palette::kTextPrimary);
    autoStatusLabel.setColour(juce::Label::backgroundColourId, donkey::palette::kReadoutBg);
    autoStatusLabel.setColour(juce::Label::outlineColourId, donkey::palette::kBorderDivider);
    autoStatusLabel.setText("Listo: selecciona preset y pulsa Analizar", juce::dontSendNotification);
    addAndMakeVisible(autoStatusLabel);

    autoReadoutLabel.setJustificationType(juce::Justification::centred);
    autoReadoutLabel.setColour(juce::Label::textColourId, donkey::palette::kVuBgLight);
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
    attackLabel.setColour(juce::Label::textColourId, donkey::palette::kTextPrimary);
    addAndMakeVisible(attackLabel);

    if (auto* relParam = apvts.getParameter("release_speed"))
    {
        releaseSwitch = std::make_unique<ThreeWayLeverSwitch>(*relParam, lookAndFeel);
        addAndMakeVisible(*releaseSwitch);
    }
    releaseLabel.setJustificationType(juce::Justification::centred);
    releaseLabel.setColour(juce::Label::textColourId, donkey::palette::kTextPrimary);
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
    uiModeButton.getProperties().set("activeLed", isAutoView ? 1 : 0);
    uiModeButton.setColour(juce::TextButton::textColourOffId,
                           isAutoView ? donkey::palette::kVuBgLight : donkey::palette::kTextPrimary);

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
    meterToggleButton.getProperties().set("activeLed", isLevel ? 2 : 1);
    meterToggleButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kTextPrimary);
    meterToggleButton.repaint();
}

void LA2AAudioProcessorEditor::updateAutoPresetButtons()
{
    const auto* presetParam = audioProcessor.getAPVTS().getRawParameterValue("auto_preset");
    const int idx = presetParam != nullptr ? juce::jlimit(0, 2, static_cast<int>(std::round(presetParam->load()))) : 0;

    auto styleBtn = [](juce::TextButton& b, bool active)
    {
        b.getProperties().set("activeLed", active ? 1 : 0);
        b.setColour(juce::TextButton::textColourOffId,
                    active ? donkey::palette::kTextPrimary : donkey::palette::kTextSecondary);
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
            analyzeButton.getProperties().set("activeLed", 1);
            analyzeButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kVuBgLight);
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
            analyzeButton.getProperties().set("activeLed", 2);
            analyzeButton.setColour(juce::TextButton::textColourOffId, donkey::palette::kTextPrimary);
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
    repaint();
}

void LA2AAudioProcessorEditor::drawRackScrew(juce::Graphics& g, float cx, float cy, float radius) const
{
    const float washerR = radius + 2.2f;
    g.setColour(donkey::palette::kChassisDarkEdge.withAlpha(0.90f));
    g.fillEllipse(cx - washerR, cy - washerR, washerR * 2.0f, washerR * 2.0f);

    juce::ColourGradient headGrad(donkey::palette::kKnobCap, cx - radius, cy - radius,
                                  donkey::palette::kBgCanvas, cx + radius, cy + radius, false);
    g.setGradientFill(headGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    g.setColour(donkey::palette::kBorderDivider);
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);

    g.setColour(donkey::palette::kBgCanvas);
    g.drawLine(cx - radius * 0.62f, cy - radius * 0.34f,
               cx + radius * 0.62f, cy + radius * 0.34f, 1.7f);
}

void LA2AAudioProcessorEditor::drawPultecLogo(juce::Graphics& g, juce::Rectangle<float> area) const
{
    const float logoCx = area.getCentreX();
    const float barW = 2.6f;
    const float gap = 1.5f;
    const float barH[5] = { 16.0f, 15.0f, 13.0f, 10.0f, 7.0f };
    const float barY[5] = { area.getY(), area.getY() + 2.0f, area.getY() + 5.0f, area.getY() + 9.0f, area.getY() + 12.0f };

    for (int i = 0; i < 5; ++i)
    {
        const float lx = logoCx - static_cast<float>(5 - i) * (barW + gap);
        g.setColour(donkey::palette::kIndicatorAccent);
        g.fillRoundedRectangle(lx, barY[i], barW, barH[i], 1.0f);

        const int ri = 4 - i;
        const float rx = logoCx + static_cast<float>(i) * (barW + gap) + 1.0f;
        g.setColour(donkey::palette::kVuBgLight);
        g.fillRoundedRectangle(rx, barY[ri], barW, barH[ri], 1.0f);

        if (i == 0)
        {
            g.setColour(donkey::palette::kTextPrimary);
            g.fillRoundedRectangle(rx, barY[ri], barW, barH[ri] * 0.55f, 1.0f);
        }
    }

    g.setColour(donkey::palette::kTextPrimary);
    g.setFont(lookAndFeel.makeTitleFont(9.5f, 0.02f));
    g.drawText("Don - Key", juce::roundToInt(area.getX()), juce::roundToInt(area.getY() + 22.0f),
               juce::roundToInt(area.getWidth()), 12, juce::Justification::centred);

    g.setColour(donkey::palette::kTextSecondary);
    g.setFont(lookAndFeel.makeUiFont(6.8f, true, 0.22f));
    g.drawText("A U D I O", juce::roundToInt(area.getX()), juce::roundToInt(area.getY() + 33.0f),
               juce::roundToInt(area.getWidth()), 10, juce::Justification::centred);
}

void LA2AAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Classic Pultec Blue chassis vertical gradient (#4d7496 highlight -> #3b5d7a primary -> #1e3244 dark edge)
    juce::ColourGradient plateGrad(donkey::palette::kChassisHighlight, 0.0f, 0.0f,
                                   donkey::palette::kChassisDarkEdge, 0.0f, bounds.getHeight(), false);
    plateGrad.addColour(0.28, donkey::palette::kChassisPrimary);
    plateGrad.addColour(0.75, donkey::palette::kChassisPrimary.darker(0.22f));
    g.setGradientFill(plateGrad);
    g.fillAll();

    // Subtle horizontal brushed grain
    g.setColour(donkey::palette::kTextPrimary.withAlpha(0.03f));
    for (int y = 0; y < getHeight(); y += 3)
        g.drawHorizontalLine(y, 0.0f, bounds.getWidth());

    // Top illuminated bevel & bottom dark edge
    g.setColour(donkey::palette::kChassisHighlight.brighter(0.25f));
    g.drawHorizontalLine(0, 0.0f, bounds.getWidth());
    g.setColour(donkey::palette::kChassisDarkEdge);
    g.drawHorizontalLine(getHeight() - 1, 0.0f, bounds.getWidth());

    const float scale = getUiScale();
    const auto origin = getUiOrigin(scale);

    g.saveState();
    g.addTransform(juce::AffineTransform::scale(scale).translated(origin.x, origin.y));

    const juce::Rectangle<float> logicalBounds(0.0f, 0.0f, static_cast<float>(kBaseWidth), static_cast<float>(kBaseHeight));

    // Perimeter frame using --border-divider + subtle inner accent fillet
    g.setColour(donkey::palette::kBorderDivider);
    g.drawRoundedRectangle(logicalBounds.reduced(6.5f), 4.0f, 1.3f);
    g.setColour(donkey::palette::kIndicatorAccent.withAlpha(0.28f));
    g.drawRoundedRectangle(logicalBounds.reduced(9.5f), 3.0f, 0.9f);

    // 4 Corner rack screws
    drawRackScrew(g, 18.0f, 18.0f, 5.5f);
    drawRackScrew(g, static_cast<float>(kBaseWidth) - 18.0f, 18.0f, 5.5f);
    drawRackScrew(g, 18.0f, static_cast<float>(kBaseHeight) - 18.0f, 5.5f);
    drawRackScrew(g, static_cast<float>(kBaseWidth) - 18.0f, static_cast<float>(kBaseHeight) - 18.0f, 5.5f);

    // Upper-left Don - Key AUDIO wing-bar logo in original left branding zone
    drawPultecLogo(g, { 34.0f, 16.0f, 56.0f, 44.0f });

    // Recessed title nameplate (--panel-inset #16202a & --readout-bg #11161d) in original title position
    const juce::Rectangle<float> plate(100.0f, 17.0f, 354.0f, 40.0f);
    juce::ColourGradient plateInnerGrad(donkey::palette::kPanelInset, plate.getCentreX(), plate.getY(),
                                        donkey::palette::kReadoutBg, plate.getCentreX(), plate.getBottom(), false);
    g.setGradientFill(plateInnerGrad);
    g.fillRoundedRectangle(plate, 5.0f);
    g.setColour(donkey::palette::kBorderDivider);
    g.drawRoundedRectangle(plate, 5.0f, 1.1f);

    juce::ColourGradient stripeGrad(donkey::palette::kIndicatorAccent, plate.getX() + 14.0f, 0.0f,
                                    donkey::palette::kVuBgLight, plate.getRight() - 14.0f, 0.0f, false);
    g.setGradientFill(stripeGrad);
    g.fillRoundedRectangle(plate.getX() + 14.0f, plate.getBottom() - 4.0f, plate.getWidth() - 28.0f, 1.8f, 0.9f);

    g.setColour(donkey::palette::kTextPrimary);
    g.setFont(lookAndFeel.makeTitleFont(17.0f, 0.03f));
    g.drawText(isAutoView ? "Don - key Opto comp  [AUTO]" : "Don - key Opto comp",
               juce::roundToInt(plate.getX()) + 14, 20, juce::roundToInt(plate.getWidth()) - 28, 20,
               juce::Justification::centredLeft);

    g.setColour(donkey::palette::kTextSecondary);
    g.setFont(lookAndFeel.makeUiFont(9.5f, true, 0.14f));
    g.drawText("By Manuel Camargo",
               juce::roundToInt(plate.getX()) + 14, 38, juce::roundToInt(plate.getWidth()) - 28, 13,
               juce::Justification::centredLeft);

    // Pilot jewel LED (--led-power-on #ff4d36)
    const auto* bypassParam = audioProcessor.getAPVTS().getRawParameterValue("bypass");
    const bool isActive = !(bypassParam != nullptr && bypassParam->load() >= 0.5f);
    const float lampCx = 470.0f;
    const float lampCy = 38.0f;

    if (isActive)
    {
        g.setColour(donkey::palette::kLedPowerOn.withAlpha(0.38f));
        g.fillEllipse(lampCx - 11.0f, lampCy - 11.0f, 22.0f, 22.0f);
    }
    g.setColour(donkey::palette::kPanelInset);
    g.fillEllipse(lampCx - 7.5f, lampCy - 7.5f, 15.0f, 15.0f);
    g.setColour(donkey::palette::kBorderDivider);
    g.drawEllipse(lampCx - 7.5f, lampCy - 7.5f, 15.0f, 15.0f, 1.0f);

    g.setColour(isActive ? donkey::palette::kLedPowerOn : juce::Colour(0xff4a1b12));
    g.fillEllipse(lampCx - 5.0f, lampCy - 5.0f, 10.0f, 10.0f);
    if (isActive)
    {
        g.setColour(donkey::palette::kVuBgLight.withAlpha(0.88f));
        g.fillEllipse(lampCx - 2.0f, lampCy - 2.3f, 3.6f, 3.6f);
    }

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

    scaleUiLabel(gainLabel, 11.5f, true, 0.14f);
    scaleUiLabel(peakRedLabel, 11.5f, true, 0.14f);
    scaleUiLabel(attackLabel, 10.0f, true, 0.14f);
    scaleUiLabel(releaseLabel, 10.0f, true, 0.14f);
    scaleUiLabel(meterLabel, 10.0f, true, 0.14f);
    scaleUiLabel(autoStatusLabel, 11.5f, false, 0.02f);
    scaleUiLabel(autoReadoutLabel, 10.5f, true, 0.12f);

    const int largeBoxW = juce::roundToInt(64.0f * scale);
    const int boxH = juce::roundToInt(19.0f * scale);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, largeBoxW, boxH);
    peakReductionSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, largeBoxW, boxH);

    // Keep exact original header button positions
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
