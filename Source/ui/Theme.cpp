#include "ui/Theme.h"

#include "LeDelaiAssets.h"

#include <cmath>

namespace ledelai::ui
{
namespace
{
juce::Typeface::Ptr makeTypeface (const void* data, int size)
{
    if (data == nullptr || size <= 0)
        return {};

    return juce::Typeface::createSystemTypefaceFor (data, static_cast<size_t> (size));
}

const juce::Typeface::Ptr& mediumTypeface()
{
    static const auto typeface = makeTypeface (LeDelaiAssets::BarlowCondensedMedium_ttf,
                                               LeDelaiAssets::BarlowCondensedMedium_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& semiBoldTypeface()
{
    static const auto typeface = makeTypeface (LeDelaiAssets::BarlowCondensedSemiBold_ttf,
                                               LeDelaiAssets::BarlowCondensedSemiBold_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& italicTypeface()
{
    static const auto typeface = makeTypeface (LeDelaiAssets::BarlowCondensedSemiBoldItalic_ttf,
                                               LeDelaiAssets::BarlowCondensedSemiBoldItalic_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& quicksandBoldTypeface()
{
    static const auto typeface = makeTypeface (LeDelaiAssets::Quicksand_Bold_ttf,
                                               LeDelaiAssets::Quicksand_Bold_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& quicksandMediumTypeface()
{
    static const auto typeface = makeTypeface (LeDelaiAssets::Quicksand_Medium_ttf,
                                               LeDelaiAssets::Quicksand_Medium_ttfSize);
    return typeface;
}
} // namespace

//==============================================================================
juce::Font labelFont (float height, bool semiBold, float tracking)
{
    const auto& typeface = semiBold ? semiBoldTypeface() : mediumTypeface();
    return juce::Font (juce::FontOptions (typeface).withHeight (height))
        .withExtraKerningFactor (tracking);
}

juce::Font italicLabelFont (float height, float tracking)
{
    return juce::Font (juce::FontOptions (italicTypeface()).withHeight (height))
        .withExtraKerningFactor (tracking);
}

juce::Font logoFont (float height, float tracking)
{
    return juce::Font (juce::FontOptions (quicksandBoldTypeface()).withHeight (height))
        .withExtraKerningFactor (tracking);
}

juce::Font taglineFont (float height, float tracking)
{
    return juce::Font (juce::FontOptions (quicksandMediumTypeface()).withHeight (height))
        .withExtraKerningFactor (tracking);
}

const juce::Image& logoImage()
{
    static const auto image = []
    {
        return juce::ImageFileFormat::loadFrom (LeDelaiAssets::onctom_logo_png,
                                                static_cast<size_t> (LeDelaiAssets::onctom_logo_pngSize));
    }();

    return image;
}

//==============================================================================
void drawSpacedText (juce::Graphics& g,
                     const juce::String& text,
                     juce::Rectangle<float> area,
                     const juce::Font& font,
                     juce::Colour colour,
                     juce::Justification justification,
                     float tracking)
{
    if (text.isEmpty())
        return;

    g.setFont (font);
    g.setColour (colour);

    const auto glyphWidth = [&font] (const juce::String& character)
    {
        return juce::GlyphArrangement::getStringWidth (font, character);
    };

    auto totalWidth = 0.0f;
    std::array<std::pair<juce::String, float>, 64> characters;
    auto characterCount = 0;

    for (int i = 0; i < text.length() && characterCount < static_cast<int> (characters.size()); ++i)
    {
        const auto character = text.substring (i, i + 1);
        const auto width = glyphWidth (character);
        characters[static_cast<size_t> (characterCount++)] = { character, width };
        totalWidth += width + tracking;
    }

    totalWidth = juce::jmax (0.0f, totalWidth - tracking);

    auto drawX = area.getX();

    if (justification.testFlags (juce::Justification::horizontallyCentred))
        drawX = area.getCentreX() - totalWidth * 0.5f;
    else if (justification.testFlags (juce::Justification::right))
        drawX = area.getRight() - totalWidth;

    for (int i = 0; i < characterCount; ++i)
    {
        const auto& entry = characters[static_cast<size_t> (i)];

        g.drawText (entry.first,
                    juce::Rectangle<float> (drawX, area.getY(), entry.second + 3.0f, area.getHeight()),
                    juce::Justification::centredLeft,
                    false);

        drawX += entry.second + tracking;
    }
}

void drawPrintedText (juce::Graphics& g,
                      const juce::String& text,
                      juce::Rectangle<float> area,
                      float fontSize,
                      juce::Colour colour,
                      juce::Justification justification,
                      float tracking)
{
    // Tracking is applied by drawSpacedText itself, so the font is built without
    // extra kerning to avoid counting the same spacing twice.
    const auto font = labelFont (fontSize, true, 0.0f);

    // A dark edge and a low soft shadow make the ink feel screen-printed onto metal.
    drawSpacedText (g, text, area.translated (0.0f, 1.3f), font,
                    juce::Colours::black.withAlpha (0.55f), justification, tracking);
    drawSpacedText (g, text, area.translated (0.0f, 0.5f), font,
                    colour.darker (0.50f).withAlpha (0.65f), justification, tracking);
    drawSpacedText (g, text, area, font, colour, justification, tracking);
}

//==============================================================================
juce::Path makeWedgePath()
{
    using namespace layout;

    // Top-left corner begins under the top strip; the diagonal runs down to the
    // right shoulder, then drops to the bottom edge, exactly as on the pedal.
    juce::Path path;
    path.startNewSubPath (82.0f, 142.0f);
    path.lineTo (94.0f, 140.0f);
    path.lineTo (952.0f, 632.0f);
    path.quadraticTo (974.0f, 646.0f, 974.0f, 674.0f);
    path.lineTo (974.0f, 900.0f);
    path.quadraticTo (974.0f, 912.0f, 962.0f, 912.0f);
    path.lineTo (82.0f, 912.0f);
    path.quadraticTo (70.0f, 912.0f, 70.0f, 900.0f);
    path.lineTo (70.0f, 156.0f);
    path.quadraticTo (70.0f, 144.0f, 82.0f, 142.0f);
    path.closeSubPath();

    return path;
}

juce::Font fitLogoFont (const juce::String& text, float preferredHeight, float maxWidth, float tracking)
{
    auto font = logoFont (preferredHeight, tracking);
    const auto width = juce::GlyphArrangement::getStringWidth (font, text);

    if (width > maxWidth && width > 0.0f)
        font = logoFont (preferredHeight * maxWidth / width, tracking);

    return font;
}

juce::Path makeTextPath (const juce::Font& font,
                         const juce::String& text,
                         juce::Rectangle<float> target,
                         float tracking,
                         bool useBounds)
{
    juce::GlyphArrangement glyphs;
    auto drawX = 0.0f;

    if (std::abs (tracking) < 0.001f)
    {
        glyphs.addLineOfText (font, text, 0.0f, 0.0f);
    }
    else
    {
        for (int i = 0; i < text.length(); ++i)
        {
            const auto character = text.substring (i, i + 1);
            glyphs.addLineOfText (font, character, drawX, 0.0f);
            drawX += juce::GlyphArrangement::getStringWidth (font, character) + tracking;
        }
    }

    juce::Path path;
    glyphs.createPath (path);

    const auto source = useBounds ? path.getBounds() : juce::Rectangle<float> (0.0f, -font.getAscent(),
                                                                               juce::GlyphArrangement::getStringWidth (font, text),
                                                                               font.getHeight());
    const auto scaleX = source.getWidth() > 0.0f ? target.getWidth() / source.getWidth() : 1.0f;
    const auto scaleY = source.getHeight() > 0.0f ? target.getHeight() / source.getHeight() : 1.0f;

    if (useBounds)
    {
        juce::Path scaled;
        const auto transform = juce::AffineTransform::scale (scaleX, scaleY)
                                   .translated (target.getX(), target.getY())
                                   .translated (-source.getX() * scaleX, -source.getY() * scaleY);
        path.applyTransform (transform);
        return path;
    }

    const auto translateX = target.getCentreX() - source.getWidth() * 0.5f;
    const auto translateY = target.getCentreY() - source.getCentreY();
    path.applyTransform (juce::AffineTransform::translation (translateX, translateY));
    return path;
}

void drawChromeLegend (juce::Graphics& g,
                       const juce::String& text,
                       juce::Rectangle<float> target,
                       const juce::Font& font,
                       float tracking)
{
    const auto path = makeTextPath (font, text, target, tracking, true);
    const auto bounds = path.getBounds();

    // Soft cast shadow down and to the right.
    {
        auto shadow = path;
        shadow.applyTransform (juce::AffineTransform::translation (5.0f, 8.0f));
        juce::DropShadow (juce::Colour (0xb8000000), 9, { 0, 2 }).drawForPath (g, shadow);
    }

    // Dark extruded side wall gives the letters real thickness above the paint.
    {
        auto wall = path;
        wall.applyTransform (juce::AffineTransform::translation (0.0f, 5.5f));
        g.setColour (juce::Colour (0xff211f1c));
        g.fillPath (wall);
        g.strokePath (wall, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    }

    // Dark outer keyline around the chrome face.
    g.setColour (juce::Colour (0xff151413));
    g.strokePath (path, juce::PathStrokeType (5.5f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));

    // Polished chrome: a bright sky band, a dark horizon and a second bounce below.
    juce::ColourGradient chrome (juce::Colour (0xfffdfcf7),
                                 bounds.getCentreX(), bounds.getY(),
                                 juce::Colour (0xff9b978f),
                                 bounds.getCentreX(), bounds.getBottom(),
                                 false);
    chrome.addColour (0.12, juce::Colour (0xffe9e5dc));
    chrome.addColour (0.27, juce::Colour (0xffcbc7be));
    chrome.addColour (0.40, juce::Colour (0xff95918a));
    chrome.addColour (0.49, juce::Colour (0xffd6d2c9));
    chrome.addColour (0.58, juce::Colour (0xfff9f6ef));
    chrome.addColour (0.70, juce::Colour (0xffc4c0b7));
    chrome.addColour (0.84, juce::Colour (0xff8b8780));
    chrome.addColour (0.93, juce::Colour (0xffbdb8af));
    chrome.addColour (1.00, juce::Colour (0xff8f8b84));
    g.setGradientFill (chrome);
    g.fillPath (path);

    // Faint internal bevel highlight along the top edges.
    {
        juce::Graphics::ScopedSaveState clipped (g);
        g.reduceClipRegion (path);
        auto bevel = path;
        bevel.applyTransform (juce::AffineTransform::translation (0.0f, 1.6f));
        g.setColour (juce::Colours::white.withAlpha (0.34f));
        g.strokePath (bevel, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }
}
} // namespace ledelai::ui
