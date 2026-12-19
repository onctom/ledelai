#pragma once

#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace ledelai::ui
{
//==============================================================================
/** Panel jewel lamp: steady Power lamp or activity-driven OverLoad lamp. */
class LedIndicator : public juce::Component,
                     private juce::Timer
{
public:
    enum class Role { power, overload };

    LedIndicator (LeDelaiAudioProcessor& processorToUse, Role roleToShow);

    void paint (juce::Graphics& g) override;

private:
    void timerCallback() override;

    LeDelaiAudioProcessor& processor;
    Role role;
    float displayLevel = 0.0f;
    bool lastOnState = false;
    bool lastBypassed = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LedIndicator)
};
} // namespace ledelai::ui
