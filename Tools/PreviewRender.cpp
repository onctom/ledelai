#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Version.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <cmath>
#include <iostream>

//==============================================================================
/** Renders the complete editor to a PNG without opening a window.

    Usage: LeDelaiPreview [output.png] [scale] [--vibrato] [--bypass] [--hot]
*/
int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    auto outputPath = juce::String ("ledelai-preview.png");
    auto scale = 1.5f;
    auto showVibrato = false;
    auto showBypass = false;
    auto showOverload = false;
    auto positionalCount = 0;

    for (int i = 1; i < argc; ++i)
    {
        const juce::String argument (argv[i]);

        if (argument == "--vibrato")
            showVibrato = true;
        else if (argument == "--bypass")
            showBypass = true;
        else if (argument == "--hot")
            showOverload = true;
        else if (positionalCount == 0)
        {
            outputPath = argument;
            ++positionalCount;
        }
        else if (positionalCount == 1)
        {
            scale = argument.getFloatValue();
            ++positionalCount;
        }
    }

    const auto workingDirectory = juce::File::getCurrentWorkingDirectory();
    const auto output = workingDirectory.getChildFile (outputPath);
    scale = juce::jlimit (0.5f, 3.0f, scale);

    ledelai::LeDelaiAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    auto& state = processor.getValueTreeState();

    auto setParameter = [&state] (const char* id, float plainValue)
    {
        if (auto* parameter = state.getParameter (id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
    };

    // A musical showcase setting: warm, spacious repeats with a gentle chorus.
    setParameter (ledelai::ParamID::level, showOverload ? 8.6f : 6.2f);
    setParameter (ledelai::ParamID::blend, 5.4f);
    setParameter (ledelai::ParamID::feedback, 4.3f);
    setParameter (ledelai::ParamID::delay, 342.0f);
    setParameter (ledelai::ParamID::modulation, 3.6f);
    setParameter (ledelai::ParamID::vibrato, showVibrato ? 1.0f : 0.0f);
    setParameter (ledelai::ParamID::bypass, showBypass ? 1.0f : 0.0f);

    auto renderHotBurst = [&processor]()
    {
        // A short, loud passage so the OverLoad lamp can be shown in documentation.
        constexpr double sampleRate = 48000.0;
        constexpr double frequency = 220.0;
        constexpr int totalSamples = 4096;

        juce::AudioBuffer<float> buffer (2, totalSamples);

        for (int i = 0; i < totalSamples; ++i)
        {
            const auto value = 0.92f * std::sin (2.0 * juce::MathConstants<double>::pi
                                                 * frequency * static_cast<double> (i) / sampleRate);
            buffer.setSample (0, i, value);
            buffer.setSample (1, i, value);
        }

        juce::MidiBuffer midi;
        processor.processBlock (buffer, midi);
    };

    if (showOverload)
    {
        // Drive the engine into its limiter momentarily, then restore the
        // showcase knob positions; the OverLoad lamp holds its glow.
        setParameter (ledelai::ParamID::level, 10.0f);
        setParameter (ledelai::ParamID::blend, 0.0f);
        renderHotBurst();
        setParameter (ledelai::ParamID::level, 8.6f);
        setParameter (ledelai::ParamID::blend, 5.4f);
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

    if (editor == nullptr)
    {
        std::cerr << "Could not create the editor\n";
        return 1;
    }

    editor->setSize (ledelai::ui::layout::designWidth, ledelai::ui::layout::designHeight);

    // Let buttons settle and the OverLoad hold settle onto its bright state.
    if (auto* messageManager = juce::MessageManager::getInstanceWithoutCreating())
        messageManager->runDispatchLoopUntil (80);

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(),
                                                        true,
                                                        scale);

    output.getParentDirectory().createDirectory();
    output.deleteFile();

    juce::FileOutputStream stream (output);

    if (! stream.openedOk())
    {
        std::cerr << "Could not open " << output.getFullPathName() << " for writing\n";
        return 1;
    }

    juce::PNGImageFormat png;

    if (! png.writeImageToStream (image, stream))
    {
        std::cerr << "Could not encode the PNG\n";
        return 1;
    }

    std::cout << "Wrote " << output.getFullPathName()
              << " (" << image.getWidth() << " x " << image.getHeight() << ")\n";

    return 0;
}
