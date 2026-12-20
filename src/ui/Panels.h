#pragma once

#include "ui/LookAndFeel.h"

#include <functional>

namespace kotoba::yamabiko::ui
{
/** The black display: a drawing of the tail (red = attack, green = body) computed from the settings,
    with the decay curves of the three bands. It is an illustration, not an analyser. */
class TailGraph final : public juce::Component
{
public:
    struct State
    {
        float preDelay = 0, size = 0, decay = 0, diffusion = 0, low = 0, mid = 0, high = 0, split = 0, crush = 0;
        bool splitOn = false, freeze = false, crushOn = false, throwOn = false, purged = false; ///< sliders 0..100
        juce::String rt, status;
    };
    void update(const State&);
    void paint(juce::Graphics&) override;

private:
    State s;
};

/** The three round dials: Size, Decay, Mix. */
class Gauges final : public juce::Component
{
public:
    void update(float size, float decay, float mix, const juce::String& sizeText, const juce::String& decayText,
                const juce::String& mixText);
    void paint(juce::Graphics&) override;

private:
    float values[3] = {};
    juce::String texts[3];
};

/** Shown when the output went above 0 dBFS. */
class BlueScreen final : public juce::Component
{
public:
    BlueScreen();
    void paint(juce::Graphics&) override;
    std::function<void()> onRestart;

private:
    juce::TextButton restart{"Restart at 0 dB"};
};

/** Desktop, glass window, frames, captions and taskbar: everything that never moves. */
juce::Image makeBackdrop(int width, int height, float scale, const juce::Image& logo);
} // namespace kotoba::yamabiko::ui
