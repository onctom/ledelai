#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <vector>

namespace ledelai::dsp
{
//==============================================================================
/** Plain snapshot of the front-panel controls in DSP units. */
struct EngineParams
{
    float levelGain        = 1.0f;   // linear output gain
    float wetMix           = 0.5f;   // 0 = dry, 1 = wet
    float feedback         = 0.2f;   // 0 .. ~0.93
    float delaySeconds     = 0.3f;   // 0.02 .. 0.6
    float modDepthSeconds  = 0.001f; // peak bucket-brigade clock modulation
    bool  vibrato          = false;  // false = Chorus, true = Vibrato
    bool  bypassed         = false;
};

//==============================================================================
/**
    Bucket-brigade style analog delay with a fixed-rate modulation oscillator.

    Signal flow per channel:
        input -> DC blocker -> pre-emphasis -> BBD write stage (soft saturation
        plus feedback) -> fractional delay line -> delay-dependent low-pass and
        de-emphasis -> wet/dry mix (Chorus) or wet only (Vibrato) -> Level ->
        soft limiter -> click-free bypass crossfade.

    The modulation oscillator sweeps the read pointer of the delay line, just
    as the clock ripple of a bucket-brigade device does in the original pedal.
*/
class DelayEngine
{
public:
    static constexpr int   maxChannels      = 2;
    static constexpr int   maxDelayMs       = 600;
    static constexpr int   minDelayMs       = 20;
    static constexpr float maxDelaySeconds  = static_cast<float> (maxDelayMs) / 1000.0f;
    static constexpr float minDelaySeconds  = static_cast<float> (minDelayMs) / 1000.0f;
    static constexpr float maxModDepthSecs  = 0.0045f;
    static constexpr float lfoRateHz        = 1.15f;
    static constexpr float overloadThreshold = 0.82f;

    DelayEngine() = default;

    /** Allocates the delay buffers and resets all state. Real-time safe afterwards. */
    void prepare (double newSampleRate, int maximumBlockSize);

    /** Clears the delay lines and filters, and snaps smoothers to their targets. */
    void reset();

    /** Sets the target values. All audible changes are smoothed internally. */
    void setParameters (const EngineParams& newParams) noexcept;

    /** Processes the buffer in place. Supports mono or stereo buffers. */
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    /** Smoothed overload activity (1 = hot, decays to 0). Used by the panel LED. */
    float getOverloadActivity() const noexcept
    {
        return overloadActivity.load (std::memory_order_relaxed);
    }

    double getSampleRate() const noexcept { return sampleRate; }
    bool isPrepared() const noexcept { return prepared; }

private:
    struct ChannelState
    {
        std::vector<float> delayLine;

        // Input conditioning and bucket-brigade write stage.
        float inDcInput = 0.0f;
        float inDcOutput = 0.0f;
        float preLowpass = 0.0f;

        // Delay-line output filtering and DC blocking.
        float toneLowpass1 = 0.0f;
        float toneLowpass2 = 0.0f;
        float wetDcInput = 0.0f;
        float wetDcOutput = 0.0f;
    };

    float readDelay (const ChannelState& channel, float delayInSamples) const noexcept;

    double sampleRate = 48000.0;
    int bufferSize = 0;
    int bufferMask = 0;
    int writeIndex = 0;
    bool prepared = false;

    std::array<ChannelState, maxChannels> channels {};
    int numChannelsInUse = 0;

    // Modulation oscillator and control-rate filter coefficients.
    double lfoPhase = 0.0;
    float inputDcCoefficient = 0.999f;
    float preEmphasisCoefficient = 0.03f;
    float wetDcCoefficient = 0.9985f;
    float toneCoefficient = 0.5f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> feedbackSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> delaySmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> modDepthSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> vibratoSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassSmoothed;

    float overloadHold = 0.0f;
    std::atomic<float> overloadActivity { 0.0f };

    JUCE_LEAK_DETECTOR (DelayEngine)
};
} // namespace ledelai::dsp
