#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/LA2ADspEngine.h"

#include <atomic>

class LA2AAudioProcessor : public juce::AudioProcessor
{
public:
    LA2AAudioProcessor();
    ~LA2AAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    juce::AudioProcessorParameter* getBypassParameter() const override;

    float getGainReductionDb() const noexcept { return currentGrDb.load(std::memory_order_relaxed); }
    float getOutputLevelDb() const noexcept { return currentOutDb.load(std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    juce::AudioProcessorValueTreeState apvts;
    la2a::LA2ADspEngine dspEngine;

    std::atomic<float>* peakReductionParam = nullptr;
    std::atomic<float>* gainParam = nullptr;
    std::atomic<float>* modeParam = nullptr;
    std::atomic<float>* hfEmphasisParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    std::atomic<float> currentGrDb { 0.0f };
    std::atomic<float> currentOutDb { -60.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LA2AAudioProcessor)
};
