#include "plugin/PluginEditor.h"

#include <YamabikoData.h>

namespace kotoba::yamabiko
{
using namespace ui;
using juce::Justification;
using juce::Rectangle;

namespace
{
constexpr double kMinScale = 0.5, kMaxScale = 1.5;

juce::Image logoImage()
{
    return juce::ImageCache::getFromMemory(YamabikoData::kotobakanji_png, YamabikoData::kotobakanji_pngSize);
}
} // namespace

juce::String YamabikoEditor::textOf(const char* paramId) const
{
    auto* p = processor.getState().getParameter(paramId);
    return p->getText(p->getValue(), 32);
}

bool YamabikoEditor::isOn(const char* paramId) const
{
    return processor.getState().getRawParameterValue(paramId)->load() >= 0.5f;
}

void YamabikoEditor::addSlider(const char* paramId, Rectangle<int> bounds, bool vertical)
{
    auto& p = *processor.getState().getParameter(paramId);
    auto* s = sliders.add(new juce::Slider(vertical ? juce::Slider::LinearVertical : juce::Slider::LinearHorizontal,
                                           juce::Slider::NoTextBox));
    s->setTitle(p.getName(64));
    s->setWantsKeyboardFocus(true);
    s->setBounds(bounds);
    canvas.addAndMakeVisible(s);
    sliderAttachments.add(new juce::SliderParameterAttachment(dynamic_cast<juce::RangedAudioParameter&>(p), *s));
}

void YamabikoEditor::addToggle(const char* paramId, const juce::String& text, Rectangle<int> bounds)
{
    auto* b = buttons.add(new juce::ToggleButton(text));
    b->setBounds(bounds);
    canvas.addAndMakeVisible(b);
    buttonAttachments.add(new juce::ButtonParameterAttachment(
        dynamic_cast<juce::RangedAudioParameter&>(*processor.getState().getParameter(paramId)), *b));
}

void YamabikoEditor::addCombo(const char* paramId, Rectangle<int> bounds)
{
    auto& p = dynamic_cast<juce::AudioParameterChoice&>(*processor.getState().getParameter(paramId));
    auto* c = combos.add(new juce::ComboBox(p.getName(64)));
    c->setTitle(p.getName(64));
    c->addItemList(p.choices, 1);
    c->setBounds(bounds);
    canvas.addAndMakeVisible(c);
    comboAttachments.add(new juce::ComboBoxParameterAttachment(p, *c));
}

YamabikoEditor::YamabikoEditor(YamabikoProcessor& p) : AudioProcessorEditor(p), processor(p)
{
    setLookAndFeel(&lookAndFeel);
    setTitle("Yamabiko");
    addAndMakeVisible(canvas);
    canvas.setSize(kW, kH);
    canvas.setOpaque(true);
    backdrop = makeBackdrop(kW, kH, 2.0f, logoImage());
    lastPurges = p.getPurgeCount();

    // Preset row.
    for (int i = 0; i < static_cast<int>(std::size(kPresets)); ++i)
        preset.addItem(kPresets[i].name, i + 1);
    preset.setTitle("Preset");
    preset.setBounds(68, 79, 150, 22);
    preset.setSelectedId(p.getPresetIndex() + 1, juce::dontSendNotification);
    preset.onChange = [this] { processor.selectPreset(preset.getSelectedId() - 1); };
    canvas.addAndMakeVisible(preset);

    auto* algoParam = processor.getState().getParameter(id::algo);
    const int algoX[] = {230, 282, 330, 378}, algoW[] = {52, 48, 48, 68};
    for (int i = 0; i < 4; ++i)
    {
        algos[i].setButtonText(kAlgoNames[i]);
        algos[i].setBounds(algoX[i], 76, algoW[i] + 2, 28);
        algos[i].onClick = [algoParam, i] {
            algoParam->beginChangeGesture();
            algoParam->setValueNotifyingHost(algoParam->convertTo0to1(static_cast<float>(i)));
            algoParam->endChangeGesture();
        };
        canvas.addAndMakeVisible(algos[i]);
    }
    freeze.setComponentID("orb");
    freeze.setClickingTogglesState(true);
    freeze.setBounds(624, 71, 72, 38);
    canvas.addAndMakeVisible(freeze);
    buttonAttachments.add(new juce::ButtonParameterAttachment(
        dynamic_cast<juce::RangedAudioParameter&>(*p.getState().getParameter(id::freeze)), freeze));

    graph.setBounds(24, 113, 558, 198);
    gauges.setBounds(588, 113, 108, 198);
    graph.setTitle("Reverb tail drawing");
    canvas.addAndMakeVisible(graph);
    canvas.addAndMakeVisible(gauges);

    // Volume Control.
    for (int i = 0; i < 8; ++i)
        addSlider(kMainIds[i], Rectangle<int>(33 + juce::roundToInt(i * 81.75) + 28, 355, 26, 124), true);

    // Decay by frequency, dynamics and timing.
    addSlider(id::low, {70, 531, 236, 22});
    addSlider(id::mid, {70, 553, 236, 22});
    addSlider(id::high, {70, 575, 236, 22});
    addSlider(id::duck, {430, 533, 214, 22});
    addToggle(id::sync, "Sync pre-delay to tempo", {372, 564, 180, 22});
    addCombo(id::note, {560, 564, 66, 22});

    // Recycle Bin, Task Scheduler.
    addToggle(id::purge, "Empty the tail when the chord changes", {33, 638, 300, 22});
    addSlider(id::sens, {100, 665, 164, 22});
    emptyButton.setBounds(270, 662, 80, 28);
    emptyButton.onClick = [this] { processor.emptyNow(); };
    canvas.addAndMakeVisible(emptyButton);
    addToggle(id::phrase, "Open the reverb only at phrase ends", {372, 638, 300, 22});
    addCombo(id::trigger, {416, 665, 88, 22});
    addSlider(id::gap, {542, 665, 100, 22});

    // Disk Management, Regional Settings.
    addToggle(id::split, "Split", {33, 731, 50, 22});
    addCombo(id::algoC, {136, 731, 72, 22});
    addCombo(id::algoD, {260, 731, 76, 22});
    addSlider(id::balance, {56, 757, 216, 22});
    addToggle(id::tune, "Tune to", {372, 731, 72, 22});
    addCombo(id::key, {450, 731, 58, 22});
    addCombo(id::scale, {514, 731, 76, 22});
    addSlider(id::tuneAmount, {424, 757, 220, 22});

    // NTFS Compression, taskbar.
    addToggle(id::crush, "Compress each reflection again", {33, 825, 214, 22});
    addSlider(id::crushAmount, {256, 825, 266, 22});
    addSlider(id::output, {460, 927, 112, 22});

    blueScreen.setBounds(0, 0, kW, kH);
    blueScreen.onRestart = [this] {
        processor.restartAfterClip();
        refresh();
    };
    canvas.addChildComponent(blueScreen);

    refresh();
    setResizable(true, true);
    setResizeLimits(juce::roundToInt(kW * kMinScale), juce::roundToInt(kH * kMinScale), juce::roundToInt(kW * kMaxScale),
                    juce::roundToInt(kH * kMaxScale));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio(static_cast<double>(kW) / kH);
    // Open at full size, or smaller on a screen that cannot hold it.
    double scale = 1.0;
    if (const auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        scale = juce::jlimit(kMinScale, 1.0, (display->userBounds.getHeight() - 80) / static_cast<double>(kH));
    setSize(juce::roundToInt(kW * scale), juce::roundToInt(kH * scale));
    startTimerHz(30);
}

YamabikoEditor::~YamabikoEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void YamabikoEditor::refresh()
{
    auto& state = processor.getState();
    auto pos = [&state](const char* paramId) { return state.getParameter(paramId)->getValue() * 100.0f; };
    const auto now = juce::Time::getMillisecondCounter();
    if (processor.getPurgeCount() != lastPurges)
    {
        lastPurges = processor.getPurgeCount();
        purgedUntil = now + 900;
    }
    const bool purged = now < purgedUntil, frozen = isOn(id::freeze), split = isOn(id::split);
    status = purged ? "Emptying Recycle Bin..."
             : frozen ? "Tail frozen"
             : isOn(id::phrase) ? "Waiting for phrase end"
                                : "Ready";

    const int algo = juce::roundToInt(state.getRawParameterValue(id::algo)->load());
    for (int i = 0; i < 4; ++i)
    {
        algos[i].setToggleState(!split && i == algo, juce::dontSendNotification);
        algos[i].setEnabled(!split);
        algos[i].setAlpha(split ? 0.55f : 1.0f);
    }
    preset.setSelectedId(processor.getPresetIndex() + 1, juce::dontSendNotification);

    TailGraph::State s;
    s.preDelay = pos(id::preDelay);
    s.size = pos(id::size);
    s.decay = pos(id::decay);
    s.diffusion = pos(id::diffusion);
    s.low = pos(id::low);
    s.mid = pos(id::mid);
    s.high = pos(id::high);
    s.split = pos(id::balance);
    s.crush = pos(id::crushAmount);
    s.splitOn = split;
    s.freeze = frozen;
    s.crushOn = isOn(id::crush);
    s.throwOn = isOn(id::phrase);
    s.purged = purged;
    s.rt = frozen ? juce::String::fromUTF8("\xe2\x88\x9e") : textOf(id::decay);
    s.status = status;

    meterDb = std::max(juce::Decibels::gainToDecibels(processor.takePeak(), -100.0f), meterDb - 1.5f);
    const bool clipped = processor.isClipped();
    if (clipped != blueScreen.isVisible())
    {
        blueScreen.setVisible(clipped);
        if (clipped)
            blueScreen.toFront(true);
    }

    // Repaint only when something shown has changed.
    juce::String key;
    for (auto* param : processor.getParameters())
        key << param->getValue() << ';';
    key << s.status << juce::roundToInt(meterDb / 3.0f) << processor.getPresetIndex()
        << processor.getSampleRate();
    if (key == shownState)
        return;
    shownState = key;
    graph.update(s);
    gauges.update(s.size, frozen ? 100.0f : s.decay, pos(id::mix), textOf(id::size), s.rt, textOf(id::mix));
    canvas.repaint();
}

void YamabikoEditor::paintCanvas(juce::Graphics& g)
{
    g.drawImage(backdrop, Rectangle<float>(0.0f, 0.0f, kW, kH));
    const juce::String presetName = kPresets[processor.getPresetIndex()].name;

    // The kanji only when the system has a font for them (no tofu boxes).
    juce::String title = "Yamabiko ";
    const auto kanji = juce::String::fromUTF8("\xe5\xb1\xb1\xe5\xbd\xa6");
    const auto base = sans(12.0f, juce::Font::bold);
    const auto fallback = base.findSuitableFontForText(kanji);
    if (auto face = fallback.getTypefacePtr(); face != nullptr && face->getNominalGlyphForCodepoint(0x5c71).has_value())
        title << kanji << " ";
    title << "- " << presetName << " - Kotoba Audio";
    g.setFont(base);
    for (const auto& [dx, dy] : {std::pair<int, int>{-1, 0}, {1, 0}, {0, -1}, {0, 1}})
    {
        g.setColour(juce::Colours::white.withAlpha(0.7f));
        g.drawText(title, 56 + dx, 6 + dy, 520, 28, Justification::centredLeft, true);
    }
    g.setColour(juce::Colours::black);
    g.drawText(title, 56, 6, 520, 28, Justification::centredLeft, true);

    // Breadcrumb.
    const Rectangle<float> crumb(330.0f, 42.0f, 252.0f, 20.0f);
    g.setColour(juce::Colour(0x26ffffff));
    g.fillRoundedRectangle(crumb, 3.0f);
    g.setColour(juce::Colour(0x77ffffff));
    g.drawRoundedRectangle(crumb, 3.0f, 1.0f);
    g.setColour(juce::Colours::white);
    g.setFont(sans(11.0f));
    const auto arrow = juce::String::fromUTF8(" \xe2\x96\xb8 ");
    g.drawFittedText("Kotoba Audio" + arrow + "Yamabiko" + arrow + presetName, crumb.reduced(8.0f, 0.0f).toNearestInt(),
                     Justification::centredLeft, 1, 0.8f);

    // Values.
    for (int i = 0; i < 8; ++i)
    {
        auto text = textOf(kMainIds[i]);
        if (i == 0 && isOn(id::sync))
            text = textOf(id::note);
        if (i == 2 && isOn(id::freeze))
            text = juce::String::fromUTF8("\xe2\x88\x9e");
        drawField(g, {33.0f + static_cast<float>(i) * 81.75f + 10.0f, 481.0f, 62.0f, 18.0f}, text, Justification::centred);
    }
    g.setColour(juce::Colours::black);
    g.setFont(sans(11.0f));
    auto value = [&](const char* paramId, int x, int y, int w) {
        g.drawText(textOf(paramId), x, y, w, 22, Justification::centredRight, false);
    };
    value(id::low, 310, 531, 40);
    value(id::mid, 310, 553, 40);
    value(id::high, 310, 575, 40);
    value(id::duck, 648, 533, 40);
    value(id::gap, 644, 665, 46);
    value(id::balance, 298, 757, 52);
    value(id::tuneAmount, 648, 757, 40);

    drawField(g, {532.0f, 826.0f, 156.0f, 20.0f},
              isOn(id::crush) ? juce::String(dsp::crushBits(processor.getState().getRawParameterValue(id::crushAmount)->load() * 0.01f)) + "-bit per bounce"
                              : juce::String("Not compressed"),
              Justification::centredLeft);

    // Status bar.
    drawField(g, {18.0f, 878.0f, 170.0f, 20.0f}, status, Justification::centredLeft);
    const Rectangle<float> progress(190.0f, 878.0f, 384.0f, 20.0f);
    g.setGradientFill(gloss(progress, 0xffe9e9e9, 0xfff8f8f8, 0xffffffff, 0xffd6d6d6));
    g.fillRoundedRectangle(progress, 3.0f);
    const float amount = isOn(id::freeze) ? 1.0f
                         : status.startsWith("Emptying") ? 0.0f
                                                         : processor.getState().getParameter(id::decay)->getValue();
    if (amount > 0.0f)
    {
        const auto done = progress.reduced(1.0f).withWidth((progress.getWidth() - 2.0f) * amount);
        g.setGradientFill(gloss(done, 0xffcdfbc4, 0xff4ee04a, 0xff08b414, 0xff4fe36a));
        g.fillRoundedRectangle(done, 2.0f);
    }
    g.setColour(juce::Colour(0xff7a8a9a));
    g.drawRoundedRectangle(progress, 3.0f, 1.0f);
    const bool split = isOn(id::split);
    drawField(g, {576.0f, 878.0f, 68.0f, 20.0f}, split ? juce::String("C: + D:") : textOf(id::algo), Justification::centred);
    const double rate = processor.getSampleRate() > 0 ? processor.getSampleRate() : 48000.0;
    drawField(g, {646.0f, 878.0f, 56.0f, 20.0f},
              juce::String(rate / 1000.0, std::fmod(rate, 1000.0) > 1.0 ? 1 : 0) + " kHz", Justification::centred);

    // Output gain and level (3 dB per segment, the last one at 0 dBFS).
    g.setColour(juce::Colours::white);
    g.setFont(sans(11.0f));
    g.drawText(textOf(id::output), 576, 928, 52, 20, Justification::centredLeft, false);
    const int lit = juce::jlimit(0, 14, static_cast<int>(std::ceil((meterDb + 42.0f) / 3.0f)));
    for (int i = 0; i < 14; ++i)
    {
        g.setColour(juce::Colour(i < lit ? (i > 11 ? 0xffc00000 : i > 8 ? 0xffc0c000 : 0xff008000) : 0xff808080));
        g.fillRect(629 + i * 6, 931, 5, 14);
    }
}

void YamabikoEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff041630));
}

void YamabikoEditor::resized()
{
    // Some hosts ignore the fixed aspect ratio: fit both dimensions and centre.
    const float w = static_cast<float>(getWidth()), h = static_cast<float>(getHeight());
    const float scale = juce::jmin(w / kW, h / kH);
    canvas.setTransform(juce::AffineTransform::scale(scale).translated((w - kW * scale) * 0.5f, (h - kH * scale) * 0.5f));
}
} // namespace kotoba::yamabiko
