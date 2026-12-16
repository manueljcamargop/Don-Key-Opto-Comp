#include "DSP/LA2ADspEngine.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

namespace
{

constexpr double kSampleRate = 48000.0;

void fillSine(std::vector<float>& buf, float freqHz, float amp)
{
    for (size_t i = 0; i < buf.size(); ++i)
        buf[i] = amp * std::sin(2.0f * 3.14159265f * freqHz * static_cast<float>(i) / static_cast<float>(kSampleRate));
}

float computeRms(const std::vector<float>& buf, size_t startSample)
{
    double sum = 0.0;
    size_t count = 0;
    for (size_t i = startSample; i < buf.size(); ++i)
    {
        sum += static_cast<double>(buf[i]) * buf[i];
        ++count;
    }
    return count > 0 ? static_cast<float>(std::sqrt(sum / static_cast<double>(count))) : 0.0f;
}

bool hasInvalidSamples(const std::vector<float>& buf)
{
    for (float x : buf)
    {
        if (!std::isfinite(x))
            return true;
    }
    return false;
}

} // namespace

int main()
{
    // 1. Test Bypass is bit-exact
    {
        la2a::LA2ADspEngine engine;
        engine.prepare(kSampleRate, 2);

        la2a::LA2AParams p;
        p.peakReduction = 80.0f;
        p.gain = 80.0f;
        p.bypass = true;
        engine.setParameters(p);

        std::vector<float> left(2048), right(2048);
        fillSine(left, 440.0f, 0.5f);
        right = left;
        auto orig = left;

        float* ptrs[2] = { left.data(), right.data() };
        engine.processBlock(ptrs, 2, static_cast<int>(left.size()));

        for (size_t i = 0; i < left.size(); ++i)
            assert(std::abs(left[i] - orig[i]) < 1e-7f);

        std::cout << "[PASS] Bypass bit-exact test\n";
    }

    // 2. Test Gain Reduction increases with Peak Reduction & Limit > Compress
    {
        auto measureGr = [](float peakRed, bool limitMode)
        {
            la2a::LA2ADspEngine engine;
            engine.prepare(kSampleRate, 2);

            la2a::LA2AParams p;
            p.peakReduction = peakRed;
            p.gain = 44.5f;
            p.limitMode = limitMode;
            engine.setParameters(p);

            std::vector<float> left(24000), right(24000);
            fillSine(left, 1000.0f, 0.7f);
            right = left;

            float* ptrs[2] = { left.data(), right.data() };
            engine.processBlock(ptrs, 2, static_cast<int>(left.size()));
            assert(!hasInvalidSamples(left));
            return engine.getInstantGainReductionDb();
        };

        const float grLow = measureGr(25.0f, false);
        const float grHigh = measureGr(75.0f, false);
        const float grLimit = measureGr(75.0f, true);

        assert(grLow > 0.5f);
        assert(grHigh > grLow + 3.0f);
        assert(grLimit > grHigh);
        std::cout << "[PASS] Compression & Limit GR scaling (Low=" << grLow
                  << " dB, High=" << grHigh << " dB, Limit=" << grLimit << " dB)\n";
    }

    // 3. Test R37 HF Emphasis increases sensitivity to 5 kHz relative to 100 Hz
    {
        auto measureGrAtFreq = [](float freqHz, float hfEmph)
        {
            la2a::LA2ADspEngine engine;
            engine.prepare(kSampleRate, 1);

            la2a::LA2AParams p;
            p.peakReduction = 60.0f;
            p.hfEmphasis = hfEmph;
            engine.setParameters(p);

            std::vector<float> mono(24000);
            fillSine(mono, freqHz, 0.4f);
            float* ptrs[1] = { mono.data() };
            engine.processBlock(ptrs, 1, static_cast<int>(mono.size()));
            return engine.getInstantGainReductionDb();
        };

        const float gr5kFlat = measureGrAtFreq(5000.0f, 0.0f);
        const float gr5kBoost = measureGrAtFreq(5000.0f, 100.0f);
        const float gr100Boost = measureGrAtFreq(100.0f, 100.0f);

        assert(gr5kBoost > gr5kFlat + 2.0f);
        assert(gr5kBoost > gr100Boost + 2.0f);
        std::cout << "[PASS] R37 HF Emphasis sidechain sensitivity (5k Flat=" << gr5kFlat
                  << " dB, 5k Boost=" << gr5kBoost << " dB)\n";
    }

    // 4. Test two-stage optical release (fast initial drop, slower tail)
    {
        la2a::LA2ADspEngine engine;
        engine.prepare(kSampleRate, 1);

        la2a::LA2AParams p;
        p.peakReduction = 80.0f;
        p.gain = 44.5f;
        engine.setParameters(p);

        // Drive for 1 second
        std::vector<float> drive(48000);
        fillSine(drive, 1000.0f, 0.8f);
        float* ptrs[1] = { drive.data() };
        engine.processBlock(ptrs, 1, static_cast<int>(drive.size()));
        const float grPeak = engine.getInstantGainReductionDb();

        // Silence for 80 ms (fast release)
        std::vector<float> sil1(3840, 0.0f);
        ptrs[0] = sil1.data();
        engine.processBlock(ptrs, 1, static_cast<int>(sil1.size()));
        const float grAfter80ms = engine.getInstantGainReductionDb();

        // Silence for another 500 ms (memory tail still holding slightly)
        std::vector<float> sil2(24000, 0.0f);
        ptrs[0] = sil2.data();
        engine.processBlock(ptrs, 1, static_cast<int>(sil2.size()));
        const float grAfter580ms = engine.getInstantGainReductionDb();

        assert(grPeak > 10.0f);
        assert(grAfter80ms < grPeak * 0.7f);
        assert(grAfter580ms < grAfter80ms);
        assert(grAfter580ms > 0.5f); // Still has optical memory tail!
        std::cout << "[PASS] Dual-stage optical release (Peak=" << grPeak
                  << " dB, 80ms=" << grAfter80ms << " dB, 580ms=" << grAfter580ms << " dB)\n";
    }

    // 5. Test Wet/Dry Mix = 0% is clean dry signal
    {
        la2a::LA2ADspEngine engine;
        engine.prepare(kSampleRate, 1);

        la2a::LA2AParams p;
        p.peakReduction = 85.0f;
        p.gain = 90.0f;
        p.mix = 0.0f;
        engine.setParameters(p);

        std::vector<float> mono(4096);
        fillSine(mono, 440.0f, 0.4f);
        auto orig = mono;
        float* ptrs[1] = { mono.data() };
        engine.processBlock(ptrs, 1, static_cast<int>(mono.size()));

        // After smoothing (~15 ms = 720 samples), mix=0 is exact dry
        const float rmsDiff = [&]() {
            float err = 0.0f;
            for (size_t i = 2000; i < mono.size(); ++i)
                err = std::max(err, std::abs(mono[i] - orig[i]));
            return err;
        }();
        assert(rmsDiff < 1e-4f);
        std::cout << "[PASS] Dry/Wet Mix=0% test\n";
    }

    // 6. Test Auto-Analyze targets (-10 dB Voz, -7 dB Percusion, -5 dB Otros) and Auto Level
    {
        auto runAutoTest = [](la2a::AutoPreset preset, float expectedTargetDb)
        {
            la2a::LA2ADspEngine engine;
            engine.prepare(kSampleRate, 2);

            const auto cfg = la2a::getAutoPresetConfig(preset);
            la2a::LA2AParams p;
            p.peakReduction = 20.0f;
            p.gain = 44.5f;
            p.limitMode = cfg.limitMode;
            p.hfEmphasis = cfg.hfEmphasis;
            p.autoPreset = preset;
            p.analyzing = true;
            p.autoLevel = true;
            engine.setParameters(p);

            // Feed 3 seconds of active audio (simulating DAW playback)
            std::vector<float> left(4096), right(4096);
            for (int blk = 0; blk < 36; ++blk)
            {
                fillSine(left, 500.0f, 0.35f);
                right = left;
                float* ptrs[2] = { left.data(), right.data() };
                engine.processBlock(ptrs, 2, static_cast<int>(left.size()));
            }

            const float finalGr = engine.getInstantGainReductionDb();
            const float autoGain = engine.getAutoLevelGainKnob();
            assert(std::abs(finalGr - expectedTargetDb) < 1.2f);
            assert(autoGain > 44.5f); // Auto Level compensates makeup gain above unity
            std::cout << "[PASS] Auto-Analyze preset target=" << expectedTargetDb
                      << " dB -> achieved=" << finalGr << " dB, AutoLevel Gain=" << autoGain << "\n";
        };

        runAutoTest(la2a::AutoPreset::Voz, 10.0f);
        runAutoTest(la2a::AutoPreset::Percusion, 7.0f);
        runAutoTest(la2a::AutoPreset::Otros, 5.0f);
    }

    // 7. Test 3-position Attack and Release switches (Fast / Off / Slow)
    {
        auto measureAttackGr = [](la2a::T4BCell::TimingSpeed atk)
        {
            la2a::LA2ADspEngine engine;
            engine.prepare(kSampleRate, 1);

            la2a::LA2AParams p;
            p.peakReduction = 80.0f;
            p.attackSpeed = atk;
            p.releaseSpeed = la2a::T4BCell::TimingSpeed::Off;
            engine.setParameters(p);

            // 5 ms transient burst (240 samples at 48 kHz)
            std::vector<float> burst(240);
            fillSine(burst, 1000.0f, 0.8f);
            float* ptrs[1] = { burst.data() };
            engine.processBlock(ptrs, 1, static_cast<int>(burst.size()));
            return engine.getInstantGainReductionDb();
        };

        const float grAtkFast = measureAttackGr(la2a::T4BCell::TimingSpeed::Fast);
        const float grAtkOff = measureAttackGr(la2a::T4BCell::TimingSpeed::Off);
        const float grAtkSlow = measureAttackGr(la2a::T4BCell::TimingSpeed::Slow);

        assert(grAtkFast > grAtkOff + 2.0f);
        assert(grAtkOff > grAtkSlow + 1.0f);

        auto measureReleaseGr = [](la2a::T4BCell::TimingSpeed rel)
        {
            la2a::LA2ADspEngine engine;
            engine.prepare(kSampleRate, 1);

            la2a::LA2AParams p;
            p.peakReduction = 80.0f;
            p.attackSpeed = la2a::T4BCell::TimingSpeed::Off;
            p.releaseSpeed = rel;
            engine.setParameters(p);

            std::vector<float> drive(24000);
            fillSine(drive, 1000.0f, 0.8f);
            float* ptrs[1] = { drive.data() };
            engine.processBlock(ptrs, 1, static_cast<int>(drive.size()));

            // 120 ms silence
            std::vector<float> silence(5760, 0.0f);
            ptrs[0] = silence.data();
            engine.processBlock(ptrs, 1, static_cast<int>(silence.size()));
            return engine.getInstantGainReductionDb();
        };

        const float grRelFast = measureReleaseGr(la2a::T4BCell::TimingSpeed::Fast);
        const float grRelOff = measureReleaseGr(la2a::T4BCell::TimingSpeed::Off);
        const float grRelSlow = measureReleaseGr(la2a::T4BCell::TimingSpeed::Slow);

        assert(grRelFast < grRelOff - 1.0f);
        assert(grRelOff < grRelSlow - 1.0f);
        std::cout << "[PASS] 3-way Attack (Fast=" << grAtkFast << " > Off=" << grAtkOff
                  << " > Slow=" << grAtkSlow << " dB) & Release (Fast=" << grRelFast
                  << " < Off=" << grRelOff << " < Slow=" << grRelSlow << " dB)\n";
    }

    std::cout << "All LA-2A DSP tests passed!\n";
    return 0;
}
