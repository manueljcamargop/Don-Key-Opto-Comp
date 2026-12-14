#pragma once

#include <algorithm>
#include <cmath>

namespace la2a
{

enum class AutoPreset
{
    Voz = 0,       // Target: -10 dB GR
    Percusion = 1, // Target: -7 dB GR
    Otros = 2      // Target: -5 dB GR
};

struct AutoPresetConfig
{
    float targetGrDb;
    bool limitMode;
    float hfEmphasis;
};

inline AutoPresetConfig getAutoPresetConfig(AutoPreset preset) noexcept
{
    switch (preset)
    {
        case AutoPreset::Voz:       return { 10.0f, false, 25.0f };
        case AutoPreset::Percusion: return {  7.0f, true,   0.0f };
        case AutoPreset::Otros:     return {  5.0f, false,  0.0f };
    }
    return { 5.0f, false, 0.0f };
}

/**
 * Analyzes incoming DAW audio in real time and automatically calibrates
 * Peak Reduction to hit the preset's target Gain Reduction (-10 / -7 / -5 dB),
 * plus optional Auto Level (makeup gain compensation).
 */
class AutoCalibrator
{
public:
    enum class Status
    {
        Idle = 0,
        WaitingForSignal = 1,
        Analyzing = 2,
        Done = 3
    };

    void prepare(double sampleRate)
    {
        sr = std::max(1.0, sampleRate);
        // ~150 ms envelope for GR & level averaging during analysis
        avgCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(0.150 * sr));
        // ~250 ms smooth gain compensation for Auto Level
        autoLevelCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(0.250 * sr));
        reset();
    }

    void reset()
    {
        avgGrDb = 0.0f;
        autoLevelGrDb = 0.0f;
        activeSamples = 0;
        settledSamples = 0;
        status = Status::Idle;
    }

    void startAnalysis(float initialPeakReduction)
    {
        calibratedPeakReduction = std::clamp(initialPeakReduction, 0.0f, 100.0f);
        activeSamples = 0;
        settledSamples = 0;
        status = Status::WaitingForSignal;
    }

    void stopAnalysis()
    {
        if (status == Status::Analyzing || status == Status::WaitingForSignal)
            status = Status::Idle;
    }

    /**
     * Call per sample (or per block with block-level stats) with current input peak
     * and instantaneous T4B gain reduction in dB.
     */
    void processSample(float inputAbs, float instantGrDb, AutoPreset preset, bool analyzingEnabled)
    {
        avgGrDb += avgCoeff * (instantGrDb - avgGrDb);
        autoLevelGrDb += autoLevelCoeff * (instantGrDb - autoLevelGrDb);

        if (!analyzingEnabled)
        {
            if (status == Status::Analyzing || status == Status::WaitingForSignal)
                status = Status::Idle;
            return;
        }

        const auto cfg = getAutoPresetConfig(preset);
        constexpr float signalThreshold = 0.003f; // ~ -50 dBFS

        if (inputAbs < signalThreshold)
        {
            if (activeSamples == 0)
                status = Status::WaitingForSignal;
            return;
        }

        status = Status::Analyzing;
        ++activeSamples;

        // Proportional adjustment of Peak Reduction (0..100)
        const float errorDb = cfg.targetGrDb - avgGrDb;
        const float stepPerSec = 28.0f; // max % per second slew
        const float gainFactor = 3.5f;  // % per dB error
        const float delta = std::clamp(errorDb * gainFactor, -stepPerSec, stepPerSec) / static_cast<float>(sr);
        calibratedPeakReduction = std::clamp(calibratedPeakReduction + delta, 0.0f, 100.0f);

        if (std::abs(errorDb) < 0.45f)
            ++settledSamples;
        else
            settledSamples = 0;

        // Complete automatically after ~0.8s settled OR ~3.5s active audio
        if (settledSamples >= static_cast<int>(0.8 * sr) || activeSamples >= static_cast<int>(3.5 * sr))
            status = Status::Done;
    }

    float getCalibratedPeakReduction() const noexcept { return calibratedPeakReduction; }

    /**
     * Returns recommended Gain knob value (0..100) to compensate for GR.
     * In LA2ADspEngine: makeupDb = (gain / 100 * 54) - 24, so unity = 44.44.
     */
    float getAutoLevelGainKnob() const noexcept
    {
        const float compDb = std::clamp(autoLevelGrDb * 0.90f, 0.0f, 24.0f);
        return std::clamp(((24.0f + compDb) / 54.0f) * 100.0f, 0.0f, 100.0f);
    }

    float getProgress() const noexcept
    {
        if (status == Status::Done)
            return 1.0f;
        if (status != Status::Analyzing)
            return 0.0f;
        const float maxSamples = static_cast<float>(3.5 * sr);
        return std::clamp(static_cast<float>(activeSamples) / maxSamples, 0.0f, 0.99f);
    }

    Status getStatus() const noexcept { return status; }

private:
    double sr = 44100.0;
    float avgCoeff = 0.001f;
    float autoLevelCoeff = 0.0005f;

    float avgGrDb = 0.0f;
    float autoLevelGrDb = 0.0f;
    float calibratedPeakReduction = 35.0f;

    int activeSamples = 0;
    int settledSamples = 0;
    Status status = Status::Idle;
};

} // namespace la2a
