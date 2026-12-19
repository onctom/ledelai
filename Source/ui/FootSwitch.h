#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ledelai::ui
{
//==============================================================================
/** Heavy chrome stomp switch. Toggle state true = bypassed (switch resting down). */
class FootSwitch : public juce::Button,
                   private juce::Timer
{
public:
    FootSwitch();

    void paintButton (juce::Graphics& g,
                      bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override;

    juce::String getTooltip() override;

    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;

private:
    void timerCallback() override;
    void buttonStateChanged() override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;

    float pressAmount = 0.0f;
    bool hovered = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FootSwitch)
};
} // namespace ledelai::ui
