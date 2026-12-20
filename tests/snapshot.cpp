// Renders the editor offscreen to a PNG.
// usage: YamabikoSnapshot out.png [scale] [default | mockup | bsod]
//   mockup: the state drawn by maquette/Main.dc.html (split on, so the red attack bars show)
#include "plugin/PluginEditor.h"

#include <cstdio>

int main(int argc, char** argv)
{
    using namespace kotoba::yamabiko;
    if (argc < 2)
    {
        std::printf("usage: YamabikoSnapshot out.png [scale] [default|mockup|bsod]\n");
        return 1;
    }
    juce::ScopedJuceInitialiser_GUI gui;
    YamabikoProcessor processor;
    const float scale = argc > 2 ? static_cast<float>(std::atof(argv[2])) : 1.0f;
    const juce::String what = argc > 3 ? argv[3] : "default";

    if (what == "mockup")
        processor.getState().getParameter(id::split)->setValueNotifyingHost(1.0f);
    processor.setPlayConfigDetails(2, 2, 48000.0, 512);
    processor.prepareToPlay(48000.0, 512);
    if (what == "bsod")
    {
        juce::AudioBuffer<float> loud(2, 512);
        for (int c = 0; c < 2; ++c)
            juce::FloatVectorOperations::fill(loud.getWritePointer(c), 2.0f, 512);
        juce::MidiBuffer midi;
        processor.processBlock(loud, midi);
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    editor->setSize(juce::roundToInt(YamabikoEditor::kW * scale), juce::roundToInt(YamabikoEditor::kH * scale));
    const auto image = editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.0f);
    juce::File out(juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]));
    out.deleteFile();
    juce::FileOutputStream stream(out);
    return stream.openedOk() && juce::PNGImageFormat().writeImageToStream(image, stream) ? 0 : 1;
}
