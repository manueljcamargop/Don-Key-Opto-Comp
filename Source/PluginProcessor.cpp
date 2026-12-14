#include "PluginProcessor.h"
#include "PluginEditor.h"

LA2AAudioProcessor::LA2AAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    peakReductionParam = apvts.getRawParameterValue("peak_reduction");
    gainParam = apvts.getRawParameterValue("gain");
    modeParam = apvts.getRawParameterValue("mode");
    hfEmphasisParam = apvts.getRawParameterValue("hf_emphasis");
    mixParam = apvts.getRawParameterValue("mix");
    bypassParam = apvts.getRawParameterValue("bypass");
}

juce::AudioProcessorValueTreeState::ParameterLayout LA2AAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "peak_reduction", 1 },
        "Peak Reduction",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        35.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gain", 1 },
        "Gain",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        44.5f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "mode", 1 },
        "Mode",
        juce::StringArray { "Compress", "Limit" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "meter_mode", 1 },
        "Meter",
        juce::StringArray { "GR", "+4 dB", "+10 dB" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "hf_emphasis", 1 },
        "R37 HF Emphasis",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "mix", 1 },
        "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        100.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "bypass", 1 },
        "Bypass",
        false));

    return { params.begin(), params.end() };
}

const juce::String LA2AAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool LA2AAudioProcessor::acceptsMidi() const { return false; }
bool LA2AAudioProcessor::producesMidi() const { return false; }
bool LA2AAudioProcessor::isMidiEffect() const { return false; }
double LA2AAudioProcessor::getTailLengthSeconds() const { return 1.5; }

int LA2AAudioProcessor::getNumPrograms() { return 1; }
int LA2AAudioProcessor::getCurrentProgram() { return 0; }
void LA2AAudioProcessor::setCurrentProgram(int) {}
const juce::String LA2AAudioProcessor::getProgramName(int) { return "Default"; }
void LA2AAudioProcessor::changeProgramName(int, const juce::String&) {}

void LA2AAudioProcessor::prepareToPlay(double sampleRate, int)
{
    dspEngine.prepare(sampleRate, getTotalNumOutputChannels());
}

void LA2AAudioProcessor::releaseResources()
{
    dspEngine.reset();
}

bool LA2AAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != mainOut)
        return false;

    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

juce::AudioProcessorParameter* LA2AAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter("bypass");
}

void LA2AAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    la2a::LA2AParams p;
    p.peakReduction = peakReductionParam->load(std::memory_order_relaxed);
    p.gain = gainParam->load(std::memory_order_relaxed);
    p.limitMode = modeParam->load(std::memory_order_relaxed) >= 0.5f;
    p.hfEmphasis = hfEmphasisParam->load(std::memory_order_relaxed);
    p.mix = mixParam->load(std::memory_order_relaxed);
    p.bypass = bypassParam->load(std::memory_order_relaxed) >= 0.5f;

    dspEngine.setParameters(p);
    dspEngine.processBlock(buffer.getArrayOfWritePointers(), totalNumOutputChannels, buffer.getNumSamples());

    currentGrDb.store(dspEngine.getGainReductionDb(), std::memory_order_relaxed);
    currentOutDb.store(dspEngine.getOutputLevelDb(), std::memory_order_relaxed);
}

bool LA2AAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* LA2AAudioProcessor::createEditor()
{
    return new LA2AAudioProcessorEditor(*this);
}

void LA2AAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void LA2AAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LA2AAudioProcessor();
}
