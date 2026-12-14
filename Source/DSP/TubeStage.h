#pragma once

#include <algorithm>
#include <cmath>

namespace la2a
{

/**
 * Models the vacuum tube makeup amplifier (12AX7A / 12BH7 / 6AQ5) and
 * UTC output transformer character:
 * - Subtle asymmetric soft clipping generating 2nd & 3rd harmonics
 * - DC-blocking high-pass filter (~18 Hz) after asymmetric waveshaping
 * - Gentle analog transformer high-frequency rolloff (~20 kHz)
 */
class TubeStage
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(1.0, sampleRate);
        // DC blocker pole (~18 Hz)
        dcCoeff = 1.0f - std::exp(-2.0f * 3.14159265f * 18.0f / static_cast<float>(sr));
        // Gentle transformer top-end smoothing (~21 kHz)
        hfCoeff = 1.0f - std::exp(-2.0f * 3.14159265f * 21000.0f / static_cast<float>(sr));
        reset();
    }

    void reset()
    {
        dcState = 0.0f;
        hfState = 0.0f;
    }

    /**
     * Processes a single sample through the tube + transformer stage.
     * driveDb controls makeup gain (0..40 dB typical, centered around 0..+20 dB).
     */
    float processSample(float input, float driveAmount = 1.0f)
    {
        // Asymmetric triode transfer curve: slight positive bias adds 2nd harmonic warmth
        constexpr float bias = 0.045f;
        const float x = input * driveAmount;

        // Soft saturation using tanh with subtle asymmetry
        const float shaped = std::tanh(x + bias) - std::tanh(bias);

        // Blend clean & saturated for musical, non-fizzy tube character
        const float tubeOut = 0.82f * shaped + 0.18f * std::tanh(x * 0.5f) * 2.0f;

        // Remove any DC offset introduced by asymmetry
        dcState += dcCoeff * (tubeOut - dcState);
        const float acCoupled = tubeOut - dcState;

        // Gentle transformer HF rolloff
        hfState += hfCoeff * (acCoupled - hfState);
        return hfState;
    }

private:
    double sr = 44100.0;
    float dcCoeff = 0.002f;
    float hfCoeff = 0.8f;
    float dcState = 0.0f;
    float hfState = 0.0f;
};

} // namespace la2a
