#pragma once

#include "PluginProcessor.h"
#include "ui/FootSwitch.h"
#include "ui/Knob.h"
#include "ui/Led.h"
#include "ui/ModeSwitch.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace ledelai::ui
{
//==============================================================================
/** The complete 1280 x 960 pedal face: cached hand-painted artwork plus live controls. */
class MainPanel : public juce::Component
{
public:
    explicit MainPanel (LeDelaiAudioProcessor& processorToControl);
    ~MainPanel() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    /** Rebuilds the cached artwork bitmap. Called automatically on first resize. */
    void refreshArtwork();

private:
    void buildArtwork();
    void drawArtwork (juce::Graphics& g, float artworkScale);

    LeDelaiAudioProcessor& processor;

    juce::Image artwork;

    VintageKnob levelKnob;
    VintageKnob blendKnob;
    VintageKnob feedbackKnob;
    VintageKnob delayKnob;
    VintageKnob modulationKnob;

    ModeSwitch modeSwitch;
    FootSwitch footSwitch;
    LedIndicator powerLed;
    LedIndicator overloadLed;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> blendAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> feedbackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> delayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modulationAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> footswitchAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};
} // namespace ledelai::ui
