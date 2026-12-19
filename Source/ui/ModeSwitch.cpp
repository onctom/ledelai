#include "ui/ModeSwitch.h"
#include "ui/Theme.h"

#include <cmath>

namespace ledelai::ui
{
ModeSwitch::ModeSwitch()
    : juce::Button ("Mode switch")
{
    setClickingTogglesState (true);
    setTriggeredOnMouseDown (false);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setName ("Mode");
    setTitle ("Chorus / Vibrato switch");
    setDescription ("Slides between Chorus and Vibrato");
}

juce::String ModeSwitch::getTooltip()
{
    if (getToggleState())
        return "Mode: Vibrato - click to switch to Chorus";

    return "Mode: Chorus - click to switch to Vibrato";
}

void ModeSwitch::mouseDown (const juce::MouseEvent& event)
{
    juce::Button::mouseDown (event);
    startTimerHz (60);
}

void ModeSwitch::mouseUp (const juce::MouseEvent& event)
{
    juce::Button::mouseUp (event);
    startTimerHz (60);
}

void ModeSwitch::buttonStateChanged()
{
    // Before the panel is on screen (for example while rendering a preview)
    // snap straight to the host value instead of animating.
    if (! isShowing())
    {
        sliderPosition = getToggleState() ? 1.0f : 0.0f;
        pressDepth = 0.0f;
    }

    startTimerHz (60);
}

void ModeSwitch::timerCallback()
{
    const auto targetPosition = getToggleState() ? 1.0f : 0.0f;
    const auto targetPress = isDown() ? 1.0f : 0.0f;

    sliderPosition += (targetPosition - sliderPosition) * 0.34f;
    pressDepth += (targetPress - pressDepth) * 0.40f;

    auto settled = true;

    if (std::abs (targetPosition - sliderPosition) < 0.004f)
        sliderPosition = targetPosition;
    else
        settled = false;

    if (std::abs (targetPress - pressDepth) < 0.006f)
        pressDepth = targetPress;
    else
        settled = false;

    if (settled && ! isDown())
        stopTimer();

    repaint();
}

void ModeSwitch::paintButton (juce::Graphics& g,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto scale = juce::jmin (bounds.getWidth() / 108.0f, bounds.getHeight() / 62.0f);
    const auto ox = bounds.getCentreX() - 54.0f * scale;
    const auto oy = bounds.getCentreY() - 31.0f * scale;

    const auto highlighted = shouldDrawButtonAsHighlighted || hasKeyboardFocus (false);

    auto rect = [scale, ox, oy] (float x, float y, float w, float h)
    {
        return juce::Rectangle<float> (ox + x * scale, oy + y * scale, w * scale, h * scale);
    };

    // Contact shadow under the switch plate.
    {
        auto shadow = rect (12.0f, 20.0f, 84.0f, 36.0f);
        juce::Path path;
        path.addRoundedRectangle (shadow, 5.0f * scale);
        juce::DropShadow (juce::Colour (0xa0000000), 9, { 0, 4 }).drawForPath (g, path);
    }

    // Raised black mounting plate.
    {
        const auto plate = rect (12.0f, 15.0f, 84.0f, 35.0f);
        juce::ColourGradient plateGradient (juce::Colour (0xff4a4b4d),
                                            plate.getX(), plate.getY(),
                                            juce::Colour (0xff111112),
                                            plate.getX(), plate.getBottom(),
                                            false);
        plateGradient.addColour (0.20, juce::Colour (0xff2c2d2f));
        plateGradient.addColour (0.60, juce::Colour (0xff1c1c1e));
        g.setGradientFill (plateGradient);
        g.fillRoundedRectangle (plate, 5.0f * scale);

        g.setColour (juce::Colours::white.withAlpha (0.20f));
        g.drawRoundedRectangle (plate.reduced (0.7f * scale), 4.5f * scale, 1.0f * scale);
        g.setColour (juce::Colours::black.withAlpha (0.62f));
        g.drawRoundedRectangle (plate, 5.0f * scale, 1.3f * scale);
    }

    // Two mounting pins.
    for (const auto pinX : { 19.0f, 89.0f })
    {
        const auto pin = rect (pinX - 2.8f, 32.0f - 2.8f, 5.6f, 5.6f);
        g.setColour (juce::Colour (0xff84817a));
        g.fillEllipse (pin);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillEllipse (pin.withSizeKeepingCentre (pin.getWidth() * 0.42f, pin.getHeight() * 0.42f)
                               .translated (-0.5f * scale, -0.7f * scale));
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (pin, 0.8f * scale);
    }

    // Recessed slot.
    {
        const auto slot = rect (29.0f, 27.5f, 50.0f, 10.0f);
        g.setColour (juce::Colour (0xd8000000));
        g.fillRoundedRectangle (slot, 4.0f * scale);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawRoundedRectangle (slot.expanded (0.6f * scale), 4.5f * scale, 0.9f * scale);
    }

    // Sliding lever.
    {
        const auto leverX = 31.0f + juce::jlimit (0.0f, 1.0f, sliderPosition) * 23.0f;
        const auto leverY = 6.0f + pressDepth * 1.2f;
        const auto lever = rect (leverX, leverY, 24.0f, 35.0f);

        // Lever shadow on the plate.
        auto leverShadow = lever.translated (1.5f * scale, 4.0f * scale);
        g.setColour (juce::Colour (0x88000000));
        g.fillRoundedRectangle (leverShadow, 4.0f * scale);

        juce::ColourGradient leverFill (juce::Colour (0xff686a6e),
                                        lever.getX(), lever.getY(),
                                        juce::Colour (0xff0b0b0c),
                                        lever.getX() + lever.getWidth() * 0.35f,
                                        lever.getBottom(),
                                        false);
        leverFill.addColour (0.32, juce::Colour (0xff3b3c3f));
        leverFill.addColour (0.62, juce::Colour (0xff212224));
        leverFill.addColour (0.88, juce::Colour (0xff0a0a0b));
        g.setGradientFill (leverFill);
        g.fillRoundedRectangle (lever, 3.6f * scale);

        // Top face bevel and grip ribs.
        const auto topFace = lever.reduced (2.2f * scale, 0.0f).withTrimmedTop (1.2f * scale);
        juce::ColourGradient topFill (juce::Colour (0xff57595c),
                                      topFace.getX(), topFace.getY(),
                                      juce::Colour (0xff18191b),
                                      topFace.getX(), topFace.getBottom(),
                                      false);
        topFill.addColour (0.5, juce::Colour (0xff2f3032));
        g.setGradientFill (topFill);
        g.fillRoundedRectangle (topFace, 2.4f * scale);

        for (int i = 0; i < 4; ++i)
        {
            const auto ribY = lever.getY() + (11.0f + 5.0f * static_cast<float> (i)) * scale;
            g.setColour (juce::Colours::black.withAlpha (0.50f));
            g.drawLine (lever.getX() + 5.5f * scale, ribY,
                        lever.getRight() - 5.5f * scale, ribY, 1.25f * scale);
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.drawLine (lever.getX() + 5.5f * scale, ribY + 1.15f * scale,
                        lever.getRight() - 5.5f * scale, ribY + 1.15f * scale, 0.8f * scale);
        }

        g.setColour (juce::Colours::white.withAlpha (0.24f));
        g.drawRoundedRectangle (lever.reduced (0.7f * scale), 3.2f * scale, 0.9f * scale);
        g.setColour (juce::Colours::black.withAlpha (0.72f));
        g.drawRoundedRectangle (lever, 3.6f * scale, 1.2f * scale);
    }

    if (highlighted)
    {
        g.setColour (palette::inkRedBright.withAlpha (0.55f));
        g.drawRoundedRectangle (rect (10.0f, 13.0f, 88.0f, 39.0f), 6.5f * scale, 1.8f * scale);
    }

    juce::ignoreUnused (shouldDrawButtonAsDown);
}
} // namespace ledelai::ui
