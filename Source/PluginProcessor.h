#pragma once

#include "Parameters.h"
#include "dsp/DelayEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace ledelai
{
//==============================================================================
class LeDelaiAudioProcessor : public juce::AudioProcessor
{
public:
    LeDelaiAudioProcessor();
    ~LeDelaiAudioProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>& buffer,
                       juce::MidiBuffer& midiMessages) override;

    using juce::AudioProcessor::processBlock;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==========================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==========================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    /** Exposes the footswitch state as the host bypass parameter. */
    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept { return apvts; }
    const juce::AudioProcessorValueTreeState& getValueTreeState() const noexcept { return apvts; }

    dsp::DelayEngine& getEngine() noexcept { return engine; }
    const dsp::DelayEngine& getEngine() const noexcept { return engine; }

private:
    struct RawPointers
    {
        std::atomic<float>* level = nullptr;
        std::atomic<float>* blend = nullptr;
        std::atomic<float>* feedback = nullptr;
        std::atomic<float>* delay = nullptr;
        std::atomic<float>* modulation = nullptr;
        std::atomic<float>* vibrato = nullptr;
        std::atomic<float>* bypass = nullptr;
    };

    void cacheRawParameterPointers();
    dsp::EngineParams readEngineParams() const;

    juce::AudioProcessorValueTreeState apvts;
    dsp::DelayEngine engine;
    RawPointers raw;
    juce::RangedAudioParameter* bypassParameter = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LeDelaiAudioProcessor)
};
} // namespace ledelai
