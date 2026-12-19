#include "ui/MainPanel.h"
#include "ui/Theme.h"

#include <cmath>

namespace ledelai::ui
{
namespace
{
//==============================================================================
constexpr float kArtworkScale = 1.4f;
constexpr float kTwoPi = juce::MathConstants<float>::twoPi;

juce::Rectangle<float> outerEnclosureBounds()
{
    return { layout::enclosureX, layout::enclosureY, layout::enclosureW, layout::enclosureH };
}

juce::Rectangle<float> faceplateBounds()
{
    return { layout::faceX, layout::faceY, layout::faceW, layout::faceH };
}

juce::Path roundedPath (juce::Rectangle<float> rect, float radius)
{
    juce::Path path;
    path.addRoundedRectangle (rect, radius);
    return path;
}

void fillSoftSpot (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour colour)
{
    if (radius <= 0.0f || colour.getAlpha() == 0)
        return;

    juce::ColourGradient gradient (colour, centre.x, centre.y,
                                   colour.withAlpha (0.0f), centre.x + radius, centre.y,
                                   true);
    g.setGradientFill (gradient);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
}

juce::Colour randomMetalChip (juce::Random& rng)
{
    const auto pick = rng.nextFloat();

    if (pick < 0.42f)
        return palette::metalLight;
    if (pick < 0.78f)
        return palette::metalMid;
    if (pick < 0.92f)
        return palette::metalDark;

    return juce::Colour (0xffe1dbcf);
}

void fillRotatedEllipse (juce::Graphics& g,
                         juce::Point<float> centre,
                         float radiusX,
                         float radiusY,
                         float rotation,
                         juce::Colour colour)
{
    juce::Path chip;
    chip.addEllipse (-radiusX, -radiusY, radiusX * 2.0f, radiusY * 2.0f);
    chip.applyTransform (juce::AffineTransform::rotation (rotation)
                             .translated (centre.x, centre.y));
    g.setColour (colour);
    g.fillPath (chip);
}

//==============================================================================
void drawBackdrop (juce::Graphics& g, juce::Random& rng)
{
    g.fillAll (palette::backdrop);

    // Warm studio light falling from above onto a dark workbench.
    {
        juce::ColourGradient glow (juce::Colour (0xff312a24), 640.0f, 430.0f,
                                   juce::Colour (0xff090a0b), 640.0f + 820.0f, 430.0f, true);
        glow.addColour (0.42, juce::Colour (0xff1b1816));
        glow.addColour (0.78, juce::Colour (0xff0d0d0e));
        g.setGradientFill (glow);
        g.fillRect (0.0f, 0.0f, static_cast<float> (layout::designWidth),
                    static_cast<float> (layout::designHeight));
    }

    // Faint tabletop grain.
    for (int i = 0; i < 90; ++i)
    {
        const auto y = rng.nextFloat() * static_cast<float> (layout::designHeight);
        const auto alpha = 0.018f + rng.nextFloat() * 0.030f;
        g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (alpha));
        g.drawLine (0.0f, y, static_cast<float> (layout::designWidth), y + rng.nextFloat() * 8.0f - 4.0f,
                    0.7f + rng.nextFloat() * 1.4f);
    }

    // Film grain.
    for (int i = 0; i < 1700; ++i)
    {
        const auto x = rng.nextFloat() * static_cast<float> (layout::designWidth);
        const auto y = rng.nextFloat() * static_cast<float> (layout::designHeight);
        g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                         .withAlpha (0.018f + rng.nextFloat() * 0.03f));
        g.fillRect (x, y, 0.6f + rng.nextFloat(), 0.6f + rng.nextFloat());
    }

    // Vignette.
    {
        juce::ColourGradient vignette (juce::Colours::transparentBlack, 640.0f, 470.0f,
                                       juce::Colours::black.withAlpha (0.62f), 1500.0f, 470.0f, true);
        vignette.addColour (0.62, juce::Colours::transparentBlack);
        g.setGradientFill (vignette);
        g.fillRect (0.0f, 0.0f, static_cast<float> (layout::designWidth),
                    static_cast<float> (layout::designHeight));
    }
}

//==============================================================================
void drawEnclosure (juce::Graphics& g, juce::Random& rng)
{
    const auto outer = outerEnclosureBounds();
    const auto casing = roundedPath (outer, 15.0f);

    // Wide ambient shadow and a tight contact shadow.
    {
        auto farShadow = casing;
        farShadow.applyTransform (juce::AffineTransform::translation (3.0f, 15.0f));
        juce::DropShadow (juce::Colour (0xc8000000), 42, { 0, 9 }).drawForPath (g, farShadow);

        auto contactShadow = casing;
        contactShadow.applyTransform (juce::AffineTransform::translation (2.0f, 6.0f));
        juce::DropShadow (juce::Colour (0xd0000000), 10, { 0, 3 }).drawForPath (g, contactShadow);
    }

    // Extruded folded-aluminium chassis, visible along the bottom and right.
    {
        const auto body = roundedPath (outer.translated (7.0f, 10.0f), 15.0f);
        juce::ColourGradient bodyFill (juce::Colour (0xff7a756d), outer.getX(), outer.getY() + 80.0f,
                                       juce::Colour (0xff1d1b19), outer.getX() + 200.0f, outer.getBottom() + 10.0f,
                                       false);
        bodyFill.addColour (0.35, juce::Colour (0xff57534d));
        bodyFill.addColour (0.72, juce::Colour (0xff2f2c29));
        g.setGradientFill (bodyFill);
        g.fillPath (body);

        // Lower folded lip catches a thin highlight.
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawLine (outer.getX() + 24.0f, outer.getBottom() + 8.4f,
                    outer.getRight() - 28.0f, outer.getBottom() + 8.4f, 1.2f);
    }

    // Front shell with bevelled aluminium edges.
    {
        juce::ColourGradient shell (juce::Colour (0xffe2dcd1),
                                    outer.getX() + 80.0f, outer.getY(),
                                    juce::Colour (0xff4e4a45),
                                    outer.getRight() - 60.0f, outer.getBottom(),
                                    false);
        shell.addColour (0.22, juce::Colour (0xffc0bbb1));
        shell.addColour (0.55, juce::Colour (0xff918c84));
        shell.addColour (0.82, juce::Colour (0xff6d6861));
        g.setGradientFill (shell);
        g.fillPath (casing);
    }

    // Fine brushing on the visible shell border.
    {
        juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (casing);
        for (int i = 0; i < 260; ++i)
        {
            const auto x = outer.getX() + rng.nextFloat() * outer.getWidth();
            const auto y = outer.getY() + rng.nextFloat() * outer.getHeight();
            const auto length = 20.0f + rng.nextFloat() * 150.0f;
            g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                             .withAlpha (0.018f + rng.nextFloat() * 0.035f));
            g.drawLine (x, y, x + rng.nextFloat() * 1.2f - 0.6f, y + length, 0.8f);
        }
    }

    // Highlights and occluding edges of the folded case.
    {
        g.setColour (juce::Colours::white.withAlpha (0.58f));
        g.drawLine (outer.getX() + 17.0f, outer.getY() + 1.5f,
                    outer.getRight() - 19.0f, outer.getY() + 1.5f, 2.2f);
        g.setColour (juce::Colours::white.withAlpha (0.26f));
        g.drawLine (outer.getX() + 1.5f, outer.getY() + 18.0f,
                    outer.getX() + 1.5f, outer.getBottom() - 19.0f, 1.8f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawLine (outer.getX() + 18.0f, outer.getBottom() - 1.4f,
                    outer.getRight() - 20.0f, outer.getBottom() - 1.4f, 2.6f);
        g.setColour (juce::Colours::black.withAlpha (0.42f));
        g.drawLine (outer.getRight() - 1.5f, outer.getY() + 18.0f,
                    outer.getRight() - 1.5f, outer.getBottom() - 20.0f, 2.0f);

        g.setColour (juce::Colour (0xff2f2c28).withAlpha (0.85f));
        g.strokePath (casing, juce::PathStrokeType (1.6f));
    }
}

//==============================================================================
void drawFaceMetal (juce::Graphics& g, const juce::Rectangle<float>& face, juce::Random& rng)
{
    // Base warm aluminium gradient.
    {
        juce::ColourGradient base (palette::metalLight, face.getX() + 60.0f, face.getY() + 20.0f,
                                   juce::Colour (0xff807b73), face.getRight() - 30.0f, face.getBottom(),
                                   false);
        base.addColour (0.20, juce::Colour (0xffc2bdb2));
        base.addColour (0.46, juce::Colour (0xffaaa59c));
        base.addColour (0.72, juce::Colour (0xff99948b));
        base.addColour (0.90, juce::Colour (0xff8a857d));
        g.setGradientFill (base);
        g.fillRect (face);
    }

    // Broad cloudy reflections and uneven oxidisation.
    for (int i = 0; i < 34; ++i)
    {
        const auto centre = juce::Point<float> (face.getX() + rng.nextFloat() * face.getWidth(),
                                                face.getY() + rng.nextFloat() * face.getHeight());
        const auto radius = 70.0f + rng.nextFloat() * 240.0f;
        const auto light = rng.nextFloat() < 0.48f;
        fillSoftSpot (g, centre, radius,
                      (light ? juce::Colours::white : juce::Colour (0xff3f3830))
                          .withAlpha (0.03f + rng.nextFloat() * 0.065f));
    }

    // Vertical brushed-metal grain.
    for (int i = 0; i < 1800; ++i)
    {
        const auto x = face.getX() + rng.nextFloat() * face.getWidth();
        const auto y = face.getY() + rng.nextFloat() * face.getHeight();
        const auto length = 20.0f + rng.nextFloat() * 520.0f;
        const auto light = rng.nextBool();
        g.setColour ((light ? juce::Colours::white : juce::Colours::black)
                         .withAlpha (0.012f + rng.nextFloat() * 0.028f));
        g.drawLine (x, y, x + rng.nextFloat() * 1.1f - 0.55f, y + length,
                    0.55f + rng.nextFloat() * 0.7f);
    }

    // Fine horizontal buffing marks.
    for (int i = 0; i < 220; ++i)
    {
        const auto x = face.getX() + rng.nextFloat() * face.getWidth();
        const auto y = face.getY() + rng.nextFloat() * face.getHeight();
        const auto length = 15.0f + rng.nextFloat() * 190.0f;
        g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                         .withAlpha (0.012f + rng.nextFloat() * 0.025f));
        g.drawLine (x, y, x + length, y + rng.nextFloat() * 1.6f - 0.8f, 0.6f);
    }

    // Warm handling grime and old spills.
    for (int i = 0; i < 56; ++i)
    {
        const auto centre = juce::Point<float> (face.getX() + rng.nextFloat() * face.getWidth(),
                                                face.getY() + 30.0f + rng.nextFloat() * (face.getHeight() - 60.0f));
        const auto radius = 9.0f + rng.nextFloat() * 52.0f;
        fillSoftSpot (g, centre, radius,
                      juce::Colour (0xff42362b).withAlpha (0.035f + rng.nextFloat() * 0.085f));
    }

    // Smudged fingertip arcs.
    for (int i = 0; i < 18; ++i)
    {
        const auto centre = juce::Point<float> (face.getX() + rng.nextFloat() * face.getWidth(),
                                                face.getY() + rng.nextFloat() * face.getHeight());
        const auto radius = 20.0f + rng.nextFloat() * 46.0f;
        const auto start = rng.nextFloat() * kTwoPi;
        const auto sweep = 0.4f + rng.nextFloat() * 1.1f;
        juce::Path smudge;
        smudge.addCentredArc (centre.x, centre.y, radius, radius * 0.62f, 0.3f, start, start + sweep, true);
        g.setColour (juce::Colour (0xffe8e2d6).withAlpha (0.028f + rng.nextFloat() * 0.04f));
        g.strokePath (smudge, juce::PathStrokeType (7.0f + rng.nextFloat() * 11.0f,
                                                    juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
    }

    // Tiny pits and bright flecks in the metal.
    for (int i = 0; i < 420; ++i)
    {
        const auto x = face.getX() + rng.nextFloat() * face.getWidth();
        const auto y = face.getY() + rng.nextFloat() * face.getHeight();
        const auto size = 0.6f + rng.nextFloat() * 1.8f;
        g.setColour ((rng.nextBool() ? juce::Colours::black : juce::Colour (0xff5a3d2a))
                         .withAlpha (0.05f + rng.nextFloat() * 0.16f));
        g.fillEllipse (x, y, size, size);
    }

    for (int i = 0; i < 260; ++i)
    {
        const auto x = face.getX() + rng.nextFloat() * face.getWidth();
        const auto y = face.getY() + rng.nextFloat() * face.getHeight();
        const auto size = 0.5f + rng.nextFloat() * 1.2f;
        g.setColour (juce::Colours::white.withAlpha (0.06f + rng.nextFloat() * 0.14f));
        g.fillRect (x, y, size, size);
    }
}

void drawTopStrip (juce::Graphics& g, const juce::Rectangle<float>& face, juce::Random& rng)
{
    const auto strip = juce::Rectangle<float> (face.getX(), face.getY(), face.getWidth(),
                                               layout::stripBottom - layout::faceY);

    {
        juce::ColourGradient stripFill (juce::Colour (0xffdcd6cb), strip.getX(), strip.getY(),
                                        juce::Colour (0xff918c83), strip.getX(), strip.getBottom(),
                                        false);
        stripFill.addColour (0.32, juce::Colour (0xffbfbab0));
        stripFill.addColour (0.68, juce::Colour (0xffaaa59b));
        g.setGradientFill (stripFill);
        g.fillRect (strip);
    }

    // Fine vertical brushing, polishing marks and age on the raised strip.
    for (int i = 0; i < 420; ++i)
    {
        const auto x = strip.getX() + rng.nextFloat() * strip.getWidth();
        const auto y = strip.getY() + rng.nextFloat() * strip.getHeight();
        g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                         .withAlpha (0.02f + rng.nextFloat() * 0.05f));
        g.drawLine (x, y, x + rng.nextFloat() * 0.8f - 0.4f, y + 12.0f + rng.nextFloat() * 44.0f,
                    0.6f + rng.nextFloat() * 0.6f);
    }

    for (int i = 0; i < 14; ++i)
    {
        fillSoftSpot (g, { strip.getX() + rng.nextFloat() * strip.getWidth(),
                           strip.getY() + rng.nextFloat() * strip.getHeight() },
                      14.0f + rng.nextFloat() * 34.0f,
                      juce::Colour (0xff42362b).withAlpha (0.035f + rng.nextFloat() * 0.07f));
    }

    // Machined seam and shadow where the strip meets the main face.
    g.setColour (juce::Colours::white.withAlpha (0.46f));
    g.drawLine (strip.getX(), strip.getY() + 1.0f, strip.getRight(), strip.getY() + 1.0f, 1.8f);

    g.setColour (juce::Colour (0xaa0c0b0a));
    g.fillRect (strip.getX(), strip.getBottom() - 2.4f, strip.getWidth(), 2.4f);

    {
        juce::ColourGradient seamShadow (juce::Colours::black.withAlpha (0.30f),
                                         strip.getX(), strip.getBottom(),
                                         juce::Colours::transparentBlack,
                                         strip.getX(), strip.getBottom() + 13.0f,
                                         false);
        g.setGradientFill (seamShadow);
        g.fillRect (strip.getX(), strip.getBottom(), strip.getWidth(), 13.0f);
    }

    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawLine (strip.getX() + 1.0f, strip.getY() + 3.0f, strip.getX() + 1.0f, strip.getBottom() - 3.0f, 1.4f);
}

//==============================================================================
void drawJack (juce::Graphics& g, juce::Point<float> centre, bool powerConnector, int seed)
{
    juce::Random rng (seed);
    const auto radius = powerConnector ? 15.0f : 20.0f;

    // Contact shadow.
    fillSoftSpot (g, centre.translated (1.0f, 5.0f), radius * 1.45f, juce::Colours::black.withAlpha (0.50f));

    if (powerConnector)
    {
        // Black DC barrel jack with a slim chrome collar.
        juce::ColourGradient collar (palette::chromeLight, centre.x - 9.0f, centre.y - 11.0f,
                                     juce::Colour (0xff4d4a45), centre.x + 10.0f, centre.y + 12.0f, true);
        collar.addColour (0.5, palette::chromeMid);
        g.setGradientFill (collar);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (juce::Colour (0xff1a1817));
        g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.6f);

        const auto barrel = radius - 3.2f;
        juce::ColourGradient hole (juce::Colour (0xff060606), centre.x, centre.y,
                                   juce::Colour (0xff2c2a28), centre.x + barrel, centre.y, true);
        g.setGradientFill (hole);
        g.fillEllipse (centre.x - barrel, centre.y - barrel, barrel * 2.0f, barrel * 2.0f);

        // Centre pin.
        g.setColour (juce::Colour (0xffb59a64));
        g.fillEllipse (centre.x - 2.0f, centre.y - 2.0f, 4.0f, 4.0f);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillEllipse (centre.x - 1.1f, centre.y - 1.2f, 1.2f, 1.2f);

        juce::Path glint;
        glint.addCentredArc (centre.x, centre.y, radius - 1.4f, radius - 1.4f, 0.0f, -2.65f, -1.35f, true);
        g.setColour (juce::Colours::white.withAlpha (0.52f));
        g.strokePath (glint, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        return;
    }

    // 1/4-inch panel jack: knurled chrome nut, threaded collar and dark bore.
    {
        juce::ColourGradient nut (juce::Colour (0xfff6f3eb), centre.x - 9.0f, centre.y - 11.0f,
                                  juce::Colour (0xff55524c), centre.x + 12.0f, centre.y + 13.0f, true);
        nut.addColour (0.34, palette::chromeLight);
        nut.addColour (0.62, palette::chromeMid);
        nut.addColour (0.84, juce::Colour (0xff77736c));
        g.setGradientFill (nut);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    }

    // Knurling around the nut.
    for (int i = 0; i < 30; ++i)
    {
        const auto angle = kTwoPi * static_cast<float> (i) / 30.0f;
        const auto dirX = std::sin (angle);
        const auto dirY = -std::cos (angle);
        const auto shade = (i % 2 == 0) ? juce::Colours::white.withAlpha (0.28f)
                                        : juce::Colours::black.withAlpha (0.36f);
        g.setColour (shade);
        g.drawLine (centre.x + dirX * (radius - 4.0f), centre.y + dirY * (radius - 4.0f),
                    centre.x + dirX * (radius - 0.8f), centre.y + dirY * (radius - 0.8f), 1.2f);
    }

    g.setColour (juce::Colour (0xff322f2b).withAlpha (0.85f));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.8f);

    const auto collarRadius = radius - 5.0f;
    {
        juce::ColourGradient collar (juce::Colour (0xff8c8880), centre.x - 7.0f, centre.y - 8.0f,
                                     juce::Colour (0xfff1eee6), centre.x + 8.0f, centre.y + 9.0f, true);
        collar.addColour (0.45, juce::Colour (0xffc3bfb5));
        g.setGradientFill (collar);
        g.fillEllipse (centre.x - collarRadius, centre.y - collarRadius,
                       collarRadius * 2.0f, collarRadius * 2.0f);
    }

    const auto boreRadius = radius - 10.0f;
    {
        juce::ColourGradient bore (juce::Colour (0xff020202), centre.x + 1.5f, centre.y + 2.0f,
                                   juce::Colour (0xff2a2724), centre.x - boreRadius, centre.y, true);
        g.setGradientFill (bore);
        g.fillEllipse (centre.x - boreRadius, centre.y - boreRadius,
                       boreRadius * 2.0f, boreRadius * 2.0f);
        g.setColour (juce::Colour (0xff0a0909));
        g.drawEllipse (centre.x - boreRadius, centre.y - boreRadius,
                       boreRadius * 2.0f, boreRadius * 2.0f, 1.4f);
    }

    // Reflections: outer highlight and bounced light inside the bore.
    {
        juce::Path glint;
        glint.addCentredArc (centre.x, centre.y, radius - 1.7f, radius - 1.7f, 0.0f, -2.62f, -1.30f, true);
        g.setColour (juce::Colours::white.withAlpha (0.62f));
        g.strokePath (glint, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

        juce::Path innerGlint;
        innerGlint.addCentredArc (centre.x, centre.y, boreRadius - 1.3f, boreRadius - 1.3f,
                                  0.0f, 0.55f, 1.7f, true);
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        g.strokePath (innerGlint, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
    }

    // Tiny age spots around the washer.
    for (int i = 0; i < 8; ++i)
    {
        const auto angle = rng.nextFloat() * kTwoPi;
        const auto distance = radius + 1.0f + rng.nextFloat() * 3.5f;
        fillSoftSpot (g, { centre.x + std::cos (angle) * distance, centre.y + std::sin (angle) * distance },
                      2.0f + rng.nextFloat() * 2.5f, juce::Colour (0xff2c2119).withAlpha (0.25f));
    }
}

void drawScrew (juce::Graphics& g, juce::Point<float> centre, float radius, float slotAngle)
{
    fillSoftSpot (g, centre.translated (1.0f, 2.0f), radius * 1.7f, juce::Colours::black.withAlpha (0.50f));

    {
        juce::ColourGradient fill (juce::Colour (0xffe7e2d8), centre.x - radius * 0.55f, centre.y - radius * 0.6f,
                                   juce::Colour (0xff5b5751), centre.x + radius * 0.65f, centre.y + radius * 0.72f, true);
        fill.addColour (0.48, juce::Colour (0xff9a958c));
        g.setGradientFill (fill);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    }

    g.setColour (juce::Colour (0xff282521).withAlpha (0.85f));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);

    const auto dirX = std::cos (slotAngle);
    const auto dirY = std::sin (slotAngle);
    const auto perpX = -dirY;
    const auto perpY = dirX;

    // Cross-head recess.
    for (int arm = 0; arm < 2; ++arm)
    {
        const auto ax = arm == 0 ? dirX : perpX;
        const auto ay = arm == 0 ? dirY : perpY;
        const auto length = radius * (arm == 0 ? 0.72f : 0.58f);

        g.setColour (juce::Colour (0xff26231f).withAlpha (0.88f));
        g.drawLine (centre.x - ax * length, centre.y - ay * length,
                    centre.x + ax * length, centre.y + ay * length, radius * 0.28f);
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        g.drawLine (centre.x - ax * length + 1.0f, centre.y - ay * length + 1.1f,
                    centre.x + ax * length + 1.0f, centre.y + ay * length + 1.1f, 0.8f);
    }
}

//==============================================================================
void drawTickRing (juce::Graphics& g, juce::Point<float> centre, bool onBlack, juce::Random& rng)
{
    const auto radius = layout::tickOuterRadius;
    const auto colour = onBlack ? palette::inkRedBright : palette::inkRed;
    constexpr float startAngle = -2.35619449f; // -135 degrees from 12 o'clock
    constexpr float endAngle = 2.35619449f;    // +135 degrees

    // Outer scale arc with a soft printed shadow.
    {
        juce::Path arcShadow;
        arcShadow.addCentredArc (centre.x, centre.y + 1.3f, radius, radius, 0.0f,
                                 startAngle, endAngle, true);
        g.setColour (juce::Colours::black.withAlpha (onBlack ? 0.55f : 0.44f));
        g.strokePath (arcShadow, juce::PathStrokeType (3.4f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));

        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour (colour.withAlpha (0.88f));
        g.strokePath (arc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }

    // Radial ticks; every third one is heavier.
    constexpr int numTicks = 18;

    for (int i = 0; i <= numTicks; ++i)
    {
        const auto angle = startAngle + (endAngle - startAngle) * static_cast<float> (i)
                                             / static_cast<float> (numTicks);
        const auto major = (i % 3 == 0);
        const auto inner = major ? 74.5f : 79.0f;
        const auto outer = 85.0f;
        const auto dirX = std::sin (angle);
        const auto dirY = -std::cos (angle);
        const auto alpha = 0.72f + rng.nextFloat() * 0.22f;

        g.setColour (juce::Colours::black.withAlpha (onBlack ? 0.50f : 0.38f));
        g.drawLine (centre.x + dirX * inner + 0.8f, centre.y + dirY * inner + 1.2f,
                    centre.x + dirX * outer + 0.8f, centre.y + dirY * outer + 1.2f,
                    (major ? 2.6f : 1.7f));

        g.setColour (colour.withAlpha (alpha));
        g.drawLine (centre.x + dirX * inner, centre.y + dirY * inner,
                    centre.x + dirX * outer, centre.y + dirY * outer,
                    major ? 2.3f : 1.45f);
    }

    // Small indexing dot at the minimum and maximum positions.
    for (const auto angle : { startAngle, endAngle })
    {
        const auto dirX = std::sin (angle);
        const auto dirY = -std::cos (angle);
        g.setColour (colour.withAlpha (0.92f));
        g.fillEllipse (centre.x + dirX * radius - 2.6f, centre.y + dirY * radius - 2.6f, 5.2f, 5.2f);
    }

    // Ink wear: little chips missing from the scale.
    for (int i = 0; i < 18; ++i)
    {
        const auto angle = startAngle + rng.nextFloat() * (endAngle - startAngle);
        const auto r = 73.0f + rng.nextFloat() * 14.0f;
        const auto chipColour = onBlack ? palette::wedgeCharcoal : palette::metalMid;
        fillRotatedEllipse (g, { centre.x + std::sin (angle) * r, centre.y - std::cos (angle) * r },
                            0.6f + rng.nextFloat() * 1.7f, 0.4f + rng.nextFloat() * 0.9f,
                            rng.nextFloat() * 3.0f, chipColour.withAlpha (0.35f + rng.nextFloat() * 0.35f));
    }
}

//==============================================================================
void drawPrintedLabels (juce::Graphics& g, juce::Random& rng)
{
    const auto red = palette::inkRed;
    const auto redBright = palette::inkRedBright;

    // Top-strip legends.
    struct TopLabel { const char* text; float centreX; };
    const TopLabel topLabels[] =
    {
        { "Power",      layout::powerLed.x },
        { "Echo Out",   layout::jackEcho.x },
        { "Direct Out", layout::jackDirect.x },
        { "Input",      layout::jackInput.x },
        { "Chorus",     1002.0f },
        { "Vibrato",    1138.0f }
    };

    for (const auto& label : topLabels)
        drawPrintedText (g, label.text,
                         { label.centreX - 85.0f, 122.0f, 170.0f, 32.0f },
                         27.5f, red, juce::Justification::centred, 0.55f);

    // Knob legends.
    struct KnobLabel { const char* text; juce::Point<float> centre; float width; float size; juce::Colour colour; };
    const KnobLabel knobLabels[] =
    {
        { "Level",          { layout::levelKnob.x,    404.0f }, 170.0f, 31.0f, red },
        { "Blend",          { layout::blendKnob.x,    404.0f }, 170.0f, 31.0f, red },
        { "Feedback",       { layout::feedbackKnob.x, 634.0f }, 200.0f, 31.0f, red },
        { "Delay",          { layout::delayKnob.x,    866.0f }, 170.0f, 31.0f, red },
        { "Chorus-Vibrato", { layout::modKnob.x,      868.0f }, 280.0f, 30.5f, redBright }
    };

    for (const auto& label : knobLabels)
        drawPrintedText (g, label.text,
                         { label.centre.x - label.width * 0.5f, label.centre.y - 18.0f,
                           label.width, 36.0f },
                         label.size, label.colour, juce::Justification::centred, 0.75f);

    // OverLoad legend sits below its lamp, between Level and the diagonal.
    drawPrintedText (g, "OverLoad",
                     { layout::overloadLed.x - 70.0f, 497.0f, 140.0f, 30.0f },
                     25.5f, red, juce::Justification::centred, 0.35f);

    // Rotated legend hugging the diagonal on the metal side.
    {
        const auto diagonalAngle = std::atan2 (632.0f - 140.0f, 952.0f - 94.0f);
        // Midpoint of the diagonal, nudged onto the brushed-metal side so the
        // legend hugs the paint line without crossing it.
        const auto normalX = std::sin (diagonalAngle);
        const auto normalY = -std::cos (diagonalAngle);
        const juce::Point<float> centre { (94.0f + 952.0f) * 0.5f + normalX * 33.0f,
                                          (140.0f + 632.0f) * 0.5f + normalY * 33.0f };

        juce::Graphics::ScopedSaveState saved (g);
        g.addTransform (juce::AffineTransform::rotation (diagonalAngle, centre.x, centre.y));
        drawPrintedText (g, "Echo / Chorus / Vibrato",
                         { centre.x - 240.0f, centre.y - 19.0f, 480.0f, 38.0f },
                         29.0f, red, juce::Justification::centred, 1.25f);
    }

    // Light abrasion across the ink so the print looks old, not freshly laser-etched.
    for (int i = 0; i < 70; ++i)
    {
        const auto x = 72.0f + rng.nextFloat() * 1136.0f;
        const auto y = 124.0f + rng.nextFloat() * 785.0f;
        const auto length = 2.0f + rng.nextFloat() * 11.0f;
        const auto a = rng.nextFloat() * 3.14159f;
        g.setColour (juce::Colour (0xffb5afa5).withAlpha (0.10f + rng.nextFloat() * 0.20f));
        g.drawLine (x, y, x + std::cos (a) * length, y + std::sin (a) * length,
                    0.5f + rng.nextFloat() * 0.7f);
    }
}

//==============================================================================
void drawWedgeArtwork (juce::Graphics& g, juce::Random& rng)
{
    const auto wedge = makeWedgePath();

    // Soft edge shadow on the metal just outside the paint line.
    {
        auto shadow = wedge;
        shadow.applyTransform (juce::AffineTransform::translation (1.2f, 2.6f));
        g.setColour (juce::Colours::black.withAlpha (0.26f));
        g.fillPath (shadow);
    }

    juce::Graphics::ScopedSaveState saved (g);
    g.reduceClipRegion (wedge);

    // Satin black paint with a soft sheen near the middle.
    {
        juce::ColourGradient base (juce::Colour (0xff242425), 140.0f, 180.0f,
                                   juce::Colour (0xff0a0a0b), 760.0f, 900.0f, false);
        base.addColour (0.24, juce::Colour (0xff19191a));
        base.addColour (0.58, juce::Colour (0xff111112));
        base.addColour (0.84, juce::Colour (0xff0c0c0d));
        g.setGradientFill (base);
        g.fillRect (0.0f, 0.0f, 1000.0f, 930.0f);
    }

    for (int i = 0; i < 26; ++i)
    {
        const auto centre = juce::Point<float> (90.0f + rng.nextFloat() * 860.0f,
                                                170.0f + rng.nextFloat() * 720.0f);
        const auto radius = 60.0f + rng.nextFloat() * 190.0f;
        fillSoftSpot (g, centre, radius,
                      (rng.nextBool() ? juce::Colours::white : juce::Colour (0xff5a5047))
                          .withAlpha (0.018f + rng.nextFloat() * 0.045f));
    }

    // Faintly pebbled paint texture.
    for (int i = 0; i < 900; ++i)
    {
        const auto x = 74.0f + rng.nextFloat() * 896.0f;
        const auto y = 146.0f + rng.nextFloat() * 760.0f;
        const auto size = 0.5f + rng.nextFloat() * 1.2f;
        g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                         .withAlpha (0.025f + rng.nextFloat() * 0.045f));
        g.fillRect (x, y, size, size);
    }

    // Scuffed, scratched play wear across the black finish.
    for (int i = 0; i < 120; ++i)
    {
        const auto x = 78.0f + rng.nextFloat() * 890.0f;
        const auto y = 150.0f + rng.nextFloat() * 752.0f;
        const auto length = 5.0f + rng.nextFloat() * 78.0f;
        const auto a = -1.35f + rng.nextFloat() * 2.7f;
        const auto light = rng.nextBool();
        g.setColour ((light ? juce::Colour (0xfff0e9dc) : juce::Colours::black)
                         .withAlpha (light ? 0.045f + rng.nextFloat() * 0.13f : 0.20f + rng.nextFloat() * 0.25f));
        g.drawLine (x, y, x + std::cos (a) * length, y + std::sin (a) * length,
                    0.55f + rng.nextFloat() * 1.0f);
    }

    for (int i = 0; i < 12; ++i)
    {
        const auto x = 100.0f + rng.nextFloat() * 820.0f;
        const auto y = 170.0f + rng.nextFloat() * 680.0f;
        const auto length = 36.0f + rng.nextFloat() * 96.0f;
        const auto a = -0.6f + rng.nextFloat() * 1.2f;
        g.setColour (juce::Colour (0xffe4ddd0).withAlpha (0.025f + rng.nextFloat() * 0.035f));
        g.drawLine (x, y, x + std::cos (a) * length, y + std::sin (a) * length,
                    5.0f + rng.nextFloat() * 9.0f);
    }

    // Dust settled in the paint.
    for (int i = 0; i < 260; ++i)
    {
        const auto x = 74.0f + rng.nextFloat() * 896.0f;
        const auto y = 146.0f + rng.nextFloat() * 760.0f;
        g.setColour (juce::Colour (0xffd7cec0).withAlpha (0.035f + rng.nextFloat() * 0.075f));
        g.fillEllipse (x, y, 0.6f + rng.nextFloat() * 1.6f, 0.6f + rng.nextFloat() * 1.3f);
    }

    // ------------------------------------------------------------------
    // Worn edge: chipped paint along the diagonal, right shoulder and base
    // ------------------------------------------------------------------
    {
        const juce::Point<float> a (86.0f, 141.0f);
        const juce::Point<float> b (952.0f, 640.0f);
        const auto diagVector = b - a;
        const auto slopeAngle = std::atan2 (diagVector.y, diagVector.x);
        const auto inward = juce::Point<float> (-std::sin (slopeAngle), std::cos (slopeAngle));

        // Diagonal edge.
        for (int i = 0; i < 105; ++i)
        {
            const auto t = rng.nextFloat();
            const auto base = a + diagVector * t;
            const auto depth = 0.4f + std::pow (rng.nextFloat(), 2.1f) * 5.2f;
            const auto centre = base + inward * depth;
            const auto radiusX = 0.6f + std::pow (rng.nextFloat(), 2.0f) * 4.6f;
            const auto radiusY = 0.5f + std::pow (rng.nextFloat(), 1.8f) * 2.1f;
            const auto rotation = slopeAngle + (rng.nextFloat() - 0.5f) * 0.9f;
            const auto colour = randomMetalChip (rng);

            fillRotatedEllipse (g, centre.translated (0.6f, 0.9f), radiusX, radiusY, rotation,
                                juce::Colours::black.withAlpha (0.55f));
            fillRotatedEllipse (g, centre, radiusX, radiusY, rotation, colour.withAlpha (0.72f + rng.nextFloat() * 0.25f));
            fillRotatedEllipse (g, centre.translated (-0.5f, -0.4f), radiusX * 0.45f, radiusY * 0.42f,
                                rotation, juce::Colours::white.withAlpha (0.28f));
        }

        // Right shoulder edge.
        for (int i = 0; i < 26; ++i)
        {
            const auto y = 672.0f + rng.nextFloat() * 234.0f;
            const auto depth = 0.5f + std::pow (rng.nextFloat(), 2.0f) * 4.2f;
            const auto centre = juce::Point<float> (973.0f - depth, y);
            const auto radiusX = 0.6f + rng.nextFloat() * 2.9f;
            const auto radiusY = 1.0f + std::pow (rng.nextFloat(), 1.8f) * 6.2f;
            fillRotatedEllipse (g, centre.translated (0.5f, 0.8f), radiusX, radiusY, 0.0f,
                                juce::Colours::black.withAlpha (0.5f));
            fillRotatedEllipse (g, centre, radiusX, radiusY, 0.0f,
                                randomMetalChip (rng).withAlpha (0.72f + rng.nextFloat() * 0.25f));
        }

        // Bottom edge.
        for (int i = 0; i < 20; ++i)
        {
            const auto x = 80.0f + rng.nextFloat() * 884.0f;
            const auto depth = 0.4f + std::pow (rng.nextFloat(), 2.0f) * 3.6f;
            const auto centre = juce::Point<float> (x, 911.4f - depth);
            const auto radiusX = 1.0f + std::pow (rng.nextFloat(), 1.8f) * 6.4f;
            const auto radiusY = 0.5f + rng.nextFloat() * 2.3f;
            fillRotatedEllipse (g, centre, radiusX, radiusY, 0.0f,
                                randomMetalChip (rng).withAlpha (0.68f + rng.nextFloat() * 0.28f));
        }

    }

    // ------------------------------------------------------------------
    // Red series badge
    // ------------------------------------------------------------------
    {
        const juce::Rectangle<float> badge (150.0f, 346.0f, 238.0f, 88.0f);
        const auto badgePath = roundedPath (badge, 4.0f);

        auto shadow = badgePath;
        shadow.applyTransform (juce::AffineTransform::translation (4.0f, 6.0f));
        juce::DropShadow (juce::Colour (0xb0000000), 10, { 0, 2 }).drawForPath (g, shadow);

        {
            juce::ColourGradient red (juce::Colour (0xffdd4b35), badge.getX(), badge.getY(),
                                      juce::Colour (0xffa51d13), badge.getX(), badge.getBottom(), false);
            red.addColour (0.42, juce::Colour (0xffc42c1e));
            red.addColour (0.78, juce::Colour (0xffb22016));
            g.setGradientFill (red);
            g.fillPath (badgePath);
        }

        {
            juce::Graphics::ScopedSaveState badgeClip (g);
            g.reduceClipRegion (badgePath);

            // Glossy top bevel.
            juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.20f), 0.0f, badge.getY(),
                                        juce::Colours::transparentWhite, 0.0f, badge.getCentreY() + 8.0f, false);
            g.setGradientFill (gloss);
            g.fillRect (badge.withHeight (badge.getHeight() * 0.55f));

            // Tiny wear marks in the red enamel.
            for (int i = 0; i < 26; ++i)
            {
                const auto x = badge.getX() + rng.nextFloat() * badge.getWidth();
                const auto y = badge.getY() + rng.nextFloat() * badge.getHeight();
                const auto length = 2.0f + rng.nextFloat() * 14.0f;
                const auto a = -0.8f + rng.nextFloat() * 1.6f;
                g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colour (0xff4f0c08))
                                 .withAlpha (0.06f + rng.nextFloat() * 0.14f));
                g.drawLine (x, y, x + std::cos (a) * length, y + std::sin (a) * length, 0.8f);
            }
        }

        // Badge bevel: dark keyline, light top lip, dark bottom shade.
        g.setColour (juce::Colour (0xff4b0c08).withAlpha (0.90f));
        g.drawRoundedRectangle (badge, 4.0f, 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.34f));
        g.drawLine (badge.getX() + 5.0f, badge.getY() + 1.4f, badge.getRight() - 5.0f, badge.getY() + 1.4f, 1.2f);
        g.setColour (juce::Colour (0xff3a0705).withAlpha (0.65f));
        g.drawLine (badge.getX() + 5.0f, badge.getBottom() - 1.4f, badge.getRight() - 5.0f, badge.getBottom() - 1.4f, 1.6f);

        // Heavy italic "ANALOG" legend inside the badge.
        const auto centre = badge.getCentre();
        auto textPath = makeTextPath (logoFont (70.0f), "ANALOG",
                                      { centre.x - 96.0f, centre.y - 25.0f, 192.0f, 50.0f },
                                      0.0f, true);
        textPath.applyTransform (juce::AffineTransform::translation (-centre.x, -centre.y)
                                     .sheared (-0.135f, 0.0f)
                                     .translated (centre.x, centre.y));

        {
            auto textShadow = textPath;
            textShadow.applyTransform (juce::AffineTransform::translation (2.2f, 3.0f));
            g.setColour (juce::Colour (0x99000000));
            g.fillPath (textShadow);
        }

        g.setColour (juce::Colour (0xff5c0e09));
        g.strokePath (textPath, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));

        {
            juce::ColourGradient letters (juce::Colour (0xfffffbf0),
                                          centre.x, badge.getY() + 18.0f,
                                          juce::Colour (0xffd7d0c4),
                                          centre.x, badge.getBottom() - 16.0f, false);
            letters.addColour (0.50, juce::Colour (0xfff1ebde));
            g.setGradientFill (letters);
            g.fillPath (textPath);
        }

        // Chipped ink on the badge lettering.
        for (int i = 0; i < 14; ++i)
        {
            const auto x = centre.x - 92.0f + rng.nextFloat() * 184.0f;
            const auto y = centre.y - 23.0f + rng.nextFloat() * 46.0f;
            fillRotatedEllipse (g, { x, y }, 0.6f + rng.nextFloat() * 1.8f, 0.4f + rng.nextFloat() * 0.8f,
                                rng.nextFloat() * 3.0f,
                                juce::Colour (0xffb52518).withAlpha (0.35f + rng.nextFloat() * 0.30f));
        }
    }

    // ------------------------------------------------------------------
    // Giant chrome name
    // ------------------------------------------------------------------
    {
        // Sized and placed so it sits entirely on the black wedge, clear of the
        // ANALOG badge above, the mode knob ring to the right and the footswitch below.
        const juce::Rectangle<float> target (108.0f, 552.0f, 528.0f, 128.0f);
        const auto font = fitLogoFont ("LeDelai", 160.0f, 540.0f, 0.0f);
        drawChromeLegend (g, "LeDelai", target, font, 0.0f);

        // Paint wear over the chrome face.
        for (int i = 0; i < 36; ++i)
        {
            const auto x = target.getX() + 10.0f + rng.nextFloat() * (target.getWidth() - 20.0f);
            const auto y = target.getY() + 8.0f + rng.nextFloat() * (target.getHeight() - 16.0f);
            const auto length = 2.0f + rng.nextFloat() * 13.0f;
            const auto a = -1.2f + rng.nextFloat() * 2.4f;
            g.setColour (rng.nextBool() ? palette::wedgeBlack.withAlpha (0.55f)
                                        : juce::Colours::white.withAlpha (0.22f));
            g.drawLine (x, y, x + std::cos (a) * length, y + std::sin (a) * length,
                        0.6f + rng.nextFloat() * 0.8f);
        }
    }

    // ------------------------------------------------------------------
    // Small brand badge (embedded onctom_logo.png) and footer legend
    // ------------------------------------------------------------------
    {
        const auto logo = layout::logoBounds;
        const auto frame = logo.expanded (5.0f);
        const auto framePath = roundedPath (frame, 11.0f);

        auto shadow = framePath;
        shadow.applyTransform (juce::AffineTransform::translation (3.0f, 5.0f));
        juce::DropShadow (juce::Colour (0xa0000000), 9, { 0, 2 }).drawForPath (g, shadow);

        juce::ColourGradient bezel (juce::Colour (0xff54514c), frame.getX(), frame.getY(),
                                    juce::Colour (0xff151413), frame.getRight(), frame.getBottom(), false);
        g.setGradientFill (bezel);
        g.fillPath (framePath);
        g.setColour (juce::Colours::black.withAlpha (0.80f));
        g.drawRoundedRectangle (frame, 11.0f, 1.6f);
        g.setColour (juce::Colours::white.withAlpha (0.24f));
        g.drawRoundedRectangle (frame.reduced (1.2f), 10.0f, 1.0f);

        const auto imagePath = roundedPath (logo, 7.0f);
        juce::Graphics::ScopedSaveState logoClip (g);
        g.reduceClipRegion (imagePath);

        const auto& image = logoImage();

        // The embedded logo has a transparent background and dark blue artwork,
        // so it sits on a small brushed-metal plate that makes the mark pop
        // against the black paint.
        {
            juce::ColourGradient plate (juce::Colour (0xffe6e1d7), logo.getX(), logo.getY(),
                                        juce::Colour (0xff9d988f), logo.getX(), logo.getBottom(), false);
            plate.addColour (0.46, juce::Colour (0xffcbc6bc));
            plate.addColour (0.72, juce::Colour (0xffb4afa5));
            g.setGradientFill (plate);
            g.fillRect (logo);

            for (int i = 0; i < 22; ++i)
            {
                const auto x = logo.getX() + rng.nextFloat() * logo.getWidth();
                const auto y = logo.getY() + rng.nextFloat() * logo.getHeight();
                g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                                 .withAlpha (0.035f + rng.nextFloat() * 0.06f));
                g.drawLine (x, y, x + rng.nextFloat() * 0.8f - 0.4f,
                            y + 6.0f + rng.nextFloat() * 20.0f, 0.6f);
            }
        }

        if (image.isValid())
        {
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (image, logo, juce::RectanglePlacement::fillDestination, false);
            // A second pass deepens the semi-transparent artwork so the small
            // mark stays legible on the bright plate.
            g.drawImage (image, logo, juce::RectanglePlacement::fillDestination, false);
            // Subtle glass-like shade in the corner so the badge sits in its bezel.
            juce::ColourGradient innerShade (juce::Colours::transparentBlack, logo.getX(), logo.getY(),
                                             juce::Colours::black.withAlpha (0.16f), logo.getRight(), logo.getBottom(), false);
            g.setGradientFill (innerShade);
            g.fillRect (logo);
        }

        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.drawRoundedRectangle (logo, 7.0f, 1.4f);
    }

    // Small footer tagline tucked under the chrome name.
    drawSpacedText (g, juce::String (juce::CharPointer_UTF8 ("ANALOG DELAY  \xe2\x80\xa2  MADE FOR MUSIC")),
                    { 108.0f, 692.0f, 528.0f, 20.0f },
                    taglineFont (11.5f, 0.0f),
                    palette::inkCream.withAlpha (0.62f),
                    juce::Justification::centred, 2.1f);

    // Slight darkening towards the wedge edges so it sits in the enclosure.
    {
        juce::ColourGradient edgeShade (juce::Colours::transparentBlack, 500.0f, 520.0f,
                                        juce::Colours::black.withAlpha (0.30f), 980.0f, 520.0f, true);
        g.setGradientFill (edgeShade);
        g.fillRect (0.0f, 0.0f, 1000.0f, 930.0f);
    }
}

//==============================================================================
void drawFinalWear (juce::Graphics& g, const juce::Rectangle<float>& face, juce::Random& rng)
{
    // A last pass of light hairline scratches across print and paint.
    for (int i = 0; i < 64; ++i)
    {
        const auto x = face.getX() + rng.nextFloat() * face.getWidth();
        const auto y = face.getY() + rng.nextFloat() * face.getHeight();
        const auto length = 10.0f + rng.nextFloat() * 120.0f;
        const auto a = -1.45f + rng.nextFloat() * 2.9f;
        const auto light = rng.nextBool();

        g.setColour ((light ? juce::Colours::white : juce::Colours::black)
                         .withAlpha (light ? 0.045f + rng.nextFloat() * 0.10f : 0.10f + rng.nextFloat() * 0.14f));
        g.drawLine (x, y, x + std::cos (a) * length, y + std::sin (a) * length,
                    0.55f + rng.nextFloat() * 0.8f);
    }

    // Scattered grime in the corners and along the seams.
    for (int i = 0; i < 60; ++i)
    {
        const auto edge = rng.nextInt (4);
        juce::Point<float> p;

        if (edge == 0)
            p = { face.getX() + rng.nextFloat() * face.getWidth(), face.getY() + rng.nextFloat() * 34.0f };
        else if (edge == 1)
            p = { face.getX() + rng.nextFloat() * face.getWidth(), face.getBottom() - rng.nextFloat() * 34.0f };
        else if (edge == 2)
            p = { face.getX() + rng.nextFloat() * 38.0f, face.getY() + rng.nextFloat() * face.getHeight() };
        else
            p = { face.getRight() - rng.nextFloat() * 38.0f, face.getY() + rng.nextFloat() * face.getHeight() };

        fillSoftSpot (g, p, 5.0f + rng.nextFloat() * 16.0f,
                      juce::Colour (0xff2f251c).withAlpha (0.06f + rng.nextFloat() * 0.12f));
    }

    // Inner edge shading, top shadow and a crisp bevel.
    {
        juce::ColourGradient topShade (juce::Colours::black.withAlpha (0.20f), face.getX(), face.getY(),
                                       juce::Colours::transparentBlack, face.getX(), face.getY() + 24.0f, false);
        g.setGradientFill (topShade);
        g.fillRect (face.getX(), face.getY(), face.getWidth(), 24.0f);

        juce::ColourGradient leftShade (juce::Colours::black.withAlpha (0.24f), face.getX(), face.getY(),
                                        juce::Colours::transparentBlack, face.getX() + 20.0f, face.getY(), false);
        g.setGradientFill (leftShade);
        g.fillRect (face.getX(), face.getY(), 20.0f, face.getHeight());

        juce::ColourGradient rightShade (juce::Colours::transparentBlack, face.getRight() - 22.0f, face.getY(),
                                         juce::Colours::black.withAlpha (0.28f), face.getRight(), face.getY(), false);
        g.setGradientFill (rightShade);
        g.fillRect (face.getRight() - 22.0f, face.getY(), 22.0f, face.getHeight());

        juce::ColourGradient bottomShade (juce::Colours::transparentBlack, face.getX(), face.getBottom() - 20.0f,
                                          juce::Colours::black.withAlpha (0.28f), face.getX(), face.getBottom(), false);
        g.setGradientFill (bottomShade);
        g.fillRect (face.getX(), face.getBottom() - 20.0f, face.getWidth(), 20.0f);
    }
}
} // namespace

//==============================================================================
MainPanel::MainPanel (LeDelaiAudioProcessor& processorToControl)
    : processor (processorToControl),
      levelKnob ("Level"),
      blendKnob ("Blend"),
      feedbackKnob ("Feedback"),
      delayKnob ("Delay"),
      modulationKnob ("Chorus/Vibrato"),
      modeSwitch(),
      footSwitch(),
      powerLed (processorToControl, LedIndicator::Role::power),
      overloadLed (processorToControl, LedIndicator::Role::overload)
{
    setOpaque (true);
    setSize (layout::designWidth, layout::designHeight);

    addAndMakeVisible (powerLed);
    addAndMakeVisible (overloadLed);
    addAndMakeVisible (modeSwitch);
    addAndMakeVisible (footSwitch);
    addAndMakeVisible (levelKnob);
    addAndMakeVisible (blendKnob);
    addAndMakeVisible (feedbackKnob);
    addAndMakeVisible (delayKnob);
    addAndMakeVisible (modulationKnob);

    // Double-clicking a knob returns it to the factory default.
    levelKnob.setDoubleClickReturnValue (true, Defaults::level);
    blendKnob.setDoubleClickReturnValue (true, Defaults::blend);
    feedbackKnob.setDoubleClickReturnValue (true, Defaults::feedback);
    delayKnob.setDoubleClickReturnValue (true, Defaults::delay);
    modulationKnob.setDoubleClickReturnValue (true, Defaults::modulation);

    auto& state = processor.getValueTreeState();

    levelAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, ParamID::level, levelKnob);
    blendAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, ParamID::blend, blendKnob);
    feedbackAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, ParamID::feedback, feedbackKnob);
    delayAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, ParamID::delay, delayKnob);
    modulationAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, ParamID::modulation, modulationKnob);
    modeAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, ParamID::vibrato, modeSwitch);
    footswitchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, ParamID::bypass, footSwitch);

    resized();
}

MainPanel::~MainPanel() = default;

void MainPanel::resized()
{
    auto centreKnob = [this] (juce::Component& knob, juce::Point<float> centre)
    {
        const auto size = juce::roundToInt (layout::knobSize);
        knob.setBounds (juce::roundToInt (centre.x) - size / 2,
                        juce::roundToInt (centre.y) - size / 2,
                        size, size);
    };

    centreKnob (levelKnob, layout::levelKnob);
    centreKnob (blendKnob, layout::blendKnob);
    centreKnob (feedbackKnob, layout::feedbackKnob);
    centreKnob (delayKnob, layout::delayKnob);
    centreKnob (modulationKnob, layout::modKnob);

    modeSwitch.setBounds (layout::modeSwitchBounds.toNearestInt());
    footSwitch.setBounds (layout::footSwitchBounds.toNearestInt());

    const auto ledSize = 88;
    powerLed.setBounds (juce::roundToInt (layout::powerLed.x) - ledSize / 2,
                        juce::roundToInt (layout::powerLed.y) - ledSize / 2,
                        ledSize, ledSize);
    overloadLed.setBounds (juce::roundToInt (layout::overloadLed.x) - ledSize / 2,
                           juce::roundToInt (layout::overloadLed.y) - ledSize / 2,
                           ledSize, ledSize);

    if (! artwork.isValid())
        buildArtwork();
}

void MainPanel::refreshArtwork()
{
    artwork = {};
    buildArtwork();
    repaint();
}

void MainPanel::buildArtwork()
{
    const auto width = static_cast<int> (std::round (layout::designWidth * kArtworkScale));
    const auto height = static_cast<int> (std::round (layout::designHeight * kArtworkScale));

    artwork = juce::Image (juce::Image::ARGB, width, height, true);

    juce::Graphics g (artwork);
    g.addTransform (juce::AffineTransform::scale (kArtworkScale));
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    drawArtwork (g, kArtworkScale);
}

void MainPanel::drawArtwork (juce::Graphics& g, float artworkScale)
{
    juce::ignoreUnused (artworkScale);

    juce::Random rng (0x1ed31a17);

    drawBackdrop (g, rng);
    drawEnclosure (g, rng);

    const auto face = faceplateBounds();
    const auto facePath = roundedPath (face, 8.0f);

    {
        juce::Graphics::ScopedSaveState faceClip (g);
        g.reduceClipRegion (facePath);

        drawFaceMetal (g, face, rng);
        drawTopStrip (g, face, rng);

        // Top-strip hardware.
        drawScrew (g, { 94.0f, 81.0f }, 6.2f, 0.55f);
        drawScrew (g, { 924.0f, 81.0f }, 6.2f, -0.35f);
        drawScrew (g, { 1188.0f, 81.0f }, 6.2f, 0.25f);

        drawJack (g, layout::jackPower, true, 0x1001);
        drawJack (g, layout::jackEcho, false, 0x1002);
        drawJack (g, layout::jackDirect, false, 0x1003);
        drawJack (g, layout::jackInput, false, 0x1004);

        // Painted black wedge with its legends and small brand badge.
        drawWedgeArtwork (g, rng);

        // Control scales.
        drawTickRing (g, layout::levelKnob, false, rng);
        drawTickRing (g, layout::blendKnob, false, rng);
        drawTickRing (g, layout::feedbackKnob, false, rng);
        drawTickRing (g, layout::delayKnob, false, rng);
        drawTickRing (g, layout::modKnob, true, rng);

        // Screen-printed legends.
        drawPrintedLabels (g, rng);

        // Final hairlines, corner grime and inner bevel shading.
        drawFinalWear (g, face, rng);

        // Mounting screws in the lower corners.
        drawScrew (g, { 93.0f, 894.0f }, 6.6f, 0.82f);
        drawScrew (g, { 1187.0f, 894.0f }, 6.6f, -0.48f);
    }

    // Crisp rim around the faceplate.
    g.setColour (juce::Colour (0xff1b1917).withAlpha (0.86f));
    g.drawRoundedRectangle (face, 8.0f, 2.2f);
    g.setColour (juce::Colours::white.withAlpha (0.20f));
    g.drawRoundedRectangle (face.reduced (1.8f), 6.5f, 1.0f);

    // A tiny chip at the lower-right corner where the case has been knocked.
    {
        juce::Random cornerRng (0xc0a51e);
        for (int i = 0; i < 12; ++i)
        {
            const auto x = 1214.0f - cornerRng.nextFloat() * 16.0f;
            const auto y = 928.0f - cornerRng.nextFloat() * 13.0f;
            g.setColour (juce::Colour (0xffd5cfc4).withAlpha (0.25f + cornerRng.nextFloat() * 0.45f));
            g.fillEllipse (x, y, 1.0f + cornerRng.nextFloat() * 3.6f, 0.8f + cornerRng.nextFloat() * 2.8f);
        }
    }
}

void MainPanel::paint (juce::Graphics& g)
{
    if (artwork.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (artwork, getLocalBounds().toFloat(),
                     juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        g.fillAll (palette::backdrop);
    }
}
} // namespace ledelai::ui
