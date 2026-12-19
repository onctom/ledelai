#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ledelai::ui
{
//==============================================================================
/** Rotary control painted as a chunky black bakelite knob with a cream pointer. */
class VintageKnob : public juce::Slider
{
public:
    explicit VintageKnob (const juce::String& displayName);

    void paint (juce::Graphics& g) override;
    juce::String getTooltip() override;

    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;
    void focusGained (FocusChangeType cause) override;
    void focusLost (FocusChangeType cause) override;

private:
    float knobAngle() noexcept;

    juce::String name;
    bool hovered = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VintageKnob)
};
} // namespace ledelai::ui
