#include "ui/Knob.h"
#include "ui/Theme.h"

#include <cmath>

namespace ledelai::ui
{
VintageKnob::VintageKnob (const juce::String& displayName)
    : name (displayName)
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                         juce::MathConstants<float>::pi * 2.75f,
                         true);
    setMouseDragSensitivity (260);
    setVelocityBasedMode (false);
    setScrollWheelEnabled (true);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    setName (displayName);
    setTitle (displayName);
    setDescription (displayName + " rotary control");
}

float VintageKnob::knobAngle() noexcept
{
    const auto proportion = static_cast<float> (valueToProportionOfLength (getValue()));
    return juce::jmap (juce::jlimit (0.0f, 1.0f, proportion), -0.75f, 0.75f)
           * juce::MathConstants<float>::pi;
}

juce::String VintageKnob::getTooltip()
{
    return name + ": " + getTextFromValue (getValue());
}

void VintageKnob::mouseEnter (const juce::MouseEvent& event)
{
    juce::Slider::mouseEnter (event);
    hovered = true;
    repaint();
}

void VintageKnob::mouseExit (const juce::MouseEvent& event)
{
    juce::Slider::mouseExit (event);
    hovered = false;
    repaint();
}

void VintageKnob::focusGained (FocusChangeType cause)
{
    juce::Slider::focusGained (cause);
    repaint();
}

void VintageKnob::focusLost (FocusChangeType cause)
{
    juce::Slider::focusLost (cause);
    repaint();
}

void VintageKnob::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto centre = bounds.getCentre();
    const auto userScale = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 172.0f;
    const auto skirtRadius = 62.0f * userScale;
    const auto capRadius = 50.5f * userScale;
    const auto angle = knobAngle();
    const auto highlighted = hovered || isMouseOverOrDragging() || hasKeyboardFocus (false);

    // ------------------------------------------------------------------
    // Soft contact shadow on the panel
    // ------------------------------------------------------------------
    {
        juce::Path shadow;
        shadow.addEllipse (centre.x - skirtRadius * 0.98f + 4.0f * userScale,
                           centre.y - skirtRadius * 0.98f + 10.0f * userScale,
                           skirtRadius * 1.96f,
                           skirtRadius * 1.96f);
        juce::DropShadow (juce::Colour (0xa0000000), 13, { 0, 1 }).drawForPath (g, shadow);
    }

    // ------------------------------------------------------------------
    // Fluted bakelite skirt
    // ------------------------------------------------------------------
    const auto skirtCentre = centre.translated (0.0f, 2.5f * userScale);

    {
        juce::ColourGradient skirt (juce::Colour (0xff4d4e50),
                                    skirtCentre.x - skirtRadius * 0.52f,
                                    skirtCentre.y - skirtRadius * 0.62f,
                                    juce::Colour (0xff050506),
                                    skirtCentre.x + skirtRadius * 0.90f,
                                    skirtCentre.y + skirtRadius * 0.95f,
                                    true);
        skirt.addColour (0.40, juce::Colour (0xff292a2c));
        skirt.addColour (0.78, juce::Colour (0xff101011));
        g.setGradientFill (skirt);
        g.fillEllipse (skirtCentre.x - skirtRadius, skirtCentre.y - skirtRadius,
                       skirtRadius * 2.0f, skirtRadius * 2.0f);
    }

    // Knurled ridges rotate with the control.
    {
        constexpr int numRidges = 76;

        for (int i = 0; i < numRidges; ++i)
        {
            const auto ridgeAngle = juce::MathConstants<float>::twoPi * static_cast<float> (i)
                                        / static_cast<float> (numRidges)
                                    + angle * 0.55f;
            const auto dirX = std::sin (ridgeAngle);
            const auto dirY = -std::cos (ridgeAngle);
            const auto lightFromLeft = 0.55f - 0.45f * dirX;
            const auto inner = skirtRadius * 0.86f;
            const auto outer = skirtRadius * 0.995f;

            const auto ridgeColour = (i % 2 == 0)
                ? juce::Colours::white.withAlpha (0.14f * lightFromLeft)
                : juce::Colours::black.withAlpha (0.42f);

            g.setColour (ridgeColour);
            g.drawLine (skirtCentre.x + dirX * inner, skirtCentre.y + dirY * inner,
                        skirtCentre.x + dirX * outer, skirtCentre.y + dirY * outer,
                        1.15f * userScale);
        }

        juce::Path rimLight;
        rimLight.addCentredArc (skirtCentre.x, skirtCentre.y,
                                skirtRadius - 1.0f, skirtRadius - 1.0f, 0.0f,
                                -2.62f, -1.22f, true);
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.strokePath (rimLight, juce::PathStrokeType (1.5f,
                                                      juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));

        juce::Path lowerRim;
        lowerRim.addCentredArc (skirtCentre.x, skirtCentre.y,
                                skirtRadius - 1.2f, skirtRadius - 1.2f, 0.0f,
                                0.78f, 2.42f, true);
        g.setColour (juce::Colours::black.withAlpha (0.62f));
        g.strokePath (lowerRim, juce::PathStrokeType (2.0f,
                                                      juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));
    }

    // ------------------------------------------------------------------
    // Raised top cap
    // ------------------------------------------------------------------
    const auto capCentre = centre.translated (0.0f, -4.0f * userScale);

    {
        juce::Path capShadow;
        capShadow.addEllipse (capCentre.x - capRadius * 1.03f,
                              capCentre.y - capRadius * 0.98f + 5.5f * userScale,
                              capRadius * 2.06f,
                              capRadius * 2.06f);
        g.setColour (juce::Colour (0x7a000000));
        g.fillPath (capShadow);
    }

    {
        juce::ColourGradient cap (juce::Colour (0xff5a5c60),
                                  capCentre.x - capRadius * 0.40f,
                                  capCentre.y - capRadius * 0.48f,
                                  juce::Colour (0xff070708),
                                  capCentre.x + capRadius * 0.58f,
                                  capCentre.y + capRadius * 0.65f,
                                  true);
        cap.addColour (0.22, juce::Colour (0xff3a3c3f));
        cap.addColour (0.55, juce::Colour (0xff1b1c1e));
        cap.addColour (0.86, juce::Colour (0xff0b0b0c));
        g.setGradientFill (cap);
        g.fillEllipse (capCentre.x - capRadius, capCentre.y - capRadius,
                       capRadius * 2.0f, capRadius * 2.0f);
    }

    // Lathe-turned concentric grooves.
    for (int i = 1; i <= 5; ++i)
    {
        const auto rr = capRadius * (0.25f + 0.13f * static_cast<float> (i));
        g.setColour (juce::Colours::black.withAlpha (0.17f));
        g.drawEllipse (capCentre.x - rr, capCentre.y - rr, rr * 2.0f, rr * 2.0f,
                       1.0f * userScale);
        g.setColour (juce::Colours::white.withAlpha (0.035f));
        g.drawEllipse (capCentre.x - rr + 1.0f, capCentre.y - rr + 1.0f,
                       (rr - 1.0f) * 2.0f, (rr - 1.0f) * 2.0f, 0.8f * userScale);
    }

    // Soft specular sheen across the upper-left shoulder.
    {
        juce::Path sheen;
        sheen.addCentredArc (capCentre.x, capCentre.y,
                             capRadius * 0.81f, capRadius * 0.81f, 0.0f,
                             -2.82f, -1.86f, true);
        g.setColour (juce::Colours::white.withAlpha (0.34f));
        g.strokePath (sheen, juce::PathStrokeType (3.1f * userScale,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // Bevel edges: dark outside, faint light inside.
    g.setColour (juce::Colours::black.withAlpha (0.68f));
    g.drawEllipse (capCentre.x - capRadius, capCentre.y - capRadius,
                   capRadius * 2.0f, capRadius * 2.0f, 1.4f * userScale);
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    g.drawEllipse (capCentre.x - capRadius + 1.5f * userScale,
                   capCentre.y - capRadius + 1.5f * userScale,
                   (capRadius - 1.5f * userScale) * 2.0f,
                   (capRadius - 1.5f * userScale) * 2.0f, 1.0f * userScale);

    // ------------------------------------------------------------------
    // Cream pointer
    // ------------------------------------------------------------------
    {
        const auto inner = capRadius * 0.16f;
        const auto outer = highlighted ? capRadius * 0.86f : capRadius * 0.83f;
        const auto dirX = std::sin (angle);
        const auto dirY = -std::cos (angle);

        const juce::Point<float> from (capCentre.x + dirX * inner, capCentre.y + dirY * inner);
        const juce::Point<float> to   (capCentre.x + dirX * outer, capCentre.y + dirY * outer);

        g.setColour (juce::Colour (0xb0000000));
        g.drawLine ({ from.translated (1.3f * userScale, 2.2f * userScale),
                      to.translated (1.3f * userScale, 2.2f * userScale) },
                    5.6f * userScale);

        g.setColour (palette::pointerCream.withAlpha (0.34f));
        g.drawLine ({ from, to }, 6.2f * userScale);

        g.setColour (highlighted ? juce::Colour (0xfffff6e6) : palette::pointerCream);
        g.drawLine ({ from, to }, 3.8f * userScale);
    }

    // A little age on each cap: tiny dust specks and faded scuffs.
    {
        juce::Graphics::ScopedSaveState saved (g);
        juce::Path capClip;
        capClip.addEllipse (capCentre.x - capRadius, capCentre.y - capRadius,
                            capRadius * 2.0f, capRadius * 2.0f);
        g.reduceClipRegion (capClip);

        juce::Random rng (0x4c6544a1);
        const auto seed = static_cast<juce::int64> (std::round (getX() * 13.0f + getY() * 7.0f));
        rng.setSeed (seed ^ 0x4c6544a1LL);

        for (int i = 0; i < 18; ++i)
        {
            const auto x = capCentre.x + (rng.nextFloat() * 2.0f - 1.0f) * capRadius;
            const auto y = capCentre.y + (rng.nextFloat() * 2.0f - 1.0f) * capRadius;
            const auto size = (0.5f + rng.nextFloat() * 1.4f) * userScale;
            g.setColour (juce::Colours::white.withAlpha (0.04f + rng.nextFloat() * 0.08f));
            g.fillEllipse (x, y, size, size);
        }

        for (int i = 0; i < 3; ++i)
        {
            const auto x = capCentre.x + (rng.nextFloat() - 0.5f) * capRadius * 1.3f;
            const auto y = capCentre.y + (rng.nextFloat() - 0.5f) * capRadius * 1.3f;
            const auto length = (4.0f + rng.nextFloat() * 12.0f) * userScale;
            const auto scuffAngle = rng.nextFloat() * juce::MathConstants<float>::pi;
            g.setColour (juce::Colours::white.withAlpha (0.055f));
            g.drawLine (x, y, x + std::cos (scuffAngle) * length, y + std::sin (scuffAngle) * length,
                        0.8f * userScale);
        }
    }

    // Hover / keyboard focus halo.
    if (highlighted)
    {
        const auto haloRadius = skirtRadius + 7.0f * userScale;
        juce::Path halo;
        halo.addCentredArc (centre.x, centre.y, haloRadius, haloRadius, 0.0f,
                            -2.52f, 2.52f, true);
        g.setColour (palette::inkRedBright.withAlpha (0.58f));
        g.strokePath (halo, juce::PathStrokeType (2.0f * userScale,
                                                  juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    }
}
} // namespace ledelai::ui
