#include "ui/Led.h"
#include "ui/Theme.h"

namespace ledelai::ui
{
namespace
{
inline float readBypass (LeDelaiAudioProcessor& processor)
{
    if (auto* value = processor.getValueTreeState().getRawParameterValue (ParamID::bypass))
        return value->load();

    return 0.0f;
}
} // namespace

LedIndicator::LedIndicator (LeDelaiAudioProcessor& processorToUse, Role roleToShow)
    : processor (processorToUse),
      role (roleToShow)
{
    setInterceptsMouseClicks (false, false);
    setOpaque (false);
    timerCallback();
    startTimerHz (30);
}

void LedIndicator::timerCallback()
{
    const auto bypassed = readBypass (processor) > 0.5f;
    auto changed = (bypassed != lastBypassed);
    lastBypassed = bypassed;

    if (role == Role::power)
    {
        const auto target = bypassed ? 0.0f : 1.0f;
        const auto previous = displayLevel;
        displayLevel += (target - displayLevel) * 0.35f;

        if (std::abs (displayLevel - target) < 0.012f)
            displayLevel = target;

        const auto nowOn = displayLevel > 0.08f;

        if (std::abs (displayLevel - previous) > 0.001f || nowOn != lastOnState)
            changed = true;

        lastOnState = nowOn;
    }
    else
    {
        const auto hot = ! bypassed && processor.getEngine().getOverloadActivity() > 0.10f;
        const auto previous = displayLevel;
        const auto target = hot ? 1.0f : 0.0f;
        displayLevel += (target - displayLevel) * (hot ? 0.55f : 0.16f);

        if (displayLevel < 0.006f)
            displayLevel = 0.0f;

        const auto nowOn = displayLevel > 0.06f;

        if (std::abs (displayLevel - previous) > 0.001f || nowOn != lastOnState)
            changed = true;

        lastOnState = nowOn;
    }

    if (changed)
        repaint();
}

void LedIndicator::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto centre = bounds.getCentre();
    const auto scale = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 88.0f;
    const auto level = juce::jlimit (0.0f, 1.0f, displayLevel);

    const auto activeColour = (role == Role::power) ? juce::Colour (0xffff3218)
                                                     : juce::Colour (0xffff4b1e);
    const auto coreColour = (role == Role::power) ? juce::Colour (0xffffc0a6)
                                                  : juce::Colour (0xffffd39a);

    // Warm bloom spilling onto the surrounding aluminium.
    if (level > 0.01f)
    {
        const auto glowRadius = 41.0f * scale;
        juce::ColourGradient glow (activeColour.withAlpha (0.62f * level),
                                   centre.x, centre.y,
                                   activeColour.withAlpha (0.0f),
                                   centre.x + glowRadius, centre.y,
                                   true);
        glow.addColour (0.30, activeColour.withAlpha (0.36f * level));
        glow.addColour (0.62, activeColour.withAlpha (0.11f * level));
        g.setGradientFill (glow);
        g.fillEllipse (centre.x - glowRadius, centre.y - glowRadius,
                       glowRadius * 2.0f, glowRadius * 2.0f);
    }

    // Contact shadow and chrome bezel.
    {
        g.setColour (juce::Colour (0x80000000));
        g.fillEllipse (centre.x - 13.5f * scale, centre.y - 11.5f * scale,
                       28.0f * scale, 28.0f * scale);

        juce::ColourGradient bezel (palette::chromeLight,
                                    centre.x - 9.0f * scale, centre.y - 11.0f * scale,
                                    palette::chromeDark,
                                    centre.x + 10.0f * scale, centre.y + 11.0f * scale,
                                    true);
        bezel.addColour (0.48, palette::chromeMid);
        g.setGradientFill (bezel);
        g.fillEllipse (centre.x - 12.6f * scale, centre.y - 12.6f * scale,
                       25.2f * scale, 25.2f * scale);

        g.setColour (juce::Colour (0xff1b1615));
        g.fillEllipse (centre.x - 10.2f * scale, centre.y - 10.2f * scale,
                       20.4f * scale, 20.4f * scale);
    }

    // Jewel lens.
    {
        const auto jewelRadius = 8.7f * scale;
        const auto lit = juce::Colour (0xffd51f10).interpolatedWith (activeColour.brighter (0.30f), level);
        const auto edge = juce::Colour (0xff2c0705).interpolatedWith (activeColour.darker (0.25f), level);

        juce::ColourGradient jewel (lit.brighter (0.10f + 0.38f * level),
                                    centre.x - jewelRadius * 0.35f,
                                    centre.y - jewelRadius * 0.42f,
                                    edge,
                                    centre.x + jewelRadius * 0.72f,
                                    centre.y + jewelRadius * 0.82f,
                                    true);
        jewel.addColour (0.55, lit.darker (0.10f + 0.25f * (1.0f - level)));
        g.setGradientFill (jewel);
        g.fillEllipse (centre.x - jewelRadius, centre.y - jewelRadius,
                       jewelRadius * 2.0f, jewelRadius * 2.0f);

        // Inner glowing filament.
        if (level > 0.02f)
        {
            const auto coreRadius = 4.4f * scale;
            juce::ColourGradient core (coreColour.withAlpha (0.88f * level),
                                       centre.x, centre.y,
                                       activeColour.withAlpha (0.0f),
                                       centre.x + coreRadius, centre.y,
                                       true);
            g.setGradientFill (core);
            g.fillEllipse (centre.x - coreRadius, centre.y - coreRadius,
                           coreRadius * 2.0f, coreRadius * 2.0f);
        }

        // Glass specular highlight.
        g.setColour (juce::Colours::white.withAlpha (0.22f + 0.48f * level));
        g.fillEllipse (centre.x - 4.2f * scale, centre.y - 5.1f * scale,
                       4.2f * scale, 2.7f * scale);
    }
}
} // namespace ledelai::ui
