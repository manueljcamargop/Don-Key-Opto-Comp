#pragma once

#include <algorithm>
#include <cmath>

namespace la2a
{

/**
 * Models the Teletronix T4B electro-optical attenuator cell:
 * - Electroluminescent (EL) panel driven by the sidechain signal
 * - CdS photoresistor with ~10 ms attack and signature two-stage
 *   program-dependent release (fast ~60 ms initial recovery + slow
 *   phosphor/CdS memory tail from 0.5 s to several seconds).
 */
class T4BCell
{
public:
    enum class Mode
    {
        Compress = 0, // ~3:1 - 4:1 gentle optical ratio
        Limit = 1     // ~10:1+ limiting ratio
    };

    enum class TimingSpeed
    {
        Fast = 0,
        Off = 1,  // Stock classic T4B optical timing
        Slow = 2
    };

    void prepare(double sampleRate)
    {
        sr = std::max(1.0, sampleRate);
        updateCoefficients();
        reset();
    }

    void reset()
    {
        fastEnv = 0.0f;
        slowMemory = 0.0f;
        gainReductionDb = 0.0f;
    }

    void setMode(Mode newMode)
    {
        mode = newMode;
    }

    void setTimingSpeed(TimingSpeed newAttackSpeed, TimingSpeed newReleaseSpeed)
    {
        if (attackSpeed == newAttackSpeed && releaseSpeed == newReleaseSpeed)
            return;

        attackSpeed = newAttackSpeed;
        releaseSpeed = newReleaseSpeed;
        updateCoefficients();
    }

    /**
     * Processes a single sidechain sample (linear rectified/RMS-blended level)
     * with peakReduction in [0.0, 1.0].
     * Returns linear gain multiplier in (0.0, 1.0].
     */
    float processSample(float sidechainAbs, float peakReductionNorm)
    {
        // Peak reduction scales the voltage driving the EL panel.
        // Map 0..100 dial to realistic drive (0 dB up to +36 dB drive).
        const float driveGain = (peakReductionNorm <= 0.0001f)
                                    ? 0.0f
                                    : std::pow(10.0f, (peakReductionNorm * 36.0f - 12.0f) / 20.0f) * peakReductionNorm;

        const float elInput = sidechainAbs * driveGain;

        // EL panel illumination threshold & soft-knee non-linearity
        // EL panel requires a minimum voltage before glowing brightly.
        constexpr float elThreshold = 0.06f;
        float targetLum = 0.0f;
        if (elInput > elThreshold)
        {
            const float over = elInput - elThreshold;
            // Soft compression curve of EL panel + CdS cell
            if (mode == Mode::Compress)
            {
                // ~3.5:1 effective slope
                targetLum = std::pow(over / (over + 0.35f), 0.78f) * 1.15f;
            }
            else
            {
                // Limit mode: steeper curve (~10:1+)
                targetLum = std::pow(over / (over + 0.16f), 0.65f) * 1.35f;
            }
        }

        // Fast optical attack (~10 ms) & fast initial release (~60 ms)
        if (targetLum > fastEnv)
            fastEnv += attackCoeff * (targetLum - fastEnv);
        else
            fastEnv += fastReleaseCoeff * (targetLum - fastEnv);

        // Slow CdS memory stage: charges up during sustained compression,
        // decays slowly (1.2 s - 3.0 s) creating the classic LA-2A program-dependent tail.
        if (fastEnv > slowMemory)
            slowMemory += memoryChargeCoeff * (fastEnv - slowMemory);
        else
            slowMemory += memoryDecayCoeff * (fastEnv - slowMemory);

        // Blend fast optical envelope with slow CdS memory
        const float effectiveLum = std::clamp(0.68f * fastEnv + 0.32f * slowMemory, 0.0f, 1.0f);

        // Convert effective illumination to gain reduction in dB (up to ~30 dB max)
        const float maxGrDb = (mode == Mode::Compress) ? 24.0f : 32.0f;
        gainReductionDb = effectiveLum * maxGrDb;

        return std::pow(10.0f, -gainReductionDb / 20.0f);
    }

    float getGainReductionDb() const noexcept { return gainReductionDb; }

private:
    void updateCoefficients()
    {
        double attackSec = 0.010;
        if (attackSpeed == TimingSpeed::Fast)
            attackSec = 0.0015;
        else if (attackSpeed == TimingSpeed::Slow)
            attackSec = 0.035;

        double fastRelSec = 0.060;
        double chargeSec = 0.180;
        double decaySec = 1.800;
        if (releaseSpeed == TimingSpeed::Fast)
        {
            fastRelSec = 0.025;
            chargeSec = 0.080;
            decaySec = 0.450;
        }
        else if (releaseSpeed == TimingSpeed::Slow)
        {
            fastRelSec = 0.140;
            chargeSec = 0.300;
            decaySec = 3.500;
        }

        // 1 - exp(-1 / (tau * sr))
        attackCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(attackSec * sr));
        fastReleaseCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(fastRelSec * sr));
        memoryChargeCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(chargeSec * sr));
        memoryDecayCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(decaySec * sr));
    }

    double sr = 44100.0;
    Mode mode = Mode::Compress;
    TimingSpeed attackSpeed = TimingSpeed::Off;
    TimingSpeed releaseSpeed = TimingSpeed::Off;

    float attackCoeff = 0.01f;
    float fastReleaseCoeff = 0.001f;
    float memoryChargeCoeff = 0.0005f;
    float memoryDecayCoeff = 0.00005f;

    float fastEnv = 0.0f;
    float slowMemory = 0.0f;
    float gainReductionDb = 0.0f;
};

} // namespace la2a
