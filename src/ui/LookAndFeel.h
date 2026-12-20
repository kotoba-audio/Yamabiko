#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace kotoba::yamabiko::ui
{
/** Text with the system sans-serif (no font is embedded), sized in CSS-like pixels. */
juce::Font sans(float px, int style = juce::Font::plain);
juce::Font mono(float px);
/** Vertical gradient with the hard "glass" break in the middle (48 % / 50 %). */
juce::ColourGradient gloss(juce::Rectangle<float> r, juce::uint32 top, juce::uint32 upper, juce::uint32 lower,
                           juce::uint32 bottom);
/** White sunken box holding a value. */
void drawField(juce::Graphics&, juce::Rectangle<float>, const juce::String& text, juce::Justification);

/** The mock-up's controls: glossy buttons, the Freeze orb (component ID "orb"), checkboxes, combo boxes,
    horizontal and vertical sliders with their thumbs. */
class YamabikoLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    YamabikoLookAndFeel();

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return sans(11.0f); }
    juce::Font getPopupMenuFont() override { return sans(12.0f); }
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    int getSliderThumbRadius(juce::Slider&) override { return 7; }
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;
};
} // namespace kotoba::yamabiko::ui
