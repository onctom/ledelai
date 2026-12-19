#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace ledelai::ui
{
//==============================================================================
/** Fixed design canvas. Every child and every painted primitive uses these coordinates. */
namespace layout
{
inline constexpr int designWidth = 1280;
inline constexpr int designHeight = 960;

inline constexpr float enclosureX = 38.0f;
inline constexpr float enclosureY = 24.0f;
inline constexpr float enclosureW = 1204.0f;
inline constexpr float enclosureH = 912.0f;

inline constexpr float faceX = 58.0f;
inline constexpr float faceY = 48.0f;
inline constexpr float faceW = 1164.0f;
inline constexpr float faceH = 876.0f;
inline constexpr float stripBottom = 114.0f;

inline constexpr float knobRadius = 64.0f;
inline constexpr float tickOuterRadius = 86.0f;

inline const juce::Point<float> levelKnob    { 812.0f, 300.0f };
inline const juce::Point<float> blendKnob    { 1076.0f, 300.0f };
inline const juce::Point<float> feedbackKnob { 1076.0f, 520.0f };
inline const juce::Point<float> delayKnob    { 1076.0f, 744.0f };
inline const juce::Point<float> modKnob      { 730.0f, 750.0f };

inline constexpr float knobSize = 172.0f;

inline const juce::Point<float> powerLed    { 282.0f, 167.0f };
inline const juce::Point<float> overloadLed { 812.0f, 468.0f };

inline const juce::Point<float> jackPower   { 282.0f, 81.0f };
inline const juce::Point<float> jackEcho    { 470.0f, 81.0f };
inline const juce::Point<float> jackDirect  { 648.0f, 81.0f };
inline const juce::Point<float> jackInput   { 826.0f, 81.0f };

inline const juce::Rectangle<float> modeSwitchBounds { 1016.0f, 50.0f, 108.0f, 62.0f };
inline const juce::Rectangle<float> footSwitchBounds { 190.0f, 728.0f, 156.0f, 150.0f };
inline const juce::Rectangle<float> logoBounds       { 882.0f, 834.0f, 64.0f, 64.0f };
} // namespace layout

//==============================================================================
/** Shared palette: warm brushed aluminium, chipped black paint and worn red ink. */
namespace palette
{
inline const juce::Colour backdrop      { 0xff090a0b };
inline const juce::Colour backdropGlow  { 0xff25211d };

inline const juce::Colour metalLight    { 0xffcfc9be };
inline const juce::Colour metalMid      { 0xffa9a49b };
inline const juce::Colour metalDark     { 0xff716d66 };
inline const juce::Colour metalDeep     { 0xff3f3c37 };
inline const juce::Colour metalEdge     { 0xff8d887f };

inline const juce::Colour wedgeBlack    { 0xff101011 };
inline const juce::Colour wedgeCharcoal { 0xff1d1d1e };

inline const juce::Colour inkRed        { 0xffcb3323 };
inline const juce::Colour inkRedBright  { 0xffe04b36 };
inline const juce::Colour inkRedDark    { 0xff8b1e15 };
inline const juce::Colour inkCream      { 0xffe8e0d1 };

inline const juce::Colour chromeLight   { 0xfff4f1e8 };
inline const juce::Colour chromeMid     { 0xffbcb8ae };
inline const juce::Colour chromeDark    { 0xff68655f };
inline const juce::Colour knobBlack     { 0xff141415 };
inline const juce::Colour pointerCream  { 0xfff1ebdd };

inline const juce::Colour ledOn         { 0xffff3b20 };
inline const juce::Colour ledOff        { 0xff3c100c };
} // namespace palette

//==============================================================================
juce::Font labelFont (float height, bool semiBold = true, float tracking = 0.0f);
juce::Font italicLabelFont (float height, float tracking = 0.0f);
juce::Font logoFont (float height, float tracking = 0.0f);
juce::Font taglineFont (float height, float tracking = 0.0f);

const juce::Image& logoImage();

/** Draws text with explicit per-character tracking. */
void drawSpacedText (juce::Graphics& g,
                     const juce::String& text,
                     juce::Rectangle<float> area,
                     const juce::Font& font,
                     juce::Colour colour,
                     juce::Justification justification = juce::Justification::centred,
                     float tracking = 0.0f);

/** Draws a worn screen-printed legend with a soft dark edge and a faint ink shadow. */
void drawPrintedText (juce::Graphics& g,
                      const juce::String& text,
                      juce::Rectangle<float> area,
                      float fontSize,
                      juce::Colour colour,
                      juce::Justification justification = juce::Justification::centred,
                      float tracking = 1.0f);

/** Builds the black diagonal wedge path used on the faceplate. */
juce::Path makeWedgePath();

/** Builds a font whose width fits within maxWidth, starting at preferredHeight. */
juce::Font fitLogoFont (const juce::String& text, float preferredHeight, float maxWidth, float tracking = 0.0f);

/** Builds a glyph outline path centred inside target. */
juce::Path makeTextPath (const juce::Font& font,
                         const juce::String& text,
                         juce::Rectangle<float> target,
                         float tracking = 0.0f,
                         bool useBounds = true);

/** Draws the big chrome brand legend with bevel, outline and soft shadow. */
void drawChromeLegend (juce::Graphics& g,
                       const juce::String& text,
                       juce::Rectangle<float> target,
                       const juce::Font& font,
                       float tracking = 0.0f);
} // namespace ledelai::ui
