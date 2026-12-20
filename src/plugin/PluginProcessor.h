#pragma once

#include "dsp/Engine.h"
#include "plugin/Parameters.h"

#include <atomic>

namespace kotoba::yamabiko
{
/** Yamabiko: reverb. Stereo in, stereo out. */
class YamabikoProcessor final : public juce::AudioProcessor
{
public:
    YamabikoProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Yamabiko"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return apvts; }

    // --- for the editor (message thread) ---
    void emptyNow();                ///< also releases Freeze
    void restartAfterClip();        ///< output gain back to 0 dB, audio on again
    void selectPreset(int index);
    int getPresetIndex() const;

    bool isClipped() const noexcept { return clipped.load(); }
    int getPurgeCount() const noexcept { return purges.load(); }
    float takePeak() noexcept { return peak.exchange(0.0f); }

private:
    float param(const char* paramId) const noexcept { return apvts.getRawParameterValue(paramId)->load(); }
    void setParam(const char* paramId, float value);
    dsp::Params readParams(double bpm) const noexcept;

    juce::AudioProcessorValueTreeState apvts;
    dsp::Engine engine;
    std::atomic<bool> clipped{false}, restartRequest{false}, emptyRequest{false};
    std::atomic<int> purges{0};
    std::atomic<float> peak{0.0f};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(YamabikoProcessor)
};
} // namespace kotoba::yamabiko
