#pragma once

#include "PluginProcessor.h"
#include "ui/MainPanel.h"
#include "ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace ledelai
{
//==============================================================================
/** Resizable editor that scales the fixed 1280 x 960 pedal artwork as one piece. */
class LeDelaiAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit LeDelaiAudioProcessorEditor (LeDelaiAudioProcessor& processorToControl);
    ~LeDelaiAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    static constexpr int preferredWidth = ui::layout::designWidth;
    static constexpr int preferredHeight = ui::layout::designHeight;
    static constexpr int minimumWidth = 800;
    static constexpr int minimumHeight = 600;
    static constexpr int maximumWidth = 1920;
    static constexpr int maximumHeight = 1440;

    LeDelaiAudioProcessor& processorRef;
    ui::MainPanel mainPanel;
    juce::TooltipWindow tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LeDelaiAudioProcessorEditor)
};
} // namespace ledelai
