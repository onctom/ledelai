#include "Parameters.h"
#include "PluginProcessor.h"
#include "Version.h"
#include "dsp/DelayEngine.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
int currentTestFailures = 0;

void reportFailure (const char* expression, const char* file, int line, const juce::String& detail = {})
{
    ++currentTestFailures;
    std::cerr << "  FAIL " << file << ":" << line << "  " << expression;

    if (detail.isNotEmpty())
        std::cerr << "  [" << detail << "]";

    std::cerr << "\n";
}

#define CHECK(expression) \
    do { if (! (expression)) reportFailure (#expression, __FILE__, __LINE__); } while (false)

#define CHECK_NEAR(actual, expected, tolerance) \
    do { \
        const auto actualValue_ = static_cast<double> (actual); \
        const auto expectedValue_ = static_cast<double> (expected); \
        if (! (std::abs (actualValue_ - expectedValue_) <= static_cast<double> (tolerance))) \
            reportFailure (#actual " ~= " #expected, __FILE__, __LINE__, \
                           juce::String (actualValue_, 6) + " vs " + juce::String (expectedValue_, 6)); \
    } while (false)

constexpr double kPi = juce::MathConstants<double>::pi;

juce::RangedAudioParameter* parameterFor (juce::AudioProcessorValueTreeState& state, const char* id)
{
    return dynamic_cast<juce::RangedAudioParameter*> (state.getParameter (id));
}

void setPlainValue (juce::AudioProcessorValueTreeState& state, const char* id, float plainValue)
{
    if (auto* parameter = parameterFor (state, id))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
}

float plainValue (juce::AudioProcessorValueTreeState& state, const char* id)
{
    if (auto* parameter = parameterFor (state, id))
        return parameter->convertFrom0to1 (parameter->getValue());

    return std::numeric_limits<float>::quiet_NaN();
}

ledelai::dsp::EngineParams makeEngineParams()
{
    ledelai::dsp::EngineParams params;
    params.levelGain = 1.0f;
    params.wetMix = 0.5f;
    params.feedback = 0.0f;
    params.delaySeconds = 0.1f;
    params.modDepthSeconds = 0.0f;
    params.vibrato = false;
    params.bypassed = false;
    return params;
}

void fillSine (juce::AudioBuffer<float>& buffer, double sampleRate, double frequency,
               float amplitude, double startSample = 0.0)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const auto phase = 2.0 * kPi * frequency
                               * (startSample + static_cast<double> (i)) / sampleRate;
            buffer.setSample (channel, i, amplitude * static_cast<float> (std::sin (phase)));
        }
    }
}

float bufferRms (const juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    double sum = 0.0;
    int count = 0;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        for (int i = startSample; i < startSample + numSamples; ++i)
        {
            const auto value = static_cast<double> (buffer.getSample (channel, i));
            sum += value * value;
            ++count;
        }
    }

    return count > 0 ? static_cast<float> (std::sqrt (sum / static_cast<double> (count))) : 0.0f;
}

float peakInWindow (const juce::AudioBuffer<float>& buffer, int channel,
                    int startSample, int endSample)
{
    auto peak = 0.0f;
    const auto first = juce::jmax (0, startSample);
    const auto last = juce::jmin (buffer.getNumSamples() - 1, endSample);

    for (int i = first; i <= last; ++i)
        peak = juce::jmax (peak, std::abs (buffer.getSample (channel, i)));

    return peak;
}

//==============================================================================
void testParametersAndMetadata()
{
    ledelai::LeDelaiAudioProcessor processor;
    auto& state = processor.getValueTreeState();

    CHECK (processor.getName() == "LeDelai");
    CHECK (processor.hasEditor());
    CHECK (! processor.acceptsMidi());
    CHECK (! processor.producesMidi());
    CHECK (! processor.isMidiEffect());
    CHECK (processor.getNumPrograms() == 1);
    CHECK (processor.getTailLengthSeconds() > 1.0);

    const std::vector<juce::String> expectedIds {
        ledelai::ParamID::level, ledelai::ParamID::blend, ledelai::ParamID::feedback,
        ledelai::ParamID::delay, ledelai::ParamID::modulation, ledelai::ParamID::vibrato,
        ledelai::ParamID::bypass
    };

    CHECK (processor.getParameters().size() == static_cast<int> (expectedIds.size()));

    for (const auto& id : expectedIds)
    {
        auto* parameter = parameterFor (state, id.toRawUTF8());
        CHECK (parameter != nullptr);

        if (parameter != nullptr)
            CHECK (parameter->getParameterID() == id);
    }

    auto* level = parameterFor (state, ledelai::ParamID::level);
    auto* blend = parameterFor (state, ledelai::ParamID::blend);
    auto* feedback = parameterFor (state, ledelai::ParamID::feedback);
    auto* delay = parameterFor (state, ledelai::ParamID::delay);
    auto* modulation = parameterFor (state, ledelai::ParamID::modulation);
    auto* mode = parameterFor (state, ledelai::ParamID::vibrato);
    auto* bypass = parameterFor (state, ledelai::ParamID::bypass);

    CHECK (level != nullptr && level->getName (64) == "Level");
    CHECK (blend != nullptr && blend->getName (64) == "Blend");
    CHECK (feedback != nullptr && feedback->getName (64) == "Feedback");
    CHECK (delay != nullptr && delay->getName (64) == "Delay");
    CHECK (modulation != nullptr && modulation->getName (64) == "Chorus/Vibrato");
    CHECK (mode != nullptr && mode->getName (64) == "Mode");
    CHECK (bypass != nullptr && bypass->getName (64) == "Bypass");

    CHECK_NEAR (plainValue (state, ledelai::ParamID::level), ledelai::Defaults::level, 1.0e-4);
    CHECK_NEAR (plainValue (state, ledelai::ParamID::blend), ledelai::Defaults::blend, 1.0e-4);
    CHECK_NEAR (plainValue (state, ledelai::ParamID::feedback), ledelai::Defaults::feedback, 1.0e-4);
    CHECK_NEAR (plainValue (state, ledelai::ParamID::delay), ledelai::Defaults::delay, 1.0e-2);
    CHECK_NEAR (plainValue (state, ledelai::ParamID::modulation), ledelai::Defaults::modulation, 1.0e-4);
    CHECK (plainValue (state, ledelai::ParamID::vibrato) < 0.5f);
    CHECK (plainValue (state, ledelai::ParamID::bypass) < 0.5f);

    // Physical conversions.
    CHECK_NEAR (ledelai::Params::levelToGain (0.0f), 0.0f, 1.0e-6);
    CHECK_NEAR (ledelai::Params::levelToGain (5.5f), 1.0f, 0.005f);
    CHECK_NEAR (ledelai::Params::levelToGain (10.0f), 2.0f, 1.0e-5);
    CHECK (ledelai::Params::levelToGain (10.0f) > ledelai::Params::levelToGain (7.5f));
    CHECK_NEAR (ledelai::Params::blendToWet (0.0f), 0.0f, 1.0e-6);
    CHECK_NEAR (ledelai::Params::blendToWet (5.0f), 0.5f, 1.0e-6);
    CHECK_NEAR (ledelai::Params::blendToWet (10.0f), 1.0f, 1.0e-6);
    CHECK_NEAR (ledelai::Params::feedbackToGain (0.0f), 0.0f, 1.0e-6);
    CHECK_NEAR (ledelai::Params::feedbackToGain (10.0f), 0.93f, 1.0e-5);
    CHECK (ledelai::Params::feedbackToGain (10.0f) < 1.0f);
    CHECK_NEAR (ledelai::Params::modulationToSeconds (0.0f), 0.0f, 1.0e-7);
    CHECK_NEAR (ledelai::Params::modulationToSeconds (10.0f), 0.0045f, 1.0e-6);

    // Delay taper: 20..600 ms with 135 ms near the middle of the travel.
    CHECK (delay != nullptr);

    if (delay != nullptr)
    {
        const auto& range = delay->getNormalisableRange();
        CHECK_NEAR (range.start, 20.0f, 1.0e-4);
        CHECK_NEAR (range.end, 600.0f, 1.0e-4);
        CHECK_NEAR (range.convertFrom0to1 (range.convertTo0to1 (135.0f)), 135.0f, 1.0f);
        CHECK (range.convertTo0to1 (135.0f) > 0.3f);
        CHECK (range.convertTo0to1 (135.0f) < 0.7f);
        CHECK_NEAR (range.convertFrom0to1 (0.0f), 20.0f, 1.0e-3);
        CHECK_NEAR (range.convertFrom0to1 (1.0f), 600.0f, 1.0e-2);
    }

    // Display formatting.
    CHECK (ledelai::Params::formatLevel (5.5f) == "0.0 dB");
    CHECK (ledelai::Params::formatLevel (10.0f) == "+6.0 dB");
    CHECK (ledelai::Params::formatLevel (0.0f) == "-inf dB");
    CHECK (ledelai::Params::formatBlend (5.0f) == "50 %");
    CHECK (ledelai::Params::formatFeedback (10.0f) == "93 %");
    CHECK (ledelai::Params::formatDelay (85.24f) == "85.2 ms");
    CHECK (ledelai::Params::formatDelay (300.0f) == "300 ms");
    CHECK (ledelai::Params::formatDelay (1000.0f) == "600 ms");
    CHECK (ledelai::Params::formatModulation (2.5f) == "25 %");
    CHECK (ledelai::Params::formatVibrato (false) == "Chorus");
    CHECK (ledelai::Params::formatVibrato (true) == "Vibrato");
    CHECK (ledelai::Params::formatBypass (false) == "Active");
    CHECK (ledelai::Params::formatBypass (true) == "Bypassed");

    if (level != nullptr)
        CHECK (level->getText (level->convertTo0to1 (5.5f), 32) == "0.0 dB");

    if (bypass != nullptr)
        CHECK (bypass->getText (bypass->convertTo0to1 (0.0f), 32) == "Active");

    // The host bypass parameter is the footswitch parameter itself.
    CHECK (processor.getBypassParameter() != nullptr);
    CHECK (processor.getBypassParameter() == state.getParameter (ledelai::ParamID::bypass));
}

void testStateRoundTrip()
{
    ledelai::LeDelaiAudioProcessor source;
    auto& sourceState = source.getValueTreeState();

    setPlainValue (sourceState, ledelai::ParamID::level, 7.2f);
    setPlainValue (sourceState, ledelai::ParamID::blend, 3.3f);
    setPlainValue (sourceState, ledelai::ParamID::feedback, 6.5f);
    setPlainValue (sourceState, ledelai::ParamID::delay, 421.5f);
    setPlainValue (sourceState, ledelai::ParamID::modulation, 8.1f);
    setPlainValue (sourceState, ledelai::ParamID::vibrato, 1.0f);
    setPlainValue (sourceState, ledelai::ParamID::bypass, 1.0f);

    juce::MemoryBlock blob;
    source.getStateInformation (blob);
    CHECK (blob.getSize() > 0);

    ledelai::LeDelaiAudioProcessor restored;
    restored.setStateInformation (blob.getData(), static_cast<int> (blob.getSize()));

    auto& restoredState = restored.getValueTreeState();

    CHECK_NEAR (plainValue (restoredState, ledelai::ParamID::level), 7.2f, 1.0e-3);
    CHECK_NEAR (plainValue (restoredState, ledelai::ParamID::blend), 3.3f, 1.0e-3);
    CHECK_NEAR (plainValue (restoredState, ledelai::ParamID::feedback), 6.5f, 1.0e-3);
    CHECK_NEAR (plainValue (restoredState, ledelai::ParamID::delay), 421.5f, 2.0e-1);
    CHECK_NEAR (plainValue (restoredState, ledelai::ParamID::modulation), 8.1f, 1.0e-3);
    CHECK (plainValue (restoredState, ledelai::ParamID::vibrato) > 0.5f);
    CHECK (plainValue (restoredState, ledelai::ParamID::bypass) > 0.5f);

    // Garbage input must be ignored safely.
    const char junk[] = "not a valid state";
    restored.setStateInformation (junk, static_cast<int> (sizeof (junk)));
    CHECK_NEAR (plainValue (restoredState, ledelai::ParamID::level), 7.2f, 1.0e-3);
}

void testBusesAndHostBypass()
{
    ledelai::LeDelaiAudioProcessor processor;
    auto& state = processor.getValueTreeState();

    auto makeLayout = [] (juce::AudioChannelSet input, juce::AudioChannelSet output)
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (input);
        layout.outputBuses.add (output);
        return layout;
    };

    CHECK (processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::mono(),
                                                         juce::AudioChannelSet::mono())));
    CHECK (processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::stereo(),
                                                         juce::AudioChannelSet::stereo())));
    CHECK (! processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::stereo(),
                                                            juce::AudioChannelSet::mono())));
    CHECK (! processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::mono(),
                                                            juce::AudioChannelSet::stereo())));
    CHECK (! processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::create5point1(),
                                                            juce::AudioChannelSet::create5point1())));

    processor.prepareToPlay (48000.0, 512);
    setPlainValue (state, ledelai::ParamID::blend, 10.0f);
    setPlainValue (state, ledelai::ParamID::delay, 25.0f);
    setPlainValue (state, ledelai::ParamID::modulation, 0.0f);
    setPlainValue (state, ledelai::ParamID::feedback, 0.0f);

    auto* bypass = processor.getBypassParameter();
    CHECK (bypass != nullptr);

    if (bypass == nullptr)
        return;

    // 1. Bypassed: after the 8 ms crossfade the output is the untouched dry input.
    bypass->setValueNotifyingHost (1.0f);
    CHECK (state.getRawParameterValue (ledelai::ParamID::bypass)->load() > 0.5f);

    constexpr int blockSize = 512;
    juce::MidiBuffer midi;

    {
        juce::AudioBuffer<float> settle (2, blockSize);
        settle.clear();
        processor.processBlock (settle, midi);
        processor.processBlock (settle, midi);
    }

    {
        juce::AudioBuffer<float> buffer (2, 2048);
        fillSine (buffer, 48000.0, 330.0, 0.25f, 1000.0);
        juce::AudioBuffer<float> original;
        original.makeCopyOf (buffer);

        processor.processBlock (buffer, midi);

        auto worstDifference = 0.0f;

        for (int channel = 0; channel < 2; ++channel)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                worstDifference = juce::jmax (worstDifference,
                                              std::abs (buffer.getSample (channel, i)
                                                        - original.getSample (channel, i)));

        CHECK_NEAR (worstDifference, 0.0f, 1.0e-6f);
    }

    // 2. Back to Active through the host bypass parameter: the delay returns.
    bypass->setValueNotifyingHost (0.0f);
    CHECK (state.getRawParameterValue (ledelai::ParamID::bypass)->load() < 0.5f);

    {
        juce::AudioBuffer<float> settle (2, blockSize);
        settle.clear();
        processor.processBlock (settle, midi);
        processor.processBlock (settle, midi);
        processor.processBlock (settle, midi);
    }

    {
        juce::AudioBuffer<float> buffer (2, 4096);
        buffer.clear();
        // Impulse on both channels: the wet-only echo at 25 ms is 1200 samples later.
        buffer.setSample (0, 0, 0.5f);
        buffer.setSample (1, 0, 0.5f);

        processor.processBlock (buffer, midi);

        const auto dry = std::abs (buffer.getSample (0, 0));
        const auto echo = peakInWindow (buffer, 0, 1150, 1250);
        CHECK (dry < 0.10f);                 // wet-only blend removes the dry signal
        CHECK (echo > 0.15f);                // the first echo is present
    }
}

void testBypassTransparencyDirect()
{
    ledelai::dsp::DelayEngine engine;
    engine.prepare (48000.0, 256);

    auto params = makeEngineParams();
    params.levelGain = 2.0f;
    params.wetMix = 1.0f;
    params.feedback = 0.8f;
    params.vibrato = true;
    params.bypassed = true;
    engine.setParameters (params);
    engine.reset();

    juce::AudioBuffer<float> buffer (2, 4096);
    fillSine (buffer, 48000.0, 440.0, 0.3f);

    juce::AudioBuffer<float> original;
    original.makeCopyOf (buffer);

    engine.process (buffer);

    auto worst = 0.0f;

    for (int channel = 0; channel < 2; ++channel)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            worst = juce::jmax (worst, std::abs (buffer.getSample (channel, i)
                                                 - original.getSample (channel, i)));

    CHECK_NEAR (worst, 0.0f, 1.0e-6f);

    // Switching away from bypass without resetting crossfades click-free.
    params.bypassed = false;
    engine.setParameters (params);

    juce::AudioBuffer<float> second (2, 1024);
    fillSine (second, 48000.0, 440.0, 0.3f, 4096.0);
    engine.process (second);

    auto maxJump = 0.0f;

    for (int i = 1; i < second.getNumSamples(); ++i)
        maxJump = juce::jmax (maxJump, std::abs (second.getSample (0, i) - second.getSample (0, i - 1)));

    CHECK (maxJump < 0.25f); // a 440 Hz sine at 0.3 has a natural step of ~0.02
    CHECK (second.getMagnitude (0, second.getNumSamples()) > 0.05f);
}

void testDelayTimingAndDryRemoval()
{
    // 1. Impulse timing at 100 ms with no modulation: first wet arrival is exact.
    {
        ledelai::dsp::DelayEngine engine;
        engine.prepare (48000.0, 512);

        auto params = makeEngineParams();
        params.delaySeconds = 0.1f;
        params.wetMix = 1.0f;
        params.feedback = 0.0f;
        params.modDepthSeconds = 0.0f;
        engine.setParameters (params);
        engine.reset();

        constexpr int numSamples = 7200;
        juce::AudioBuffer<float> buffer (2, numSamples);
        buffer.clear();
        buffer.setSample (0, 0, 0.5f);
        buffer.setSample (1, 0, 0.5f);

        engine.process (buffer);

        int firstArrival = -1;

        for (int i = 0; i < numSamples; ++i)
        {
            if (std::abs (buffer.getSample (0, i)) > 1.0e-4f)
            {
                firstArrival = i;
                break;
            }
        }

        CHECK (firstArrival == 4800);
        CHECK (std::abs (buffer.getSample (0, 4799)) < 1.0e-9f);

        // Dry signal is removed if wet knob is at 100 %. (Wet-only mix.)
        CHECK (std::abs (buffer.getSample (0, 0)) < 0.5f);

        // Energy is present at all in the delayed region.
        CHECK (peakInWindow (buffer, 0, 4790, 4900) > 0.15f);
    }

    // 2. Chorus keeps the dry signal, Vibrato removes it.
    {
        constexpr double sampleRate = 48000.0;
        constexpr int numSamples = 4800; // 100 ms, shorter than the 250 ms delay

        auto run = [&] (bool vibrato, juce::AudioBuffer<float>& out)
        {
            ledelai::dsp::DelayEngine engine;
            engine.prepare (sampleRate, 512);

            auto params = makeEngineParams();
            params.delaySeconds = 0.25f;
            params.wetMix = 0.5f;
            params.feedback = 0.0f;
            params.modDepthSeconds = 0.0f;
            params.vibrato = vibrato;
            params.levelGain = 1.0f;
            engine.setParameters (params);
            engine.reset();

            out.setSize (2, numSamples);
            fillSine (out, sampleRate, 500.0, 0.4f);
            engine.process (out);
        };

        juce::AudioBuffer<float> chorus;
        juce::AudioBuffer<float> vibrato;
        run (false, chorus);
        run (true, vibrato);

        const auto chorusRms = bufferRms (chorus, 480, 3840);
        const auto vibratoRms = bufferRms (vibrato, 480, 3840);

        // Chorus: 50 % of a 0.4-peak sine at unity level => 0.2 peak = 0.1414 RMS.
        CHECK_NEAR (chorusRms, 0.4f / std::sqrt (2.0f) * 0.5f, 0.015f);
        // Vibrato: no dry, and the echo has not arrived yet.
        CHECK (vibratoRms < 0.001f);
        CHECK (chorusRms > vibratoRms * 20.0f);
    }
}

void testFeedbackRepeats()
{
    constexpr double sampleRate = 48000.0;
    constexpr int delaySamples = 2400; // 50 ms
    constexpr int numSamples = delaySamples * 5 + 400;

    auto run = [&] (float feedbackGain, juce::AudioBuffer<float>& out)
    {
        ledelai::dsp::DelayEngine engine;
        engine.prepare (sampleRate, 512);

        auto params = makeEngineParams();
        params.delaySeconds = 0.05f;
        params.wetMix = 1.0f;
        params.feedback = feedbackGain;
        params.modDepthSeconds = 0.0f;
        params.vibrato = true;
        params.levelGain = 1.0f;
        engine.setParameters (params);
        engine.reset();

        out.setSize (2, numSamples);
        out.clear();
        out.setSample (0, 0, 0.3f);
        out.setSample (1, 0, 0.3f);
        engine.process (out);
    };

    juce::AudioBuffer<float> none;
    run (0.0f, none);

    const auto firstNone = peakInWindow (none, 0, delaySamples - 60, delaySamples + 260);
    const auto secondNone = peakInWindow (none, 0, 2 * delaySamples - 60, 2 * delaySamples + 260);
    CHECK (firstNone > 0.05f);
    CHECK (secondNone < firstNone * 0.08f); // no regeneration: only the DC blocker tail

    juce::AudioBuffer<float> medium;
    run (0.5f, medium);

    const auto first = peakInWindow (medium, 0, delaySamples - 60, delaySamples + 260);
    const auto second = peakInWindow (medium, 0, 2 * delaySamples - 60, 2 * delaySamples + 260);
    const auto third = peakInWindow (medium, 0, 3 * delaySamples - 60, 3 * delaySamples + 260);

    // Each trip around the loop adds the bucket-brigade low-pass again, so the
    // peak of each repeat falls faster than the bare feedback gain.
    CHECK (first > 0.03f);
    CHECK (second > 0.06f * first);
    CHECK (second < 0.60f * first);
    CHECK (third > 0.005f * first);
    CHECK (third < second);

    // Both channels repeat identically for identical input.
    auto maxChannelDelta = 0.0f;

    for (int i = 0; i < numSamples; ++i)
        maxChannelDelta = juce::jmax (maxChannelDelta,
                                      std::abs (medium.getSample (0, i) - medium.getSample (1, i)));

    CHECK_NEAR (maxChannelDelta, 0.0f, 1.0e-6f);

    // Higher feedback => louder later repeats.
    juce::AudioBuffer<float> high;
    run (0.8f, high);
    const auto thirdHigh = peakInWindow (high, 0, 3 * delaySamples - 60, 3 * delaySamples + 260);
    CHECK (thirdHigh > third);
}

void testLevelGainAndMute()
{
    constexpr double sampleRate = 48000.0;

    auto processAtLevel = [&] (float gain, bool bypassed = false)
    {
        ledelai::dsp::DelayEngine engine;
        engine.prepare (sampleRate, 512);

        auto params = makeEngineParams();
        params.levelGain = gain;
        params.wetMix = 0.0f; // dry only, so the result reflects the Level stage
        params.feedback = 0.0f;
        params.delaySeconds = 0.02f;
        params.modDepthSeconds = 0.0f;
        params.bypassed = bypassed;
        engine.setParameters (params);
        engine.reset();

        juce::AudioBuffer<float> buffer (2, 4800);
        fillSine (buffer, sampleRate, 400.0, 0.12f);
        engine.process (buffer);
        return bufferRms (buffer, 1000, 3000);
    };

    const auto unity = processAtLevel (1.0f);
    const auto doubled = processAtLevel (2.0f);
    const auto muted = processAtLevel (0.0f);
    const auto bypassed = processAtLevel (0.0f, true);

    CHECK_NEAR (unity, 0.12f / std::sqrt (2.0f), 0.006f);
    CHECK_NEAR (doubled, 2.0f * unity, 0.012f);
    CHECK (muted < 1.0e-7f);
    CHECK_NEAR (bypassed, 0.12f / std::sqrt (2.0f), 0.006f);

    // Processor-level Level conversion too (default 5.5 is unity).
    ledelai::LeDelaiAudioProcessor processor;
    auto& state = processor.getValueTreeState();
    processor.prepareToPlay (sampleRate, 512);

    setPlainValue (state, ledelai::ParamID::blend, 0.0f);
    setPlainValue (state, ledelai::ParamID::modulation, 0.0f);

    auto measureProcessor = [&] (float levelKnob)
    {
        setPlainValue (state, ledelai::ParamID::level, levelKnob);

        juce::AudioBuffer<float> warmup (2, 512);
        warmup.clear();
        juce::MidiBuffer midi;
        processor.processBlock (warmup, midi);
        processor.processBlock (warmup, midi);

        juce::AudioBuffer<float> buffer (2, 4800);
        fillSine (buffer, sampleRate, 400.0, 0.1f, 4096.0);
        processor.processBlock (buffer, midi);
        return bufferRms (buffer, 1000, 3000);
    };

    const auto atUnityDefault = measureProcessor (5.5f);
    const auto atMax = measureProcessor (10.0f);
    const auto atZero = measureProcessor (0.0f);

    CHECK_NEAR (atUnityDefault, 0.1f / std::sqrt (2.0f), 0.006f);
    CHECK_NEAR (atMax, 2.0f * atUnityDefault, 0.01f);
    CHECK (atZero < 1.0e-7f);
}

void testModulationOscillator()
{
    // With a fixed delay and modulation turned up, the delay time wobbles: an
    // impulse's echo becomes a slightly smeared, pitch-modulated replica.
    constexpr double sampleRate = 48000.0;

    auto processImpulse = [&] (float modDepthSeconds, int impulseAt, int numSamples)
    {
        ledelai::dsp::DelayEngine engine;
        engine.prepare (sampleRate, 512);

        auto params = makeEngineParams();
        params.delaySeconds = 0.05f;
        params.wetMix = 1.0f;
        params.feedback = 0.0f;
        params.modDepthSeconds = modDepthSeconds;
        params.vibrato = true;
        engine.setParameters (params);
        engine.reset();

        juce::AudioBuffer<float> buffer (2, numSamples);
        buffer.clear();
        buffer.setSample (0, impulseAt, 0.25f);
        engine.process (buffer);
        return buffer;
    };

    // No modulation: echo energy is concentrated around 2400 samples.
    {
        const auto dry = processImpulse (0.0f, 0, 7200);
        const auto early = peakInWindow (dry, 0, 2380, 2420);
        const auto late = peakInWindow (dry, 0, 4200, 4800);
        CHECK (early > 0.1f);
        CHECK (late < early * 0.05f);
    }

    // Full modulation: the echo arrives earlier or later depending on LFO phase,
    // but remains a clean single echo (no feedback) with bounded level.
    {
        constexpr int impulseAt = 12000; // quarter of the 1.15 Hz LFO cycle
        const auto modulated = processImpulse (0.0045f, impulseAt, 24000);

        auto peak = 0.0f;
        auto peakIndex = 0;

        for (int i = impulseAt + 2000; i < impulseAt + 2800; ++i)
        {
            const auto value = std::abs (modulated.getSample (0, i));

            if (value > peak)
            {
                peak = value;
                peakIndex = i;
            }
        }

        CHECK (peak > 0.1f);
        CHECK (peakIndex != impulseAt + 2400); // the read pointer moved with the LFO
        CHECK (peakIndex > impulseAt + 2200);
        CHECK (peakIndex < impulseAt + 2650);
    }
}

void testStabilityAcrossSampleRates()
{
    const double sampleRates[] = { 44100.0, 48000.0, 96000.0, 192000.0 };
    constexpr int blockSize = 256;

    for (const auto sampleRate : sampleRates)
    {
        ledelai::dsp::DelayEngine engine;
        engine.prepare (sampleRate, blockSize);

        auto params = makeEngineParams();
        params.levelGain = 2.0f;
        params.wetMix = 1.0f;
        params.feedback = 0.93f;
        params.delaySeconds = 0.02f;
        params.modDepthSeconds = 0.0045f;
        params.vibrato = true;
        params.bypassed = false;
        engine.setParameters (params);
        engine.reset();

        const auto totalSamples = static_cast<int> (sampleRate * 1.5);
        auto maxMagnitude = 0.0f;
        auto allFinite = true;
        auto finitePeakOk = true;
        double phase = 0.0;
        double noiseState = 12345.0;

        for (int offset = 0; offset < totalSamples; offset += blockSize)
        {
            const auto count = juce::jmin (blockSize, totalSamples - offset);
            juce::AudioBuffer<float> buffer (2, count);

            for (int i = 0; i < count; ++i)
            {
                phase += 2.0 * kPi * 220.0 / sampleRate;
                noiseState = std::fmod (noiseState * 1103515245.0 + 12345.0, 2147483648.0);
                const auto noise = static_cast<float> (noiseState / 2147483648.0 - 0.5);

                // A very hot signal: 0.95 sine + noise. The limiter must hold it.
                const auto value = 0.95f * static_cast<float> (std::sin (phase)) + 0.12f * noise;
                buffer.setSample (0, i, value);
                buffer.setSample (1, i, -value);
            }

            engine.process (buffer);

            for (int channel = 0; channel < 2; ++channel)
            {
                for (int i = 0; i < count; ++i)
                {
                    const auto value = buffer.getSample (channel, i);

                    if (! std::isfinite (value))
                        allFinite = false;

                    maxMagnitude = juce::jmax (maxMagnitude, std::abs (value));
                }
            }
        }

        CHECK (allFinite);

        if (maxMagnitude > 1.001f || ! std::isfinite (maxMagnitude))
            finitePeakOk = false;

        CHECK (finitePeakOk);
        CHECK (maxMagnitude > 0.1f); // the engine actually produced signal

        // Longest delay at each sample rate still fits and responds.
        params.delaySeconds = 0.6f;
        params.feedback = 0.0f;
        params.modDepthSeconds = 0.0f;
        params.levelGain = 1.0f;
        engine.setParameters (params);
        engine.reset();

        const auto delaySamples = static_cast<int> (std::round (0.6 * sampleRate));
        const auto tailSamples = delaySamples + static_cast<int> (sampleRate * 0.1);
        juce::AudioBuffer<float> tail (2, tailSamples);
        tail.clear();
        tail.setSample (0, 0, 0.25f);
        engine.process (tail);

        double echoEnergy = 0.0;
        const auto echoEnd = juce::jmin (tailSamples - 1,
                                         delaySamples + static_cast<int> (sampleRate * 0.05));

        for (int i = delaySamples - 4; i <= echoEnd; ++i)
            echoEnergy += std::abs (static_cast<double> (tail.getSample (0, i)));

        double preEchoEnergy = 0.0;

        for (int i = 0; i < delaySamples - 4; ++i)
            preEchoEnergy += std::abs (static_cast<double> (tail.getSample (0, i)));

        CHECK (echoEnergy > 0.1);
        CHECK (preEchoEnergy < 1.0e-4);
    }
}

void testOverloadIndicator()
{
    ledelai::dsp::DelayEngine engine;
    engine.prepare (48000.0, 256);

    auto params = makeEngineParams();
    params.levelGain = 2.0f;
    params.wetMix = 0.0f; // dry path
    params.delaySeconds = 0.05f;
    params.modDepthSeconds = 0.0f;
    engine.setParameters (params);
    engine.reset();

    CHECK (engine.getOverloadActivity() < 0.01f);

    // Quiet material does not light the lamp.
    {
        juce::AudioBuffer<float> quiet (2, 256);
        fillSine (quiet, 48000.0, 300.0, 0.1f);
        engine.process (quiet);
        engine.process (quiet);
        CHECK (engine.getOverloadActivity() < 0.01f);
    }

    // Hot material lights it.
    {
        juce::AudioBuffer<float> hot (2, 256);
        fillSine (hot, 48000.0, 300.0, 0.5f); // gain 2 => 1.0 before the limiter
        engine.process (hot);
        CHECK (engine.getOverloadActivity() > 0.9f);
    }

    // It fades after the signal stops.
    {
        juce::AudioBuffer<float> silence (2, 4096);
        silence.clear();

        for (int i = 0; i < 12; ++i)
            engine.process (silence);

        CHECK (engine.getOverloadActivity() < 0.35f);
    }

    // reset() clears the activity.
    engine.reset();
    CHECK (engine.getOverloadActivity() < 1.0e-6f);

    // Same behaviour through the processor (used by the editor lamp).
    ledelai::LeDelaiAudioProcessor processor;
    auto& state = processor.getValueTreeState();
    processor.prepareToPlay (48000.0, 256);
    setPlainValue (state, ledelai::ParamID::level, 10.0f);
    setPlainValue (state, ledelai::ParamID::blend, 0.0f);
    setPlainValue (state, ledelai::ParamID::modulation, 0.0f);

    {
        juce::AudioBuffer<float> settle (2, 512);
        settle.clear();
        juce::MidiBuffer midi;
        processor.processBlock (settle, midi);

        juce::AudioBuffer<float> hot (2, 512);
        fillSine (hot, 48000.0, 300.0, 0.6f);
        processor.processBlock (hot, midi);
        CHECK (processor.getEngine().getOverloadActivity() > 0.5f);
    }
}

} // namespace

//==============================================================================
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    const std::vector<std::pair<juce::String, std::function<void()>>> tests {
        { "Parameters, conversions and metadata", testParametersAndMetadata },
        { "APVTS state round trip", testStateRoundTrip },
        { "Buses and host bypass parameter", testBusesAndHostBypass },
        { "Bypass transparency and crossfade", testBypassTransparencyDirect },
        { "Delay timing, dry removal and Chorus/Vibrato", testDelayTimingAndDryRemoval },
        { "Feedback repeats and decay", testFeedbackRepeats },
        { "Level gain, mute and unity default", testLevelGainAndMute },
        { "Modulation oscillator sweeps the delay tap", testModulationOscillator },
        { "Stability across sample rates", testStabilityAcrossSampleRates },
        { "OverLoad lamp activity", testOverloadIndicator }
    };

    std::cout << "LeDelai " << ledelai::versionString << " smoke tests\n";
    std::cout << "----------------------------------------\n";

    auto failedTests = 0;

    for (const auto& [name, function] : tests)
    {
        currentTestFailures = 0;
        function();

        if (currentTestFailures == 0)
        {
            std::cout << "PASS  " << name << "\n";
        }
        else
        {
            ++failedTests;
            std::cout << "FAIL  " << name << " (" << currentTestFailures << " failure(s))\n";
        }
    }

    std::cout << "----------------------------------------\n";

    if (failedTests > 0)
    {
        std::cout << failedTests << " test(s) failed\n";
        return 1;
    }

    std::cout << "All " << tests.size() << " tests passed\n";
    return 0;
}
