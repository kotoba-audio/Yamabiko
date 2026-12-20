#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/LookAndFeel.h"
#include "ui/Panels.h"

namespace kotoba::yamabiko
{
/** The editor: everything is laid out on the 720 x 960 canvas of the mock-up and scaled with one
    transform, so the window resizes from 50 % to 150 % at a fixed aspect ratio. */
class YamabikoEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int kW = 720, kH = 960;

    explicit YamabikoEditor(YamabikoProcessor&);
    ~YamabikoEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

    /** Reads the processor again now (the timer does it 30 times a second). */
    void refresh();

private:
    void timerCallback() override { refresh(); }

    struct Canvas final : juce::Component
    {
        explicit Canvas(YamabikoEditor& e) : editor(e) {}
        void paint(juce::Graphics& g) override { editor.paintCanvas(g); }
        YamabikoEditor& editor;
    };

    void paintCanvas(juce::Graphics&);
    void addSlider(const char* paramId, juce::Rectangle<int> bounds, bool vertical = false);
    void addToggle(const char* paramId, const juce::String& text, juce::Rectangle<int> bounds);
    void addCombo(const char* paramId, juce::Rectangle<int> bounds);
    juce::String textOf(const char* paramId) const;
    bool isOn(const char* paramId) const;

    YamabikoProcessor& processor;
    ui::YamabikoLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltips{this, 600};
    Canvas canvas{*this};
    juce::Image backdrop;

    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Button> buttons;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<juce::SliderParameterAttachment> sliderAttachments;
    juce::OwnedArray<juce::ButtonParameterAttachment> buttonAttachments;
    juce::OwnedArray<juce::ComboBoxParameterAttachment> comboAttachments;

    juce::ComboBox preset;
    juce::TextButton algos[4], freeze{"FREEZE"}, emptyButton{"Empty now"};
    ui::TailGraph graph;
    ui::Gauges gauges;
    ui::BlueScreen blueScreen;

    int lastPurges = 0;
    juce::uint32 purgedUntil = 0;
    float meterDb = -100.0f;
    juce::String status{"Ready"}, shownState;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(YamabikoEditor)
};
} // namespace kotoba::yamabiko
