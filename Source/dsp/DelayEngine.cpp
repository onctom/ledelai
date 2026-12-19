#include "dsp/DelayEngine.h"

#include <algorithm>
#include <cmath>

namespace ledelai::dsp
{
namespace
{
constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
constexpr float kInputDrive = 0.9f;
constexpr float kPreEmphasis = 0.35f;
constexpr float kOvershootKnee = 0.18f; // limiter ceiling = threshold + knee = 1.0
constexpr float kToneCutoffLongMs = 3000.0f;
constexpr float kToneCutoffShortMs = 7000.0f;

inline float softSat (float x) noexcept
{
    return std::tanh (x * kInputDrive) / kInputDrive;
}

/** Transparent below the overload threshold, smoothly limited towards 1.0 above it. */
inline float softLimit (float x) noexcept
{
    const auto magnitude = std::abs (x);

    if (magnitude <= DelayEngine::overloadThreshold)
        return x;

    const auto excess = magnitude - DelayEngine::overloadThreshold;
    const auto limited = DelayEngine::overloadThreshold
                         + kOvershootKnee * std::tanh (excess / kOvershootKnee);
    return std::copysign (limited, x);
}

inline float onePoleCoefficient (double sr, float frequencyHz) noexcept
{
    return 1.0f - std::exp (-kTwoPi * frequencyHz / static_cast<float> (sr));
}

inline float dcBlockerCoefficient (double sr, float frequencyHz) noexcept
{
    return std::exp (-kTwoPi * frequencyHz / static_cast<float> (sr));
}
} // namespace

//==============================================================================
void DelayEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    juce::ignoreUnused (maximumBlockSize);

    sampleRate = juce::jlimit (8000.0, 384000.0, newSampleRate);

    // Enough room for the longest delay, the deepest modulation and a safety
    // margin for fractional interpolation.
    const auto requiredSamples = static_cast<int> (
        std::ceil ((maxDelaySeconds + maxModDepthSecs + 0.01f) * static_cast<float> (sampleRate)));

    bufferSize = 1;

    while (bufferSize < requiredSamples)
        bufferSize <<= 1;

    bufferMask = bufferSize - 1;

    for (auto& channel : channels)
    {
        channel.delayLine.assign (static_cast<size_t> (bufferSize), 0.0f);
        channel.inDcInput = 0.0f;
        channel.inDcOutput = 0.0f;
        channel.preLowpass = 0.0f;
        channel.toneLowpass1 = 0.0f;
        channel.toneLowpass2 = 0.0f;
        channel.wetDcInput = 0.0f;
        channel.wetDcOutput = 0.0f;
    }

    inputDcCoefficient = dcBlockerCoefficient (sampleRate, 10.0f);
    preEmphasisCoefficient = onePoleCoefficient (sampleRate, 250.0f);
    wetDcCoefficient = dcBlockerCoefficient (sampleRate, 12.0f);
    toneCoefficient = onePoleCoefficient (sampleRate, 4500.0f);

    const auto sr = static_cast<float> (sampleRate);

    levelSmoothed.reset (sr, 0.015);
    wetSmoothed.reset (sr, 0.015);
    feedbackSmoothed.reset (sr, 0.018);
    delaySmoothed.reset (sr, 0.045);
    modDepthSmoothed.reset (sr, 0.030);
    vibratoSmoothed.reset (sr, 0.020);
    bypassSmoothed.reset (sr, 0.008);

    levelSmoothed.setCurrentAndTargetValue (1.0f);
    wetSmoothed.setCurrentAndTargetValue (0.5f);
    feedbackSmoothed.setCurrentAndTargetValue (0.2f);
    delaySmoothed.setCurrentAndTargetValue (0.3f * sr);
    modDepthSmoothed.setCurrentAndTargetValue (0.001f * sr);
    vibratoSmoothed.setCurrentAndTargetValue (0.0f);
    bypassSmoothed.setCurrentAndTargetValue (0.0f);

    prepared = true;
    reset();
}

void DelayEngine::reset()
{
    for (auto& channel : channels)
    {
        std::fill (channel.delayLine.begin(), channel.delayLine.end(), 0.0f);
        channel.inDcInput = 0.0f;
        channel.inDcOutput = 0.0f;
        channel.preLowpass = 0.0f;
        channel.toneLowpass1 = 0.0f;
        channel.toneLowpass2 = 0.0f;
        channel.wetDcInput = 0.0f;
        channel.wetDcOutput = 0.0f;
    }

    writeIndex = 0;
    lfoPhase = 0.0;
    overloadHold = 0.0f;
    overloadActivity.store (0.0f, std::memory_order_relaxed);

    // Do not replay an old parameter ramp after a transport reset.
    levelSmoothed.setCurrentAndTargetValue (levelSmoothed.getTargetValue());
    wetSmoothed.setCurrentAndTargetValue (wetSmoothed.getTargetValue());
    feedbackSmoothed.setCurrentAndTargetValue (feedbackSmoothed.getTargetValue());
    delaySmoothed.setCurrentAndTargetValue (delaySmoothed.getTargetValue());
    modDepthSmoothed.setCurrentAndTargetValue (modDepthSmoothed.getTargetValue());
    vibratoSmoothed.setCurrentAndTargetValue (vibratoSmoothed.getTargetValue());
    bypassSmoothed.setCurrentAndTargetValue (bypassSmoothed.getTargetValue());
}

void DelayEngine::setParameters (const EngineParams& params) noexcept
{
    const auto sr = static_cast<float> (sampleRate);
    const auto delaySeconds = juce::jlimit (minDelaySeconds, maxDelaySeconds, params.delaySeconds);
    const auto depthSeconds = juce::jlimit (0.0f, maxModDepthSecs, params.modDepthSeconds);

    levelSmoothed.setTargetValue (juce::jlimit (0.0f, 3.0f, params.levelGain));
    wetSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, params.wetMix));
    feedbackSmoothed.setTargetValue (juce::jlimit (0.0f, 0.95f, params.feedback));
    delaySmoothed.setTargetValue (delaySeconds * sr);
    modDepthSmoothed.setTargetValue (depthSeconds * sr);
    vibratoSmoothed.setTargetValue (params.vibrato ? 1.0f : 0.0f);
    bypassSmoothed.setTargetValue (params.bypassed ? 1.0f : 0.0f);
}

float DelayEngine::readDelay (const ChannelState& channel, float delayInSamples) const noexcept
{
    const auto size = static_cast<double> (bufferSize);
    auto readPosition = static_cast<double> (writeIndex) - static_cast<double> (delayInSamples);

    while (readPosition < 0.0)
        readPosition += size;

    while (readPosition >= size)
        readPosition -= size;

    const auto index = static_cast<int> (readPosition);
    const auto fraction = static_cast<float> (readPosition - static_cast<double> (index));

    const auto y0 = channel.delayLine[static_cast<size_t> ((index - 1) & bufferMask)];
    const auto y1 = channel.delayLine[static_cast<size_t> (index & bufferMask)];
    const auto y2 = channel.delayLine[static_cast<size_t> ((index + 1) & bufferMask)];
    const auto y3 = channel.delayLine[static_cast<size_t> ((index + 2) & bufferMask)];

    // Catmull-Rom cubic interpolation keeps the moving bucket-brigade tap clean.
    const auto c0 = y1;
    const auto c1 = 0.5f * (y2 - y0);
    const auto c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const auto c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    return ((c3 * fraction + c2) * fraction + c1) * fraction + c0;
}

//==============================================================================
void DelayEngine::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (! prepared || buffer.getNumSamples() == 0 || buffer.getNumChannels() == 0)
        return;

    numChannelsInUse = juce::jmin (buffer.getNumChannels(), maxChannels);
    const auto numSamples = buffer.getNumSamples();
    const auto sr = static_cast<float> (sampleRate);
    const auto lfoIncrement = static_cast<double> (lfoRateHz) / sampleRate;

    auto blockPeak = 0.0f;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto level      = levelSmoothed.getNextValue();
        const auto wetMix     = wetSmoothed.getNextValue();
        const auto feedback   = feedbackSmoothed.getNextValue();
        const auto delaySamps = delaySmoothed.getNextValue();
        const auto depthSamps = modDepthSmoothed.getNextValue();
        const auto vibratoMix = vibratoSmoothed.getNextValue();
        const auto bypassMix  = bypassSmoothed.getNextValue();

        // Fixed-rate modulation oscillator with a touch of analogue asymmetry.
        const auto phase = static_cast<float> (lfoPhase);
        const auto lfo = (std::sin (kTwoPi * phase)
                          + 0.04f * std::sin (2.0f * kTwoPi * phase + 0.5f)) / 1.04f;

        auto totalDelay = delaySamps + lfo * depthSamps;
        totalDelay = juce::jlimit (4.0f, static_cast<float> (bufferSize - 4), totalDelay);

        // Long delays run at a lower BBD clock and therefore lose more top end.
        const auto delayNorm = juce::jlimit (0.0f,
                                             1.0f,
                                             (delaySamps / sr - minDelaySeconds)
                                                 / (maxDelaySeconds - minDelaySeconds));
        const auto cutoffHz = kToneCutoffLongMs
                              * std::pow (kToneCutoffShortMs / kToneCutoffLongMs, 1.0f - delayNorm);
        toneCoefficient = onePoleCoefficient (sampleRate, cutoffHz);

        const auto dryGain = (1.0f - wetMix) * (1.0f - vibratoMix);
        const auto wetGain = wetMix;

        for (int channel = 0; channel < numChannelsInUse; ++channel)
        {
            auto& state = channels[static_cast<size_t> (channel)];
            const auto dry = buffer.getSample (channel, sample);

            // Read the bucket-brigade tap before writing the new input sample.
            const auto delayed = readDelay (state, totalDelay);

            // Delay-dependent bandwidth and de-emphasis of the pre-emphasis curve.
            state.toneLowpass1 += toneCoefficient * (delayed - state.toneLowpass1);
            state.toneLowpass2 += toneCoefficient * (state.toneLowpass1 - state.toneLowpass2);

            // Remove DC before the wet signal is mixed or fed back.
            const auto toneOut = state.toneLowpass2;
            const auto wet = toneOut - state.wetDcInput + wetDcCoefficient * state.wetDcOutput;
            state.wetDcInput = toneOut;
            state.wetDcOutput = wet;

            // Input DC blocker and gentle pre-emphasis (highs arrive brighter at the BBD).
            const auto dcBlocked = dry - state.inDcInput + inputDcCoefficient * state.inDcOutput;
            state.inDcInput = dry;
            state.inDcOutput = dcBlocked;

            state.preLowpass += preEmphasisCoefficient * (dcBlocked - state.preLowpass);
            const auto emphasized = dcBlocked + kPreEmphasis * (dcBlocked - state.preLowpass);

            // Bucket-brigade input stage: feedback sum and soft magnetic-style saturation.
            const auto bbdInput = softSat (emphasized + feedback * wet);
            state.delayLine[static_cast<size_t> (writeIndex)] = bbdInput;

            const auto mixed = level * (dryGain * dry + wetGain * wet);
            const auto limited = softLimit (mixed);
            const auto output = limited + (dry - limited) * bypassMix;

            if (bypassMix < 0.5f)
                blockPeak = juce::jmax (blockPeak, std::abs (mixed));

            buffer.setSample (channel, sample, output);
        }

        writeIndex = (writeIndex + 1) & bufferMask;
        lfoPhase += lfoIncrement;

        if (lfoPhase >= 1.0)
            lfoPhase -= 1.0;
    }

    if (blockPeak > overloadThreshold)
        overloadHold = 1.0f;
    else
        overloadHold *= std::pow (0.85f, static_cast<float> (numSamples) / 256.0f);

    if (overloadHold < 0.0005f)
        overloadHold = 0.0f;

    overloadActivity.store (overloadHold, std::memory_order_relaxed);
}
} // namespace ledelai::dsp
