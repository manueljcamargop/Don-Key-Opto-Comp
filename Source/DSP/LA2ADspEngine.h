#pragma once

#include "SidechainFilter.h"
#include "T4BCell.h"
#include "TubeStage.h"
#include "VUMeterBallistics.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace la2a
{

struct LA2AParams
{
    float peakReduction = 0.0f; // 0.0 .. 100.0
    float gain = 50.0f;         // 0.0 .. 100.0 (50.0 ~ unity/nominal)
    bool limitMode = false;     // false = Compress, true = Limit
    float hfEmphasis = 0.0f;    // 0.0 .. 100.0 (R37 trim)
    float mix = 100.0f;         // 0.0 .. 100.0 (Dry/Wet %)
    bool bypass = false;        // Power/Bypass
};

/**
 * Complete stereo-capable Teletronix LA-2A DSP engine.
 * Can be used both inside the JUCE AudioProcessor and in standalone C++ unit tests.
 */
class LA2ADspEngine
{
public:
    void prepare(double sampleRate, int maxChannels)
    {
        sr = std::max(1.0, sampleRate);
        numChannels = std::clamp(maxChannels, 1, 2);

        for (int ch = 0; ch < 2; ++ch)
        {
            scFilters[ch].prepare(sr);
            tubeStages[ch].prepare(sr);
        }
        t4b.prepare(sr);
        grMeter.prepare(sr);
        outMeter.prepare(sr);

        // ~15 ms parameter smoothing
        smoothCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(0.015 * sr));
        reset();
    }

    void reset()
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            scFilters[ch].reset();
            tubeStages[ch].reset();
        }
        t4b.reset();
        grMeter.reset();
        outMeter.reset();

        smoothedPeakRed = 0.0f;
        smoothedGain = 0.5f;
        smoothedMix = 1.0f;
    }

    void setParameters(const LA2AParams& p)
    {
        params = p;
        t4b.setMode(p.limitMode ? T4BCell::Mode::Limit : T4BCell::Mode::Compress);
        const float emphNorm = std::clamp(p.hfEmphasis / 100.0f, 0.0f, 1.0f);
        for (int ch = 0; ch < 2; ++ch)
            scFilters[ch].setEmphasis(emphNorm);
    }

    /**
     * Processes a block of audio in-place (1 or 2 channels).
     */
    void processBlock(float* const* channelData, int numCh, int numSamples)
    {
        const int activeCh = std::clamp(numCh, 1, 2);
        const float targetPeakRed = std::clamp(params.peakReduction / 100.0f, 0.0f, 1.0f);
        const float targetGainNorm = std::clamp(params.gain / 100.0f, 0.0f, 1.0f);
        const float targetMix = std::clamp(params.mix / 100.0f, 0.0f, 1.0f);

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedPeakRed += smoothCoeff * (targetPeakRed - smoothedPeakRed);
            smoothedGain += smoothCoeff * (targetGainNorm - smoothedGain);
            smoothedMix += smoothCoeff * (targetMix - smoothedMix);

            if (params.bypass)
            {
                grMeter.processSample(0.0f);
                float dryPeak = 0.0f;
                for (int ch = 0; ch < activeCh; ++ch)
                    dryPeak = std::max(dryPeak, std::abs(channelData[ch][i]));
                outMeter.processSample(dryPeak);
                continue;
            }

            // 1. Sidechain filtering (R37 HF Emphasis + subsonic HPF) & stereo-link detection
            float scDetector = 0.0f;
            float scSumSq = 0.0f;
            for (int ch = 0; ch < activeCh; ++ch)
            {
                const float filtered = scFilters[ch].processSample(channelData[ch][i]);
                const float absVal = std::abs(filtered);
                scDetector = std::max(scDetector, absVal);
                scSumSq += filtered * filtered;
            }
            const float scRms = std::sqrt(scSumSq / static_cast<float>(activeCh));
            // Blend peak & RMS for natural optical response
            const float combinedSc = 0.6f * scDetector + 0.4f * scRms;

            // 2. T4B Electro-Optical Gain Reduction
            const float optoGain = t4b.processSample(combinedSc, smoothedPeakRed);
            grMeter.processSample(t4b.getGainReductionDb());

            // 3. Makeup Gain mapped from 0..100 dial (-12 dB to +28 dB, 50 = +8 dB nominal, 30 = 0 dB)
            // Let's make 0 -> -inf/mute? On real LA-2A, Gain at 0 is mute, 35-40 is ~unity, 100 is +40 dB.
            // For DAW usability: 0 -> -24 dB, 50 -> +6 dB, 100 -> +30 dB.
            const float makeupDb = (smoothedGain * 54.0f) - 24.0f;
            const float makeupLinear = (smoothedGain <= 0.001f) ? 0.0f : std::pow(10.0f, makeupDb / 20.0f);

            // Tube drive scales gently with makeup gain
            const float tubeDrive = 0.35f + 0.65f * smoothedGain;

            float outPeak = 0.0f;
            for (int ch = 0; ch < activeCh; ++ch)
            {
                const float dry = channelData[ch][i];
                const float attenuated = dry * optoGain;
                const float gained = attenuated * makeupLinear;
                const float wet = tubeStages[ch].processSample(gained, tubeDrive) / std::max(0.25f, tubeDrive);

                const float mixed = dry + smoothedMix * (wet - dry);
                channelData[ch][i] = mixed;
                outPeak = std::max(outPeak, std::abs(mixed));
            }

            outMeter.processSample(outPeak);
        }
    }

    float getGainReductionDb() const noexcept { return grMeter.getValue(); }

    /**
     * Returns output level in dBFS (clamped to [-60, +12]).
     */
    float getOutputLevelDb() const noexcept
    {
        const float val = outMeter.getValue();
        if (val <= 1e-5f)
            return -60.0f;
        return std::clamp(20.0f * std::log10(val), -60.0f, 12.0f);
    }

    float getInstantGainReductionDb() const noexcept { return t4b.getGainReductionDb(); }

private:
    double sr = 44100.0;
    int numChannels = 2;
    LA2AParams params;

    std::array<SidechainFilter, 2> scFilters;
    std::array<TubeStage, 2> tubeStages;
    T4BCell t4b;
    VUMeterBallistics grMeter;
    VUMeterBallistics outMeter;

    float smoothCoeff = 0.002f;
    float smoothedPeakRed = 0.0f;
    float smoothedGain = 0.5f;
    float smoothedMix = 1.0f;
};

} // namespace la2a
