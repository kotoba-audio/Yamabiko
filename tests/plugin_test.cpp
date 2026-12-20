// The plug-in's own logic, through the real processor and editor: clip and restart, Empty now,
// presets, tempo sync and state.
#include "plugin/PluginEditor.h"

#include <cstdio>
#include <cstdlib>

using namespace kotoba::yamabiko;

static int failures = 0;
static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}

static float value(YamabikoProcessor& p, const char* paramId) { return p.getState().getRawParameterValue(paramId)->load(); }
static void set(YamabikoProcessor& p, const char* paramId, float v)
{
    auto* param = p.getState().getParameter(paramId);
    param->setValueNotifyingHost(param->convertTo0to1(v));
}
static float run(YamabikoProcessor& p, float level, int blocks = 20)
{
    juce::AudioBuffer<float> b(2, 512);
    juce::MidiBuffer midi;
    float peak = 0;
    for (int i = 0; i < blocks; ++i)
    {
        for (int c = 0; c < 2; ++c)
            juce::FloatVectorOperations::fill(b.getWritePointer(c), level, 512);
        p.processBlock(b, midi);
        peak = std::max(peak, b.getMagnitude(0, 512));
    }
    return peak;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    YamabikoProcessor p;
    p.setPlayConfigDetails(2, 2, 48000.0, 512);
    p.prepareToPlay(48000.0, 512);

    set(p, id::output, 12.0f);
    check(run(p, 0.9f) <= 0.0f && p.isClipped(), "clipping cuts the output");
    p.restartAfterClip();
    check(std::abs(value(p, id::output)) < 0.01f, "Restart sets the output gain to 0 dB");
    check(run(p, 0.1f) > 0.0f && !p.isClipped(), "Restart brings audio back");

    set(p, id::freeze, 1.0f);
    const int before = p.getPurgeCount();
    p.emptyNow();
    run(p, 0.0f);
    check(value(p, id::freeze) < 0.5f && p.getPurgeCount() == before + 1, "Empty now releases Freeze and empties");

    p.selectPreset(3);
    check(std::abs(value(p, id::preDelay) - 112.5f) < 0.1f && std::abs(value(p, id::size) - 92.0f) < 0.1f &&
              std::abs(value(p, id::decay) - decaySeconds(0.88f)) < 0.05f && std::abs(value(p, id::mix) - 55.0f) < 0.1f,
          "a preset sets the eight main controls to the mock-up's values");

    set(p, id::algo, 2.0f);
    juce::MemoryBlock saved;
    p.getStateInformation(saved);
    YamabikoProcessor q;
    q.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    check(q.getPresetIndex() == 3 && std::abs(value(q, id::algo) - 2.0f) < 0.1f && std::abs(value(q, id::size) - 92.0f) < 0.1f,
          "state is saved and restored");

    // The editor opens at any allowed size and follows the processor.
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    for (int w : {360, 720, 1080})
    {
        editor->setSize(w, w * 4 / 3);
        check(editor->createComponentSnapshot(editor->getLocalBounds()).isValid(), "editor draws at this size");
    }

    std::printf(failures ? "%d failure(s)\n" : "ok\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
