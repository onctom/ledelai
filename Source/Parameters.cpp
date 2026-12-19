#include "Parameters.h"

#include <cmath>

namespace ledelai::Params
{
juce::NormalisableRange<float> makeDelayRange()
{
    juce::NormalisableRange<float> range (delayMinMs, delayMaxMs, 0.1f);
    range.setSkewForCentre (delaySkewCentreMs);
    return range;
}

float levelToGain (float knobValue) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knobValue) / knobMax;

    if (normalised <= 0.0001f)
        return 0.0f;

    // 0 = mute, 5.5 = unity (0 dB), 10 = +6 dB.
    return 2.0f * std::pow (normalised, 1.16f);
}

float blendToWet (float knobValue) noexcept
{
    return juce::jlimit (knobMin, knobMax, knobValue) / knobMax;
}

float feedbackToGain (float knobValue) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knobValue) / knobMax;
    return 0.93f * std::pow (normalised, 1.35f);
}

float modulationToSeconds (float knobValue) noexcept
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knobValue) / knobMax;
    return normalised * maxModDepthMs * 0.001f;
}

juce::String formatLevel (float knobValue)
{
    const auto gain = levelToGain (knobValue);

    if (gain <= 0.0001f)
        return "-inf dB";

    const auto db = 20.0f * std::log10 (gain);

    if (std::abs (db) < 0.05f)
        return "0.0 dB";

    return (db > 0.0f ? "+" : "") + juce::String (db, 1) + " dB";
}

juce::String formatBlend (float knobValue)
{
    return juce::String (juce::roundToInt (blendToWet (knobValue) * 100.0f)) + " %";
}

juce::String formatFeedback (float knobValue)
{
    return juce::String (juce::roundToInt (feedbackToGain (knobValue) * 100.0f)) + " %";
}

juce::String formatDelay (float milliseconds)
{
    const auto clamped = juce::jlimit (delayMinMs, delayMaxMs, milliseconds);

    if (clamped < 100.0f)
        return juce::String (clamped, 1) + " ms";

    return juce::String (juce::roundToInt (clamped)) + " ms";
}

juce::String formatModulation (float knobValue)
{
    const auto normalised = juce::jlimit (knobMin, knobMax, knobValue) / knobMax;
    return juce::String (juce::roundToInt (normalised * 100.0f)) + " %";
}

juce::String formatVibrato (bool vibratoEnabled)
{
    return vibratoEnabled ? "Vibrato" : "Chorus";
}

juce::String formatBypass (bool bypassed)
{
    return bypassed ? "Bypassed" : "Active";
}
} // namespace ledelai::Params

//==============================================================================
namespace ledelai
{
namespace
{
juce::NormalisableRange<float> makeLinearRange (float minimum, float maximum, float interval)
{
    return juce::NormalisableRange<float> (minimum, maximum, interval);
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.reserve (7);

    auto addSlider = [&params] (const char* id,
                                const juce::String& name,
                                juce::NormalisableRange<float> range,
                                float defaultValue,
                                std::function<juce::String (float, int)> toText,
                                std::function<float (const juce::String&)> fromText = {})
    {
        auto attributes = juce::AudioParameterFloatAttributes()
                              .withStringFromValueFunction (std::move (toText));

        if (fromText)
            attributes = attributes.withValueFromStringFunction (std::move (fromText));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, defaultValue, attributes));
    };

    auto addSwitch = [&params] (const char* id,
                                const juce::String& name,
                                bool defaultValue,
                                std::function<juce::String (bool, int)> toText)
    {
        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { id, 1 },
            name,
            defaultValue,
            juce::AudioParameterBoolAttributes()
                .withStringFromValueFunction (std::move (toText))));
    };

    // The five rotary controls, in the order they appear on the front panel.
    addSlider (ParamID::level,
               "Level",
               makeLinearRange (Params::knobMin, Params::knobMax, 0.01f),
               Defaults::level,
               [] (float value, int) { return Params::formatLevel (value); },
               [] (const juce::String& text)
               {
                   const auto cleaned = text.trim().toLowerCase();

                   if (cleaned.contains ("inf"))
                       return 0.0f;

                   const auto db = cleaned.retainCharacters ("-+0123456789.").getFloatValue();

                   if (db <= -60.0f)
                       return 0.0f;

                   const auto gain = std::pow (10.0f, db / 20.0f);
                   return juce::jlimit (Params::knobMin,
                                        Params::knobMax,
                                        Params::knobMax * std::pow (juce::jlimit (0.0f, 1.0f, gain / 2.0f), 1.0f / 1.16f));
               });

    addSlider (ParamID::blend,
               "Blend",
               makeLinearRange (Params::knobMin, Params::knobMax, 0.01f),
               Defaults::blend,
               [] (float value, int) { return Params::formatBlend (value); });

    addSlider (ParamID::feedback,
               "Feedback",
               makeLinearRange (Params::knobMin, Params::knobMax, 0.01f),
               Defaults::feedback,
               [] (float value, int) { return Params::formatFeedback (value); });

    addSlider (ParamID::delay,
               "Delay",
               Params::makeDelayRange(),
               Defaults::delay,
               [] (float value, int) { return Params::formatDelay (value); });

    addSlider (ParamID::modulation,
               "Chorus/Vibrato",
               makeLinearRange (Params::knobMin, Params::knobMax, 0.01f),
               Defaults::modulation,
               [] (float value, int) { return Params::formatModulation (value); });

    addSwitch (ParamID::vibrato, "Mode", Defaults::vibrato,
               [] (bool value, int) { return Params::formatVibrato (value); });

    addSwitch (ParamID::bypass, "Bypass", Defaults::bypass,
               [] (bool value, int) { return Params::formatBypass (value); });

    return { params.begin(), params.end() };
}
} // namespace ledelai
