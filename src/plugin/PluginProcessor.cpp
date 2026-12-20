#include "plugin/PluginProcessor.h"
#include "plugin/PluginEditor.h"

namespace kotoba::yamabiko
{
YamabikoProcessor::YamabikoProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout())
{
}

bool YamabikoProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() &&
           l.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

void YamabikoProcessor::prepareToPlay(double sampleRate, int)
{
    engine.prepare(sampleRate);
    clipped = false;
    restartRequest = emptyRequest = false;
}

dsp::Params YamabikoProcessor::readParams(double bpm) const noexcept
{
    auto index = [this](const char* paramId) { return juce::roundToInt(param(paramId)); };
    auto on = [this](const char* paramId) { return param(paramId) >= 0.5f; };
    auto algo = [&](const char* paramId) { return static_cast<dsp::Algo>(juce::jlimit(0, 3, index(paramId))); };

    dsp::Params p;
    p.algo = algo(id::algo);
    p.preDelayMs = on(id::sync)
                       ? static_cast<float>(kNoteBeats[juce::jlimit(0, 3, index(id::note))] * 60000.0 / bpm)
                       : param(id::preDelay);
    p.size = param(id::size) * 0.01f;
    p.decay = param(id::decay);
    p.diffusion = param(id::diffusion) * 0.01f;
    p.width = param(id::width) * 0.01f;
    p.lowCutHz = param(id::lowCut);
    p.highCutHz = param(id::highCut);
    p.mix = param(id::mix) * 0.01f;
    p.low = param(id::low);
    p.mid = param(id::mid);
    p.high = param(id::high);
    p.duck = param(id::duck) * 0.01f;
    p.freeze = on(id::freeze);
    p.purge = on(id::purge);
    p.sensitivity = param(id::sens) * 0.01f;
    p.phraseThrow = on(id::phrase);
    p.lastNote = index(id::trigger) == 1;
    p.gapMs = param(id::gap);
    p.split = on(id::split);
    p.algoC = algo(id::algoC);
    p.algoD = algo(id::algoD);
    p.balance = param(id::balance) * 0.01f;
    p.tune = on(id::tune);
    p.key = juce::jlimit(0, 11, index(id::key));
    p.major = index(id::scale) == 1;
    p.tuneAmount = param(id::tuneAmount) * 0.01f;
    p.crush = on(id::crush);
    p.crushAmount = param(id::crushAmount) * 0.01f;
    p.outGainDb = param(id::output);
    return p;
}

void YamabikoProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2)
        return;

    double bpm = 120.0; // used when the host gives no tempo
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            bpm = juce::jlimit(20.0, 999.0, pos->getBpm().orFallback(120.0));

    if (restartRequest.exchange(false))
        engine.restart();
    if (emptyRequest.exchange(false))
        engine.emptyNow();

    engine.process(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples(), readParams(bpm));

    clipped = engine.isClipped();
    purges = engine.purgeCount();
    peak = std::max(peak.load(), buffer.getMagnitude(0, buffer.getNumSamples()));
}

void YamabikoProcessor::setParam(const char* paramId, float value)
{
    if (auto* p = apvts.getParameter(paramId))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(value));
        p->endChangeGesture();
    }
}

void YamabikoProcessor::emptyNow()
{
    setParam(id::freeze, 0.0f);
    emptyRequest = true;
}

void YamabikoProcessor::restartAfterClip()
{
    setParam(id::output, 0.0f);
    clipped = false;
    restartRequest = true;
}

void YamabikoProcessor::selectPreset(int index)
{
    if (index < 0 || index >= static_cast<int>(std::size(kPresets)))
        return;
    apvts.state.setProperty("preset", index, nullptr);
    for (int i = 0; i < 8; ++i)
        setParam(kMainIds[i], presetValue(kPresets[index], i));
}

int YamabikoProcessor::getPresetIndex() const
{
    return juce::jlimit(0, static_cast<int>(std::size(kPresets)) - 1, static_cast<int>(apvts.state.getProperty("preset", 0)));
}

juce::AudioProcessorEditor* YamabikoProcessor::createEditor()
{
    return new YamabikoEditor(*this);
}

void YamabikoProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, dest);
}

void YamabikoProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
} // namespace kotoba::yamabiko

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new kotoba::yamabiko::YamabikoProcessor();
}
