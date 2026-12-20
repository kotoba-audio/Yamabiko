// Renders demo WAV files of every algorithm and function through the real plug-in, for listening.
// usage: YamabikoRender outDir [input.wav]
// Without input.wav, a synthetic test signal is used (drum hits, two chords, a short phrase).
#include "plugin/PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cstdio>

using namespace kotoba::yamabiko;

namespace
{
constexpr double kSr = 48000.0;

double hz(int midi) { return 440.0 * std::pow(2.0, (midi - 69) / 12.0); }

void note(juce::AudioBuffer<float>& b, double at, double length, int midi, float level)
{
    const int start = static_cast<int>(at * kSr), n = static_cast<int>(length * kSr);
    for (int i = 0; i < n && start + i < b.getNumSamples(); ++i)
    {
        const double t = i / kSr;
        const double env = std::min(1.0, t / 0.008) * std::exp(-t * 1.5) * std::min(1.0, (length - t) / 0.03);
        double s = 0;
        for (int h = 1; h <= 5; ++h)
            s += std::sin(juce::MathConstants<double>::twoPi * hz(midi) * h * t) / (h * h);
        for (int c = 0; c < 2; ++c)
            b.addSample(c, start + i, static_cast<float>(level * env * s));
    }
}

void hit(juce::AudioBuffer<float>& b, double at, float level, juce::Random& rng)
{
    const int start = static_cast<int>(at * kSr);
    for (int i = 0; i < static_cast<int>(0.12 * kSr) && start + i < b.getNumSamples(); ++i)
    {
        const float v = level * (rng.nextFloat() * 2.0f - 1.0f) * static_cast<float>(std::exp(-i / (0.02 * kSr)));
        for (int c = 0; c < 2; ++c)
            b.addSample(c, start + i, v);
    }
}

/** 0-2 s drum hits, 2-6 s A minor then F major, 6.5-8 s a five-note phrase, then 5 s of silence. */
juce::AudioBuffer<float> testSignal()
{
    juce::AudioBuffer<float> b(2, static_cast<int>(13.0 * kSr));
    b.clear();
    juce::Random rng(7);
    for (int i = 0; i < 4; ++i)
        hit(b, 0.1 + 0.5 * i, 0.5f, rng);
    for (int m : {57, 60, 64})
        note(b, 2.2, 1.8, m, 0.12f);
    for (int m : {53, 57, 60})
        note(b, 4.1, 1.8, m, 0.12f);
    const int phrase[] = {69, 72, 71, 67, 64};
    for (int i = 0; i < 5; ++i)
        note(b, 6.5 + 0.28 * i, i == 4 ? 0.5 : 0.24, phrase[i], 0.3f);
    return b;
}

struct Setting
{
    const char* paramId;
    float value;
};

bool render(const juce::File& file, const juce::AudioBuffer<float>& input, std::initializer_list<Setting> settings,
            double freezeAt = -1.0)
{
    YamabikoProcessor plugin;
    auto set = [&plugin](const char* paramId, float v) {
        auto* p = plugin.getState().getParameter(paramId);
        p->setValueNotifyingHost(p->convertTo0to1(v));
    };
    // A neutral base: every special function off unless the demo turns it on.
    for (const auto* off : {id::purge, id::tune, id::phrase, id::split, id::crush})
        set(off, 0.0f);
    set(id::duck, 0.0f);
    for (const auto& s : settings)
        set(s.paramId, s.value);

    plugin.setPlayConfigDetails(2, 2, kSr, 512);
    plugin.prepareToPlay(kSr, 512);
    juce::AudioBuffer<float> audio(input);
    juce::MidiBuffer midi;
    for (int pos = 0; pos < audio.getNumSamples(); pos += 512)
    {
        if (freezeAt >= 0.0 && pos >= freezeAt * kSr)
            set(id::freeze, 1.0f);
        const int n = std::min(512, audio.getNumSamples() - pos);
        juce::AudioBuffer<float> block(audio.getArrayOfWritePointers(), 2, pos, n);
        plugin.processBlock(block, midi);
    }
    if (plugin.isClipped())
        std::printf("WARNING: %s clipped and was cut\n", file.getFileName().toRawUTF8());

    file.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
    if (stream == nullptr)
        return false;
    auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions()
                                                  .withSampleRate(kSr)
                                                  .withNumChannels(2)
                                                  .withBitsPerSample(24));
    if (writer == nullptr)
        return false;
    std::printf("%s\n", file.getFileName().toRawUTF8());
    return writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());
}
} // namespace

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::printf("usage: YamabikoRender outDir [input.wav]\n");
        return 1;
    }
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]);
    if (!dir.createDirectory())
        return std::printf("cannot create %s\n", argv[1]), 1;

    auto input = testSignal();
    if (argc > 2)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(
            formats.createReaderFor(juce::File::getCurrentWorkingDirectory().getChildFile(argv[2])));
        if (reader == nullptr)
            return std::printf("cannot read %s\n", argv[2]), 1;
        if (std::abs(reader->sampleRate - kSr) > 1.0)
            return std::printf("input must be 48 kHz\n"), 1;
        input.setSize(2, static_cast<int>(reader->lengthInSamples + static_cast<juce::int64>(5 * kSr)));
        input.clear();
        reader->read(&input, 0, static_cast<int>(reader->lengthInSamples), 0, true, true);
    }

    bool ok = true;
    auto out = [&dir](const char* name) { return dir.getChildFile(name); };
    ok &= render(out("00-dry.wav"), input, {{id::mix, 0.0f}});
    ok &= render(out("01-room.wav"), input, {{id::algo, 0.0f}});
    ok &= render(out("02-hall.wav"), input, {{id::algo, 1.0f}});
    ok &= render(out("03-plate.wav"), input, {{id::algo, 2.0f}});
    ok &= render(out("04-chamber.wav"), input, {{id::algo, 3.0f}});
    ok &= render(out("05-freeze-at-5s.wav"), input, {}, 5.0);
    ok &= render(out("06-ducking.wav"), input, {{id::duck, 90.0f}, {id::mix, 55.0f}});
    ok &= render(out("07-chord-purge-off.wav"), input, {{id::decay, 8.0f}});
    ok &= render(out("08-chord-purge-on.wav"), input, {{id::decay, 8.0f}, {id::purge, 1.0f}});
    ok &= render(out("09-phrase-throw-word.wav"), input, {{id::phrase, 1.0f}, {id::mix, 55.0f}});
    ok &= render(out("10-phrase-throw-note.wav"), input, {{id::phrase, 1.0f}, {id::trigger, 1.0f}, {id::mix, 55.0f}});
    ok &= render(out("11-attack-body-room-hall.wav"), input, {{id::split, 1.0f}, {id::algoC, 0.0f}, {id::algoD, 1.0f}, {id::mix, 55.0f}});
    ok &= render(out("12-tuned-tail-A-minor.wav"), input, {{id::tune, 1.0f}, {id::tuneAmount, 90.0f}, {id::mix, 55.0f}});
    ok &= render(out("13-bounce-decay.wav"), input, {{id::crush, 1.0f}, {id::crushAmount, 90.0f}, {id::mix, 55.0f}});
    ok &= render(out("14-bright-to-dark-bands.wav"), input, {{id::low, 1.5f}, {id::high, 0.5f}, {id::decay, 5.0f}});
    return ok ? 0 : 1;
}
