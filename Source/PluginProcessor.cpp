#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Version.h"

namespace ledelai
{
namespace
{
float floatValue (const std::atomic<float>* pointer, float fallback) noexcept
{
    return pointer != nullptr ? pointer->load() : fallback;
}

bool flagValue (const std::atomic<float>* pointer, bool fallback) noexcept
{
    return pointer != nullptr ? pointer->load() > 0.5f : fallback;
}
} // namespace

//==============================================================================
LeDelaiAudioProcessor::LeDelaiAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    cacheRawParameterPointers();

    bypassParameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (ParamID::bypass));
    jassert (bypassParameter != nullptr);
}

LeDelaiAudioProcessor::~LeDelaiAudioProcessor() = default;

//==============================================================================
void LeDelaiAudioProcessor::cacheRawParameterPointers()
{
    raw.level      = apvts.getRawParameterValue (ParamID::level);
    raw.blend      = apvts.getRawParameterValue (ParamID::blend);
    raw.feedback   = apvts.getRawParameterValue (ParamID::feedback);
    raw.delay      = apvts.getRawParameterValue (ParamID::delay);
    raw.modulation = apvts.getRawParameterValue (ParamID::modulation);
    raw.vibrato    = apvts.getRawParameterValue (ParamID::vibrato);
    raw.bypass     = apvts.getRawParameterValue (ParamID::bypass);
}

dsp::EngineParams LeDelaiAudioProcessor::readEngineParams() const
{
    dsp::EngineParams params;

    params.levelGain       = Params::levelToGain (floatValue (raw.level, Defaults::level));
    params.wetMix          = Params::blendToWet (floatValue (raw.blend, Defaults::blend));
    params.feedback        = Params::feedbackToGain (floatValue (raw.feedback, Defaults::feedback));
    params.delaySeconds    = floatValue (raw.delay, Defaults::delay) * 0.001f;
    params.modDepthSeconds = Params::modulationToSeconds (floatValue (raw.modulation, Defaults::modulation));
    params.vibrato         = flagValue (raw.vibrato, Defaults::vibrato);
    params.bypassed        = flagValue (raw.bypass, Defaults::bypass);

    return params;
}

//==============================================================================
void LeDelaiAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

void LeDelaiAudioProcessor::releaseResources()
{
    engine.reset();
}

bool LeDelaiAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();

    if (input != output)
        return false;

    return input == juce::AudioChannelSet::mono()
           || input == juce::AudioChannelSet::stereo();
}

//==============================================================================
void LeDelaiAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto totalInputChannels = getTotalNumInputChannels();
    const auto totalOutputChannels = getTotalNumOutputChannels();
    const auto numSamples = buffer.getNumSamples();

    for (int channel = totalInputChannels; channel < totalOutputChannels; ++channel)
        buffer.clear (channel, 0, numSamples);

    if (totalOutputChannels > dsp::DelayEngine::maxChannels)
    {
        for (int channel = dsp::DelayEngine::maxChannels; channel < totalOutputChannels; ++channel)
            buffer.clear (channel, 0, numSamples);
    }

    engine.setParameters (readEngineParams());
    engine.process (buffer);
}

//==============================================================================
juce::AudioProcessorEditor* LeDelaiAudioProcessor::createEditor()
{
    return new LeDelaiAudioProcessorEditor (*this);
}

bool LeDelaiAudioProcessor::hasEditor() const                  { return true; }
const juce::String LeDelaiAudioProcessor::getName() const      { return productName; }
bool LeDelaiAudioProcessor::acceptsMidi() const                { return false; }
bool LeDelaiAudioProcessor::producesMidi() const               { return false; }
bool LeDelaiAudioProcessor::isMidiEffect() const               { return false; }
double LeDelaiAudioProcessor::getTailLengthSeconds() const     { return 8.0; }

int LeDelaiAudioProcessor::getNumPrograms()                    { return 1; }
int LeDelaiAudioProcessor::getCurrentProgram()                 { return 0; }
void LeDelaiAudioProcessor::setCurrentProgram (int)            {}
const juce::String LeDelaiAudioProcessor::getProgramName (int) { return "Init"; }
void LeDelaiAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void LeDelaiAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("pluginVersion", versionString, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void LeDelaiAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorParameter* LeDelaiAudioProcessor::getBypassParameter() const
{
    return bypassParameter;
}
} // namespace ledelai

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ledelai::LeDelaiAudioProcessor();
}
