#include "ui/LookAndFeel.h"

namespace kotoba::yamabiko::ui
{
using juce::Colour;
using juce::Rectangle;

namespace
{
const Colour kGlow{0xff49c5ff}, kFocus{0xffffb52e};

void glow(juce::Graphics& g, const juce::Path& shape, Colour c, float width = 5.0f)
{
    g.setColour(c.withAlpha(0.18f));
    g.strokePath(shape, juce::PathStrokeType(width));
    g.setColour(c.withAlpha(0.35f));
    g.strokePath(shape, juce::PathStrokeType(width * 0.5f));
}

void focusRing(juce::Graphics& g, const juce::Component& c, Rectangle<float> r)
{
    if (c.hasKeyboardFocus(false))
    {
        g.setColour(kFocus);
        g.drawRoundedRectangle(r.reduced(1.0f), 3.0f, 2.0f);
    }
}
} // namespace

juce::Font sans(float px, int style) { return juce::Font(juce::FontOptions(px * 1.12f, style)); }

juce::Font mono(float px)
{
    return juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), px * 1.12f, juce::Font::plain));
}

juce::ColourGradient gloss(Rectangle<float> r, juce::uint32 top, juce::uint32 upper, juce::uint32 lower, juce::uint32 bottom)
{
    juce::ColourGradient gr(Colour(top), 0.0f, r.getY(), Colour(bottom), 0.0f, r.getBottom(), false);
    gr.addColour(0.48, Colour(upper));
    gr.addColour(0.50, Colour(lower));
    return gr;
}

void drawField(juce::Graphics& g, Rectangle<float> r, const juce::String& text, juce::Justification just)
{
    g.setColour(juce::Colours::white);
    g.fillRoundedRectangle(r, 2.0f);
    g.setColour(Colour(0xff7f9db9));
    g.drawRoundedRectangle(r.reduced(0.5f), 2.0f, 1.0f);
    g.setColour(juce::Colours::black);
    g.setFont(sans(11.0f));
    g.drawFittedText(text, r.reduced(5.0f, 0.0f).toNearestInt(), just, 1, 0.7f);
}

YamabikoLookAndFeel::YamabikoLookAndFeel()
{
    setColour(juce::ComboBox::textColourId, juce::Colours::black);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colours::white);
    setColour(juce::PopupMenu::textColourId, juce::Colours::black);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colour(0xff316ac5));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour(juce::TooltipWindow::backgroundColourId, Colour(0xffffffe1));
    setColour(juce::TooltipWindow::textColourId, juce::Colours::black);
}

void YamabikoLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& b, const Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced(2.0f);
    const bool on = b.getToggleState();
    juce::Path shape;
    if (b.getComponentID() == "orb")
    {
        shape.addRoundedRectangle(r, r.getHeight() * 0.5f);
        glow(g, shape, on ? Colour(0xff49e5ff) : juce::Colours::black, 5.0f);
        juce::ColourGradient gr(Colour(on ? 0xffffffff : 0xffcfe6ff), r.getX() + r.getWidth() * 0.35f,
                                r.getY() + r.getHeight() * 0.25f, Colour(on ? 0xff055a7d : 0xff082a78), r.getRight(),
                                r.getBottom() + 8.0f, true);
        gr.addColour(0.35, Colour(on ? 0xff7ff0ff : 0xff3f86f0));
        gr.addColour(0.75, Colour(on ? 0xff0a93c4 : 0xff0b3fb0));
        g.setGradientFill(gr);
        g.fillPath(shape);
        g.setColour(Colour(0xffdbe8ff));
        g.strokePath(shape, juce::PathStrokeType(over || down ? 2.5f : 2.0f));
    }
    else
    {
        shape.addRoundedRectangle(r, 4.0f);
        if (over || on)
            glow(g, shape, kGlow);
        g.setGradientFill(on ? gloss(r, 0xffa9dcff, 0xff4aa3ee, 0xff1466c4, 0xff3fc0f5)
                             : gloss(r, 0xffffffff, down ? 0xffd5e2f2 : 0xffe9f1fa, 0xffc9d9ec, 0xffe3eefa));
        g.fillPath(shape);
        g.setColour(juce::Colours::white.withAlpha(0.6f));
        g.drawRoundedRectangle(r.reduced(1.0f), 3.0f, 1.0f);
        g.setColour(Colour(on ? 0xff06305c : 0xff3c5a7d));
        g.strokePath(shape, juce::PathStrokeType(1.0f));
    }
    focusRing(g, b, b.getLocalBounds().toFloat());
}

void YamabikoLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool orb = b.getComponentID() == "orb", on = b.getToggleState();
    const auto r = b.getLocalBounds();
    g.setFont(sans(11.0f, orb ? juce::Font::bold : juce::Font::plain));
    if (orb || on)
    {
        g.setColour(juce::Colours::black.withAlpha(0.7f));
        g.drawText(b.getButtonText(), r.translated(0, 1), juce::Justification::centred, false);
        g.setColour(juce::Colours::white);
    }
    else
        g.setColour(juce::Colours::black);
    g.drawFittedText(b.getButtonText(), r.reduced(3, 0), juce::Justification::centred, 1, 0.8f);
}

void YamabikoLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    const auto box = Rectangle<float>(1.0f, static_cast<float>(b.getHeight()) * 0.5f - 6.5f, 13.0f, 13.0f);
    g.setColour(b.getToggleState() ? Colour(0xff1573d1) : juce::Colours::white);
    g.fillRoundedRectangle(box, 2.0f);
    g.setColour(over ? kGlow : Colour(0xff44607f));
    g.drawRoundedRectangle(box, 2.0f, 1.0f);
    if (b.getToggleState())
    {
        juce::Path tick;
        tick.startNewSubPath(box.getX() + 3.0f, box.getCentreY());
        tick.lineTo(box.getX() + 5.5f, box.getBottom() - 3.5f);
        tick.lineTo(box.getRight() - 3.0f, box.getY() + 3.5f);
        g.setColour(juce::Colours::white);
        g.strokePath(tick, juce::PathStrokeType(2.0f));
    }
    g.setColour(juce::Colours::black);
    g.setFont(sans(11.0f));
    g.drawFittedText(b.getButtonText(), b.getLocalBounds().withTrimmedLeft(18), juce::Justification::centredLeft, 1, 0.75f);
    focusRing(g, b, b.getLocalBounds().toFloat());
}

void YamabikoLookAndFeel::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c)
{
    const auto r = Rectangle<float>(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
    g.setGradientFill(gloss(r, 0xffffffff, 0xffeef5fd, 0xffd5e6f8, 0xffe8f2fd));
    g.fillRoundedRectangle(r, 3.0f);
    g.setColour(Colour(0xff7a96b5));
    g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 1.0f);
    juce::Path arrow;
    const float cx = static_cast<float>(w) - 9.0f, cy = static_cast<float>(h) * 0.5f;
    arrow.addTriangle(cx - 3.5f, cy - 1.5f, cx + 3.5f, cy - 1.5f, cx, cy + 3.0f);
    g.setColour(Colour(0xff1a2c44));
    g.fillPath(arrow);
    focusRing(g, c, r);
}

void YamabikoLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(1, 1, box.getWidth() - 16, box.getHeight() - 2);
    label.setFont(sans(11.0f));
    label.setBorderSize({0, 3, 0, 0});
    label.setMinimumHorizontalScale(0.7f);
}

void YamabikoLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                           juce::Slider::SliderStyle style, juce::Slider& s)
{
    const bool vertical = style == juce::Slider::LinearVertical;
    const auto area = Rectangle<int>(x, y, w, h).toFloat();
    const auto track = vertical ? Rectangle<float>(area.getCentreX() - 2.0f, area.getY() - 4.0f, 4.0f, area.getHeight() + 8.0f)
                                : Rectangle<float>(area.getX() - 4.0f, area.getCentreY() - 2.0f, area.getWidth() + 8.0f, 4.0f);
    g.setColour(Colour(0xffdcebfb));
    g.fillRoundedRectangle(track, 2.0f);
    g.setColour(Colour(0xff6f8bab));
    g.drawRoundedRectangle(track, 2.0f, 1.0f);

    const auto thumb = vertical ? Rectangle<float>(area.getCentreX() - 12.0f, pos - 6.5f, 24.0f, 13.0f)
                                : Rectangle<float>(pos - 6.5f, area.getCentreY() - 9.5f, 13.0f, 19.0f);
    const float tip = vertical ? 0.0f : 7.0f;
    juce::Path shape;
    if (vertical) // pointed to the right, like the XP / Vista mixer thumb
        shape.addRoundedRectangle(thumb.getX(), thumb.getY(), thumb.getWidth(), thumb.getHeight(), 6.0f, 6.0f, false, true,
                                  false, true);
    else
        shape.addRoundedRectangle(thumb.getX(), thumb.getY(), thumb.getWidth(), thumb.getHeight(), tip, tip, false, false,
                                  true, true);
    glow(g, shape, kGlow, s.isMouseOverOrDragging() ? 8.0f : 4.0f);
    g.setGradientFill(gloss(thumb, 0xffffffff, 0xffdbe9f8, 0xffa9c6e6, 0xffd6ecff));
    g.fillPath(shape);
    g.setColour(Colour(0xff44607f));
    g.strokePath(shape, juce::PathStrokeType(1.0f));
    focusRing(g, s, s.getLocalBounds().toFloat());
}
} // namespace kotoba::yamabiko::ui
