#pragma once

#include <algorithm>
#include <cmath>

namespace la2a
{

/**
 * Standard VU meter ballistics (~300 ms rise/fall integration time)
 * for smooth, readable Gain Reduction and Output VU needle movement.
 */
class VUMeterBallistics
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(1.0, sampleRate);
        // 300 ms VU time constant (approx 135 ms exponential tau gives ~300 ms 99% rise)
        coeff = 1.0f - std::exp(-1.0f / static_cast<float>(0.135 * sr));
        reset();
    }

    void reset()
    {
        envelope = 0.0f;
    }

    float processSample(float targetValue)
    {
        envelope += coeff * (targetValue - envelope);
        return envelope;
    }

    float getValue() const noexcept { return envelope; }

private:
    double sr = 44100.0;
    float coeff = 0.001f;
    float envelope = 0.0f;
};

} // namespace la2a
