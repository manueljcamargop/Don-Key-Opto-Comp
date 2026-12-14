#pragma once

#include <algorithm>
#include <cmath>

namespace la2a
{

/**
 * Models the R37 High-Frequency Emphasis trim pot in the LA-2A sidechain:
 * - High-shelf boost above ~1.2 kHz (0 dB when R37 is flat, up to +10 dB when fully boosted)
 * - Gentle 30 Hz subsonic HPF to keep DC/sub-rumble from pumping the T4B cell
 */
class SidechainFilter
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(1.0, sampleRate);
        updateCoefficients();
        reset();
    }

    void reset()
    {
        hpfState = 0.0f;
        shelfZ1 = 0.0f;
        shelfZ2 = 0.0f;
    }

    /**
     * emphasisNorm in [0.0, 1.0]: 0.0 = flat, 1.0 = +10 dB HF pre-emphasis
     */
    void setEmphasis(float emphasisNorm)
    {
        const float clamped = std::clamp(emphasisNorm, 0.0f, 1.0f);
        if (std::abs(clamped - emphasis) > 1e-4f)
        {
            emphasis = clamped;
            updateCoefficients();
        }
    }

    float processSample(float input)
    {
        // 1-pole subsonic HPF (~30 Hz)
        hpfState += hpfCoeff * (input - hpfState);
        const float hp = input - hpfState;

        // 1st-order high-shelf biquad (Direct Form II Transposed)
        const float out = b0 * hp + shelfZ1;
        shelfZ1 = b1 * hp - a1 * out;
        return out;
    }

private:
    void updateCoefficients()
    {
        hpfCoeff = 1.0f - std::exp(-2.0f * 3.14159265f * 30.0f / static_cast<float>(sr));

        // 1st-order high-shelf at fc = 1200 Hz, gain 0..+10 dB
        const float gainDb = emphasis * 10.0f;
        const float A = std::pow(10.0f, gainDb / 20.0f);
        const float wc = 2.0f * 3.14159265f * 1200.0f / static_cast<float>(sr);
        const float t = std::tan(std::min(wc * 0.5f, 1.4f));

        // Bilinear 1st-order high shelf: H(s) = (s + wc*A) / (s + wc)
        // Wait: at DC (s=0), H(0) = A? No, for high shelf H(inf)=A, H(0)=1:
        // H(s) = (A*s + wc) / (s + wc)  -> wait, let's use sqrt(A) for symmetric shelf:
        // H(s) = (A * s + sqrt(A) * wc) / (s + sqrt(A) * wc) -> at DC = 1, at inf = A.
        const float sqA = std::sqrt(A);
        const float denom = 1.0f + sqA * t;
        b0 = (A + sqA * t) / denom;
        b1 = (-A + sqA * t) / denom;
        a1 = (-1.0f + sqA * t) / denom;
    }

    double sr = 44100.0;
    float emphasis = 0.0f;
    float hpfCoeff = 0.004f;
    float hpfState = 0.0f;

    float b0 = 1.0f, b1 = 0.0f, a1 = 0.0f;
    float shelfZ1 = 0.0f, shelfZ2 = 0.0f;
};

} // namespace la2a
