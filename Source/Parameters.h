#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ledelai
{
//==============================================================================
/** Parameter identifiers shared by the processor, editor, DSP and tests. */
namespace ParamID
{
inline constexpr const char* level      = "level";
inline constexpr const char* blend      = "blend";
inline constexpr const char* feedback   = "feedback";
inline constexpr const char* delay      = "delay";
inline constexpr const char* modulation = "modulation";
inline constexpr const char* vibrato    = "vibrato";
inline constexpr const char* bypass     = "bypass";
} // namespace ParamID

//==============================================================================
/** Factory defaults, shared by the parameter layout, editor and tests. */
namespace Defaults
{
inline constexpr float level      = 5.5f;
inline constexpr float blend      = 5.0f;
inline constexpr float feedback   = 3.0f;
inline constexpr float delay      = 300.0f;
inline constexpr float modulation = 2.5f;
inline constexpr bool  vibrato    = false; // Chorus
inline constexpr bool  bypass     = false; // Active
} // namespace Defaults

//==============================================================================
/** Panel markings, physical ranges and conversions used by the DSP. */
namespace Params
{
inline constexpr float knobMin = 0.0f;
inline constexpr float knobMax = 10.0f;

inline constexpr float delayMinMs = 20.0f;
inline constexpr float delayMaxMs = 600.0f;
inline constexpr float delaySkewCentreMs = 135.0f;

/** Peak bucket-brigade clock modulation at full Chorus/Vibrato travel. */
inline constexpr float maxModDepthMs = 4.5f;

/** Fixed sweep speed of the vintage modulation oscillator. */
inline constexpr float lfoRateHz = 1.15f;

/** Delay-time control taper, shared by the parameter layout and editor. */
juce::NormalisableRange<float> makeDelayRange();

/** Level knob (0..10) to linear output gain. 5.5 is unity, 10 is +6 dB. */
float levelToGain (float knobValue) noexcept;

/** Blend knob (0..10) to wet proportion (0 = dry, 1 = wet). */
float blendToWet (float knobValue) noexcept;

/** Feedback knob (0..10) to regeneration gain (0 .. 0.93). */
float feedbackToGain (float knobValue) noexcept;

/** Chorus/Vibrato knob (0..10) to peak delay modulation in seconds. */
float modulationToSeconds (float knobValue) noexcept;

juce::String formatLevel (float knobValue);
juce::String formatBlend (float knobValue);
juce::String formatFeedback (float knobValue);
juce::String formatDelay (float milliseconds);
juce::String formatModulation (float knobValue);
juce::String formatVibrato (bool vibratoEnabled);
juce::String formatBypass (bool bypassed);
} // namespace Params

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
} // namespace ledelai
