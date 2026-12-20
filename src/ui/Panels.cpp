#include "ui/Panels.h"

namespace kotoba::yamabiko::ui
{
using juce::Colour;
using juce::Justification;
using juce::Rectangle;

namespace
{
/** Text with a soft halo or a drop shadow. */
void shadowText(juce::Graphics& g, const juce::String& t, Rectangle<float> r, Justification j, Colour text, Colour shadow,
                float dx = 1.0f, float dy = 1.0f)
{
    g.setColour(shadow);
    g.drawText(t, r.translated(dx, dy), j, false);
    g.setColour(text);
    g.drawText(t, r, j, false);
}

juce::Path curve(std::initializer_list<float> p) // M x y, C x1 y1 x2 y2 x y, then S x2 y2 x y
{
    const auto* v = p.begin();
    juce::Path path;
    path.startNewSubPath(v[0], v[1]);
    path.cubicTo(v[2], v[3], v[4], v[5], v[6], v[7]);
    path.cubicTo(2 * v[6] - v[4], 2 * v[7] - v[5], v[8], v[9], v[10], v[11]);
    return path;
}

void fieldset(juce::Graphics& g, Rectangle<float> r, const juce::String& legend)
{
    const auto box = r.withTrimmedTop(8.0f);
    juce::ColourGradient gr(Colour(0xffffffff), 0.0f, box.getY(), Colour(0xffd9e9fb), 0.0f, box.getBottom(), false);
    gr.addColour(0.45, Colour(0xffeef6ff));
    g.setColour(Colour(0x260b2a55));
    g.fillRoundedRectangle(box.expanded(1.0f).translated(0.0f, 2.0f), 7.0f);
    g.setGradientFill(gr);
    g.fillRoundedRectangle(box, 6.0f);
    g.setColour(Colour(0xff9fc3e8));
    g.drawRoundedRectangle(box, 6.0f, 1.0f);

    g.setFont(sans(11.0f, juce::Font::bold));
    const float w = juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), legend) + 20.0f;
    const Rectangle<float> pill(r.getX() + 8.0f, r.getY(), w, 17.0f);
    g.setGradientFill(gloss(pill, 0xff8cc8f5, 0xff3d93dd, 0xff1565bd, 0xff2b9be0));
    g.fillRoundedRectangle(pill, 8.5f);
    g.setColour(Colour(0xff0d4a86));
    g.drawRoundedRectangle(pill, 8.5f, 1.0f);
    shadowText(g, legend, pill, Justification::centred, juce::Colours::white, Colour(0xbb000022), 0.0f, 1.0f);
}

void label(juce::Graphics& g, const juce::String& t, float x, float y, float w, float h = 22.0f)
{
    g.setColour(juce::Colours::black);
    g.setFont(sans(11.0f));
    g.drawText(t, Rectangle<float>(x, y, w, h), Justification::centredLeft, false);
}

void orb(juce::Graphics& g, Rectangle<float> r)
{
    g.setColour(Colour(0x6649c5ff));
    g.fillEllipse(r.expanded(4.0f));
    juce::ColourGradient gr(Colour(0xffcfe6ff), r.getX() + r.getWidth() * 0.35f, r.getY() + r.getHeight() * 0.25f,
                            Colour(0xff082a78), r.getRight(), r.getBottom(), true);
    gr.addColour(0.35, Colour(0xff3f86f0));
    gr.addColour(0.75, Colour(0xff0b3fb0));
    g.setGradientFill(gr);
    g.fillEllipse(r);
    g.setColour(Colour(0xffdbe8ff));
    g.drawEllipse(r.reduced(1.0f), 2.0f);
}

void desktop(juce::Graphics& g, int w, int h, float scale)
{
    juce::ColourGradient bg(Colour(0xff041630), 0.0f, 0.0f, Colour(0xff0a2a44), static_cast<float>(w), static_cast<float>(h), false);
    bg.addColour(0.5, Colour(0xff0c6a86));
    g.setGradientFill(bg);
    g.fillRect(0, 0, w, h);

    // The glowing ribbons, drawn apart and blurred.
    juce::Image ribbons(juce::Image::ARGB, static_cast<int>(static_cast<float>(w) * scale), static_cast<int>(static_cast<float>(h) * scale), true);
    {
        juce::Graphics r(ribbons);
        r.addTransform(juce::AffineTransform::scale(scale));
        auto draw = [&r](const juce::Path& p, Colour c, float width) {
            r.setColour(c);
            r.strokePath(p, juce::PathStrokeType(width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        draw(curve({-40, 620, 200, 380, 380, 700, 760, 300, 760, 300, 760, 300}), Colour(0xa67dffb0), 46.0f);
        draw(curve({-40, 760, 260, 520, 460, 820, 760, 520, 760, 520, 760, 520}), Colour(0xb338d6ff), 30.0f);
        draw(curve({-40, 260, 220, 60, 420, 360, 760, 20, 760, 20, 760, 20}), Colour(0x8cb6ff5a), 22.0f);
    }
    ribbons.getPixelData()->applyGaussianBlurEffect(14.0f * scale);
    g.drawImage(ribbons, Rectangle<float>(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h)));

    g.setColour(juce::Colours::white.withAlpha(0.45f));
    for (const auto& p : {curve({-40, 632, 200, 392, 380, 712, 760, 312, 760, 312, 760, 312}),
                          curve({-40, 748, 260, 508, 460, 808, 760, 508, 760, 508, 760, 508}),
                          curve({-40, 272, 220, 72, 420, 372, 760, 32, 760, 32, 760, 32}),
                          curve({-40, 284, 220, 100, 420, 400, 760, 44, 760, 44, 760, 44})})
        g.strokePath(p, juce::PathStrokeType(1.0f));
}
} // namespace

juce::Image makeBackdrop(int width, int height, float scale, const juce::Image& logo)
{
    juce::Image image(juce::Image::ARGB, static_cast<int>(static_cast<float>(width) * scale),
                      static_cast<int>(static_cast<float>(height) * scale), true);
    juce::Graphics g(image);
    g.addTransform(juce::AffineTransform::scale(scale));
    desktop(g, width, height, scale);

    // Glass window.
    const Rectangle<float> window(8.0f, 4.0f, 704.0f, 908.0f);
    juce::Path frame;
    frame.addRoundedRectangle(window, 10.0f);
    juce::DropShadow(Colour(0xbb000000), 24, {0, 10}).drawForPath(g, frame);
    g.setColour(Colour(0xff5d86a8));
    g.fillPath(frame);
    g.setGradientFill(juce::ColourGradient(Colour(0xb0cfe4fb), 0.0f, window.getY(), Colour(0x66a9c6e8), 0.0f, window.getBottom(), false));
    g.fillPath(frame);
    juce::ColourGradient sheen(Colour(0x00ffffff), window.getX(), window.getY(), Colour(0x00ffffff), window.getRight(),
                               window.getY() + 200.0f, false);
    sheen.addColour(0.14, Colour(0x55ffffff));
    sheen.addColour(0.22, Colour(0x00ffffff));
    sheen.addColour(0.30, Colour(0x33ffffff));
    sheen.addColour(0.40, Colour(0x00ffffff));
    g.setGradientFill(sheen);
    g.fillPath(frame);
    g.setColour(Colour(0xff0b1a2e));
    g.strokePath(frame, juce::PathStrokeType(1.0f));
    g.setColour(juce::Colours::white.withAlpha(0.65f));
    g.drawRoundedRectangle(window.reduced(1.0f), 9.0f, 1.0f);

    // Title bar caps (decorative: the host owns the window).
    for (int i = 0; i < 3; ++i)
    {
        const Rectangle<float> cap(602.0f + static_cast<float>(i) * 30.0f, 5.0f, i == 2 ? 46.0f : 28.0f, 18.0f);
        juce::Path p;
        p.addRoundedRectangle(cap.getX(), cap.getY(), cap.getWidth(), cap.getHeight(), 4.0f, 4.0f, false, false, true, true);
        g.setGradientFill(i == 2 ? gloss(cap, 0xffeaa99a, 0xffd0705a, 0xffc4432b, 0xff97220f)
                                 : gloss(cap, 0xffdce9f7, 0xff9ab5d6, 0xff7f9fc4, 0xff5b7ea8));
        g.fillPath(p);
        g.setColour(Colour(0xff0b1a2e));
        g.strokePath(p, juce::PathStrokeType(1.0f));
        g.setColour(juce::Colours::white);
        g.setFont(sans(11.0f, juce::Font::bold));
        g.drawText(i == 0 ? "_" : i == 1 ? juce::String::fromUTF8("\xe2\x96\xa1") : juce::String::fromUTF8("\xc3\x97"), cap,
                   Justification::centred, false);
    }

    const Rectangle<float> content(17.0f, 37.0f, 686.0f, 866.0f);
    g.setColour(Colour(0xffeef3fb));
    g.fillRoundedRectangle(content, 2.0f);
    g.setColour(Colour(0xff4a6b92));
    g.drawRoundedRectangle(content.reduced(0.5f), 2.0f, 1.0f);

    // Explorer toolbar (decorative).
    const Rectangle<float> bar(18.0f, 38.0f, 684.0f, 28.0f);
    g.setGradientFill(gloss(bar, 0xff4f8fae, 0xff1d6a86, 0xff0b4660, 0xff17758c));
    g.fillRect(bar);
    g.setColour(Colour(0xff6fd6e8));
    g.fillRect(bar.getX(), bar.getBottom(), bar.getWidth(), 1.0f);
    g.setColour(juce::Colours::white);
    g.setFont(sans(11.0f, juce::Font::bold));
    g.drawText(juce::String::fromUTF8("Organize \xe2\x96\xbe"), Rectangle<float>(28.0f, 38.0f, 90.0f, 28.0f), Justification::centredLeft, false);
    g.setFont(sans(11.0f));
    g.drawText(juce::String::fromUTF8("Views \xe2\x96\xbe"), Rectangle<float>(122.0f, 38.0f, 60.0f, 28.0f), Justification::centredLeft, false);
    g.drawText("Burn", Rectangle<float>(188.0f, 38.0f, 40.0f, 28.0f), Justification::centredLeft, false);
    g.drawText("Share", Rectangle<float>(236.0f, 38.0f, 44.0f, 28.0f), Justification::centredLeft, false);
    g.setColour(juce::Colours::white);
    g.fillRoundedRectangle(600.0f, 42.0f, 92.0f, 20.0f, 3.0f);
    g.setColour(Colour(0xff5a6b7d));
    g.setFont(sans(11.0f, juce::Font::italic));
    g.drawText("Search", Rectangle<float>(608.0f, 42.0f, 80.0f, 20.0f), Justification::centredLeft, false);

    label(g, "Preset", 28.0f, 79.0f, 40.0f);

    fieldset(g, {24.0f, 317.0f, 672.0f, 188.0f}, "Volume Control");
    g.setColour(juce::Colours::black);
    g.setFont(sans(11.0f, juce::Font::bold));
    const char* names[] = {"Pre-delay", "Size", "Decay", "Diffusion", "Width", "Low cut", "High cut", "Mix"};
    for (int i = 0; i < 8; ++i)
        g.drawText(names[i], Rectangle<float>(33.0f + static_cast<float>(i) * 81.75f, 337.0f, 81.75f, 16.0f), Justification::centred, false);

    fieldset(g, {24.0f, 511.0f, 333.0f, 98.0f}, "Decay by frequency");
    fieldset(g, {363.0f, 511.0f, 333.0f, 98.0f}, "Dynamics and timing");
    fieldset(g, {24.0f, 615.0f, 333.0f, 86.0f}, juce::String::fromUTF8("Recycle Bin \xe2\x80\x94 Chord Purge"));
    fieldset(g, {363.0f, 615.0f, 333.0f, 86.0f}, juce::String::fromUTF8("Task Scheduler \xe2\x80\x94 Phrase Throw"));
    fieldset(g, {24.0f, 707.0f, 333.0f, 86.0f}, juce::String::fromUTF8("Disk Management \xe2\x80\x94 Attack / Body"));
    fieldset(g, {363.0f, 707.0f, 333.0f, 86.0f}, juce::String::fromUTF8("Regional Settings \xe2\x80\x94 Tuned Tail"));
    fieldset(g, {24.0f, 799.0f, 672.0f, 58.0f}, juce::String::fromUTF8("NTFS Compression \xe2\x80\x94 Bounce Decay"));

    label(g, "Low", 33.0f, 531.0f, 34.0f);
    label(g, "Mid", 33.0f, 553.0f, 34.0f);
    label(g, "High", 33.0f, 575.0f, 34.0f);
    label(g, "Ducking", 372.0f, 533.0f, 50.0f);
    label(g, "Sensitivity", 33.0f, 665.0f, 60.0f);
    label(g, "Run on", 372.0f, 665.0f, 42.0f);
    label(g, "Gap", 511.0f, 665.0f, 26.0f);
    label(g, "C: Attack", 85.0f, 731.0f, 52.0f);
    label(g, "D: Body", 213.0f, 731.0f, 46.0f);
    label(g, "C:", 33.0f, 757.0f, 16.0f);
    label(g, "D:", 282.0f, 757.0f, 16.0f);
    label(g, "Amount", 372.0f, 757.0f, 44.0f);

    // Taskbar.
    const Rectangle<float> task(0.0f, 916.0f, 720.0f, 44.0f);
    g.setGradientFill(gloss(task, 0xff5b6674, 0xff2a313c, 0xff05070a, 0xff141a24));
    g.fillRect(task);
    g.setColour(juce::Colours::white.withAlpha(0.45f));
    g.fillRect(0.0f, 916.0f, 720.0f, 1.0f);
    orb(g, {8.0f, 918.0f, 40.0f, 40.0f});
    g.drawImageWithin(logo, 15, 928, 26, 20, juce::RectanglePlacement::centred);
    const Rectangle<float> tab(58.0f, 923.0f, 90.0f, 30.0f);
    g.setGradientFill(juce::ColourGradient(Colour(0x40ffffff), 0.0f, tab.getY(), Colour(0x10ffffff), 0.0f, tab.getBottom(), false));
    g.fillRoundedRectangle(tab, 3.0f);
    g.setColour(juce::Colours::white.withAlpha(0.33f));
    g.drawRoundedRectangle(tab, 3.0f, 1.0f);
    g.setColour(juce::Colours::white);
    g.setFont(sans(11.0f));
    g.drawText("Yamabiko", tab, Justification::centred, false);
    g.drawText("Output", Rectangle<float>(408.0f, 928.0f, 46.0f, 20.0f), Justification::centredRight, false);

    // Title text: black logo (the file is white) and name, with the Vista halo.
    g.saveState();
    g.setColour(juce::Colours::black);
    g.drawImage(logo, 18, 13, 33, 13, 0, 0, logo.getWidth(), logo.getHeight(), true);
    g.restoreState();
    return image;
}

void TailGraph::update(const State& n)
{
    s = n;
    repaint();
}

void TailGraph::paint(juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    juce::Path frame;
    frame.addRoundedRectangle(r.reduced(0.5f), 8.0f);
    g.saveState();
    g.reduceClipRegion(frame);
    juce::ColourGradient bg(Colour(0xff0b5d7a), r.getCentreX(), r.getBottom() + 10.0f, juce::Colours::black, r.getCentreX(),
                            r.getY() - 20.0f, true);
    bg.addColour(0.6, Colour(0xff02101f));
    g.setGradientFill(bg);
    g.fillRect(r);

    g.saveState();
    g.addTransform(juce::AffineTransform::scale(r.getWidth() / 680.0f, r.getHeight() / 172.0f));
    auto ribbon = [&g](const juce::Path& p, Colour c, float w) {
        g.setColour(c);
        g.strokePath(p, juce::PathStrokeType(w));
    };
    ribbon(curve({-20, 130, 140, 40, 300, 180, 460, 70, 640, 60, 700, 40}), Colour(0x312bffb0), 18.0f);
    ribbon(curve({-20, 150, 160, 80, 280, 190, 470, 100, 620, 110, 700, 70}), Colour(0x5435b8ff), 8.0f);
    ribbon(curve({-20, 140, 150, 60, 290, 185, 465, 85, 630, 85, 700, 55}), Colour(0x8cffffff), 1.0f);
    g.setColour(Colour(0x801c6f8f));
    for (int y = 43; y < 172; y += 43)
        g.fillRect(0.0f, static_cast<float>(y), 680.0f, 1.0f);
    for (int x = 68; x < 680; x += 68)
        g.fillRect(static_cast<float>(x), 0.0f, 1.0f, 172.0f);

    // Same formulas as the mock-up.
    for (int i = 0; i < 68; ++i)
    {
        const auto fi = static_cast<float>(i);
        const bool attack = s.splitOn && i < juce::roundToInt((100.0f - s.split) / 6.0f) + 3;
        const float fall = s.freeze ? 0.7f : std::exp(-(fi / 67.0f) * (5.5f - s.decay * 0.05f));
        float h = (30.0f + s.size) * fall * (0.65f + 0.35f * std::abs(std::sin(fi * (1.3f + s.diffusion / 200.0f) + s.size)));
        if (s.crushOn)
        {
            const float step = 2.0f + s.crush / 5.0f;
            h = std::floor(h / step) * step;
        }
        if (i < juce::roundToInt(s.preDelay / 8.0f) || (s.throwOn && i < 34) || s.purged)
            h = 0.0f;
        h = std::round(std::min(160.0f, h));
        g.setColour(Colour(s.freeze ? 0xffa0f0ff : attack ? 0xffff4040 : 0xff00d850));
        g.fillRect(fi * 10.0f + 1.0f, 172.0f - h, 7.0f, h);
    }
    const std::pair<float, juce::uint32> bands[] = {{s.low, 0xffff5050}, {s.mid, 0xffffff40}, {s.high, 0xff40d8ff}};
    for (const auto& [amount, colour] : bands)
    {
        juce::Path p;
        for (int i = 0; i < 35; ++i)
        {
            const float level = s.purged ? 0.0f
                                         : 130.0f * (s.freeze ? 1.0f : std::exp(-(static_cast<float>(i) / 34.0f) * (7.0f - s.decay * 0.04f - amount * 0.035f)));
            const juce::Point<float> pt(static_cast<float>(i) * 20.0f, std::round(170.0f - level));
            if (i == 0)
                p.startNewSubPath(pt);
            else
                p.lineTo(pt);
        }
        g.setColour(Colour(colour));
        g.strokePath(p, juce::PathStrokeType(1.5f));
    }
    g.restoreState();

    g.setFont(mono(11.0f));
    shadowText(g, "RT60 " + s.rt, {r.getRight() - 208.0f, 4.0f, 200.0f, 16.0f}, Justification::centredRight, Colour(0xff00ff66), juce::Colours::black);
    shadowText(g, s.status, {r.getRight() - 248.0f, 20.0f, 240.0f, 16.0f}, Justification::centredRight, Colour(0xff00ff66), juce::Colours::black);

    g.setFont(sans(27.0f, juce::Font::bold | juce::Font::italic));
    const Rectangle<float> name(12.0f, 8.0f, 260.0f, 34.0f);
    g.setColour(Colour(0x3039d5ff));
    for (const auto& [dx, dy] : {std::pair<float, float>{-2, 0}, {2, 0}, {0, -2}, {0, 2}})
        g.drawText("YAMABIKO", name.translated(dx, dy), Justification::centredLeft, false);
    shadowText(g, "YAMABIKO", name, Justification::centredLeft, juce::Colours::white, Colour(0xaa000000), 2.0f, 2.0f);
    g.setFont(sans(9.0f).withExtraKerningFactor(0.35f));
    shadowText(g, "KOTOBA AUDIO", {13.0f, 40.0f, 260.0f, 14.0f}, Justification::centredLeft, juce::Colours::white, Colour(0xaa000000));

    g.setGradientFill(juce::ColourGradient(Colour(0x2effffff), 0.0f, 0.0f, Colour(0x08ffffff), 0.0f, r.getHeight() * 0.44f, false));
    g.fillRect(r.withHeight(r.getHeight() * 0.44f));
    g.restoreState();
    g.setColour(juce::Colours::white.withAlpha(0.27f));
    g.drawRoundedRectangle(r.reduced(1.5f), 7.0f, 1.0f);
    g.setColour(juce::Colours::black);
    g.strokePath(frame, juce::PathStrokeType(1.0f));
}

void Gauges::update(float size, float decay, float mix, const juce::String& a, const juce::String& b, const juce::String& c)
{
    values[0] = size, values[1] = decay, values[2] = mix;
    texts[0] = a, texts[1] = b, texts[2] = c;
    repaint();
}

void Gauges::paint(juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(Colour(0xee0b1a2e), 0.0f, 0.0f, Colour(0xee000000), r.getWidth(), 0.0f, false));
    g.fillRoundedRectangle(r.reduced(0.5f), 8.0f);
    g.setColour(juce::Colours::white.withAlpha(0.4f));
    g.drawRoundedRectangle(r.reduced(0.5f), 8.0f, 1.0f);
    const char* names[] = {"Size ", "Decay ", "Mix "};
    for (int i = 0; i < 3; ++i)
    {
        const float top = 4.0f + static_cast<float>(i) * (r.getHeight() - 8.0f) / 3.0f;
        const float cx = r.getCentreX(), cy = top + 25.0f, k = 50.0f / 90.0f;
        auto disc = [&](float radius, Colour c) {
            g.setColour(c);
            g.fillEllipse(cx - radius * k, cy - radius * k, 2 * radius * k, 2 * radius * k);
        };
        disc(43.0f, Colour(0xffc9ccd1));
        disc(37.0f, Colour(0xfffbfbf7));
        g.setColour(Colour(0xff333344));
        for (int t = 0; t <= 10; ++t)
        {
            const float a = juce::degreesToRadians(-135.0f + 27.0f * static_cast<float>(t));
            const juce::Point<float> c(cx, cy);
            g.drawLine({c.getPointOnCircumference(28.0f * k, a), c.getPointOnCircumference(34.0f * k, a)}, 1.0f);
        }
        const float angle = juce::degreesToRadians(values[i] * 2.7f - 135.0f);
        const juce::Point<float> centre(cx, cy);
        g.setColour(Colour(0xffc4281a));
        g.drawLine({centre, centre.getPointOnCircumference(29.0f * k, angle)}, 2.4f);
        disc(6.0f, Colour(0xff222222));
        g.setColour(juce::Colours::white.withAlpha(0.45f));
        g.fillEllipse(cx - 30.0f * k, cy - 38.0f * k, 60.0f * k, 34.0f * k);
        g.setColour(juce::Colours::white);
        g.setFont(sans(11.0f));
        g.drawFittedText(names[i] + texts[i], juce::Rectangle<float>(2.0f, top + 49.0f, r.getWidth() - 4.0f, 14.0f).toNearestInt(),
                         Justification::centred, 1, 0.8f);
    }
}

BlueScreen::BlueScreen()
{
    setTitle("Output clipped");
    setDescription("The output went above 0 dBFS and was cut.");
    addAndMakeVisible(restart);
    restart.onClick = [this] {
        if (onRestart)
            onRestart();
    };
    restart.setBounds(52, 500, 180, 48);
}

void BlueScreen::paint(juce::Graphics& g)
{
    g.fillAll(Colour(0xff0000a8));
    g.setColour(juce::Colours::white);
    g.setFont(mono(14.0f));
    const char* paragraphs[] = {
        "*** STOP: 0x000000DB (OUTPUT_CLIPPED_IN_PAGED_AREA)",
        "Yamabiko detected a signal above 0 dBFS and has cut the reverb tail to protect your ears and your speakers.",
        "If this is the first time you have seen this screen, lower the output. If it keeps happening, check the gain before the plugin.",
        "Physical memory dump complete.\nKotoba Audio technical support is standing by."};
    int y = 140;
    for (const auto* p : paragraphs)
    {
        g.drawFittedText(p, 52, y, getWidth() - 104, 70, Justification::topLeft, 3, 1.0f);
        y += 88;
    }
}
} // namespace kotoba::yamabiko::ui
