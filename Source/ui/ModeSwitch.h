#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ledelai::ui
{
//==============================================================================
/** Top-panel slide switch: left = Chorus, right = Vibrato. */
class ModeSwitch : public juce::Button,
                   private juce::Timer
{
public:
    ModeSwitch();

    void paintButton (juce::Graphics& g,
                      bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override;

    juce::String getTooltip() override;

private:
    void timerCallback() override;
    void buttonStateChanged() override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;

    float sliderPosition = 0.0f; // 0 = Chorus, 1 = Vibrato
    float pressDepth = 0.0f;
    bool hovered = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModeSwitch)
};
} // namespace ledelai::ui
