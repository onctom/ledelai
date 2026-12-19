#include "ui/FootSwitch.h"
#include "ui/Theme.h"

#include <cmath>

namespace ledelai::ui
{
FootSwitch::FootSwitch()
    : juce::Button ("Footswitch")
{
    setClickingTogglesState (true);
    setTriggeredOnMouseDown (false);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setName ("Activate / Bypass");
    setTitle ("Activate / Bypass footswitch");
    setDescription ("Toggles the effect between active and bypassed");
}

juce::String FootSwitch::getTooltip()
{
    return getToggleState() ? "Bypassed - click to activate the effect"
                            : "Active - click to bypass the effect";
}

void FootSwitch::mouseEnter (const juce::MouseEvent& event)
{
    juce::Button::mouseEnter (event);
    hovered = true;
    repaint();
}

void FootSwitch::mouseExit (const juce::MouseEvent& event)
{
    juce::Button::mouseExit (event);
    hovered = false;
    repaint();
}

void FootSwitch::mouseDown (const juce::MouseEvent& event)
{
    juce::Button::mouseDown (event);
    startTimerHz (60);
}

void FootSwitch::mouseUp (const juce::MouseEvent& event)
{
    juce::Button::mouseUp (event);
    startTimerHz (60);
}

void FootSwitch::buttonStateChanged()
{
    // Before the panel is on screen (for example while rendering a preview)
    // snap straight to the host value instead of animating.
    if (! isShowing())
        pressAmount = getToggleState() ? 0.55f : 0.0f;

    startTimerHz (60);
}

void FootSwitch::timerCallback()
{
    const auto target = juce::jlimit (0.0f, 1.0f,
                                      (getToggleState() ? 0.55f : 0.0f)
                                          + (isDown() ? 0.45f : 0.0f));
    pressAmount += (target - pressAmount) * 0.30f;

    if (std::abs (target - pressAmount) < 0.004f)
    {
        pressAmount = target;

        if (! isDown())
            stopTimer();
    }

    repaint();
}

void FootSwitch::paintButton (juce::Graphics& g,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto scale = bounds.getWidth() / 156.0f;
    const auto centreX = bounds.getCentreX();
    const auto bezelCentre = juce::Point<float> (centreX, bounds.getY() + 62.0f * scale + pressAmount * 3.2f * scale);
    const auto bezelRadius = 46.0f * scale;
    const auto domeRadius = 34.0f * scale;
    const auto active = ! getToggleState();
    const auto highlighted = hovered || shouldDrawButtonAsHighlighted || hasKeyboardFocus (false);

    // ------------------------------------------------------------------
    // Contact shadow under the whole assembly
    // ------------------------------------------------------------------
    {
        juce::Path shadow;
        shadow.addEllipse (bezelCentre.x - bezelRadius - 1.0f * scale,
                           bezelCentre.y - bezelRadius + 8.0f * scale,
                           (bezelRadius + 1.0f * scale) * 2.0f,
                           (bezelRadius + 1.0f * scale) * 2.0f);
        juce::DropShadow (juce::Colour (0xa8000000), 14, { 0, 4 }).drawForPath (g, shadow);
    }

    // ------------------------------------------------------------------
    // Chrome bezel
    // ------------------------------------------------------------------
    {
        juce::ColourGradient bezel (juce::Colour (0xfff5f3ec),
                                    bezelCentre.x - bezelRadius * 0.55f,
                                    bezelCentre.y - bezelRadius * 0.65f,
                                    juce::Colour (0xff625f59),
                                    bezelCentre.x + bezelRadius * 0.66f,
                                    bezelCentre.y + bezelRadius * 0.76f,
                                    true);
        bezel.addColour (0.28, juce::Colour (0xffd4d0c7));
        bezel.addColour (0.58, juce::Colour (0xffa39f96));
        bezel.addColour (0.82, juce::Colour (0xff716e68));
        g.setGradientFill (bezel);
        g.fillEllipse (bezelCentre.x - bezelRadius, bezelCentre.y - bezelRadius,
                       bezelRadius * 2.0f, bezelRadius * 2.0f);
    }

    // Concentric brushed rings.
    for (int i = 1; i <= 4; ++i)
    {
        const auto rr = bezelRadius - static_cast<float> (i) * 2.8f * scale;
        g.setColour (juce::Colours::black.withAlpha (0.12f));
        g.drawEllipse (bezelCentre.x - rr, bezelCentre.y - rr, rr * 2.0f, rr * 2.0f, 0.9f * scale);
        g.setColour (juce::Colours::white.withAlpha (0.15f));
        g.drawEllipse (bezelCentre.x - rr + 1.0f * scale, bezelCentre.y - rr + 1.0f * scale,
                       (rr - 1.0f * scale) * 2.0f, (rr - 1.0f * scale) * 2.0f, 0.8f * scale);
    }

    // Dark groove between bezel and actuator.
    g.setColour (juce::Colour (0xe0000000));
    g.fillEllipse (bezelCentre.x - domeRadius - 5.0f * scale,
                   bezelCentre.y - domeRadius - 5.0f * scale,
                   (domeRadius + 5.0f * scale) * 2.0f,
                   (domeRadius + 5.0f * scale) * 2.0f);

    // ------------------------------------------------------------------
    // Chrome actuator dome
    // ------------------------------------------------------------------
    const auto domeCentre = bezelCentre.translated (0.0f, 1.2f * scale + pressAmount * 2.2f * scale);
    const auto domeDim = active ? 1.0f : 0.88f;

    {
        juce::ColourGradient dome (juce::Colour (0xfffcfbf6).withMultipliedBrightness (domeDim),
                                   domeCentre.x - domeRadius * 0.42f,
                                   domeCentre.y - domeRadius * 0.55f,
                                   juce::Colour (0xff74716a).withMultipliedBrightness (domeDim),
                                   domeCentre.x + domeRadius * 0.62f,
                                   domeCentre.y + domeRadius * 0.72f,
                                   true);
        dome.addColour (0.38, juce::Colour (0xffdcd8ce).withMultipliedBrightness (domeDim));
        dome.addColour (0.76, juce::Colour (0xff98948b).withMultipliedBrightness (domeDim));
        g.setGradientFill (dome);
        g.fillEllipse (domeCentre.x - domeRadius, domeCentre.y - domeRadius,
                       domeRadius * 2.0f, domeRadius * 2.0f);
    }

    // Soft upper-left specular highlight.
    {
        juce::Path highlight;
        highlight.addCentredArc (domeCentre.x, domeCentre.y,
                                 domeRadius * 0.72f, domeRadius * 0.72f, 0.0f,
                                 -2.62f, -1.56f, true);
        g.setColour (juce::Colours::white.withAlpha (0.58f * domeDim));
        g.strokePath (highlight, juce::PathStrokeType (3.8f * scale,
                                                       juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
    }

    // Lower bounce light from the panel.
    {
        juce::Path bounce;
        bounce.addCentredArc (domeCentre.x, domeCentre.y,
                              domeRadius * 0.74f, domeRadius * 0.74f, 0.0f,
                              0.95f, 1.95f, true);
        g.setColour (juce::Colours::white.withAlpha (0.16f * domeDim));
        g.strokePath (bounce, juce::PathStrokeType (2.0f * scale,
                                                    juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
    }

    g.setColour (juce::Colours::black.withAlpha (0.38f));
    g.drawEllipse (domeCentre.x - domeRadius, domeCentre.y - domeRadius,
                   domeRadius * 2.0f, domeRadius * 2.0f, 1.2f * scale);

    // A few honest wear scratches on the chrome cap.
    {
        juce::Graphics::ScopedSaveState saved (g);
        juce::Path domeClip;
        domeClip.addEllipse (domeCentre.x - domeRadius, domeCentre.y - domeRadius,
                             domeRadius * 2.0f, domeRadius * 2.0f);
        g.reduceClipRegion (domeClip);

        juce::Random rng (0x0f0075a1);
        for (int i = 0; i < 9; ++i)
        {
            const auto x = domeCentre.x + (rng.nextFloat() * 2.0f - 1.0f) * domeRadius * 0.8f;
            const auto y = domeCentre.y + (rng.nextFloat() * 2.0f - 1.0f) * domeRadius * 0.8f;
            const auto length = (5.0f + rng.nextFloat() * 18.0f) * scale;
            const auto a = -0.9f + rng.nextFloat() * 1.8f;
            g.setColour (juce::Colours::white.withAlpha (0.07f + rng.nextFloat() * 0.08f));
            g.drawLine (x, y, x + std::cos (a) * length, y + std::sin (a) * length, 0.8f * scale);
        }
    }

    // ------------------------------------------------------------------
    // ACTIVATE / BYPASS legends
    // ------------------------------------------------------------------
    {
        const auto selectedColour = palette::inkRedBright;
        const auto idleColour = palette::inkCream.withAlpha (0.34f);
        const auto activateColour = active ? selectedColour : idleColour;
        const auto bypassColour = active ? idleColour : selectedColour;

        drawPrintedText (g, "ACTIVATE",
                         juce::Rectangle<float> (bounds.getX(), bounds.getY() + 106.0f * scale,
                                                 bounds.getWidth(), 21.0f * scale),
                         21.0f * scale, activateColour, juce::Justification::centred, 1.8f);
        drawPrintedText (g, "BYPASS",
                         juce::Rectangle<float> (bounds.getX(), bounds.getY() + 125.0f * scale,
                                                 bounds.getWidth(), 21.0f * scale),
                         21.0f * scale, bypassColour, juce::Justification::centred, 2.4f);
    }

    if (highlighted)
    {
        g.setColour (palette::inkRedBright.withAlpha (0.52f));
        g.drawEllipse (bezelCentre.x - bezelRadius - 3.0f * scale,
                       bezelCentre.y - bezelRadius - 3.0f * scale,
                       (bezelRadius + 3.0f * scale) * 2.0f,
                       (bezelRadius + 3.0f * scale) * 2.0f,
                       1.8f * scale);
    }

    juce::ignoreUnused (shouldDrawButtonAsDown);
}
} // namespace ledelai::ui
