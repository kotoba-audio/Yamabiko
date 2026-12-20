#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace kotoba::yamabiko
{
namespace id
{
inline constexpr auto algo = "algo", preDelay = "predelay", size = "size", decay = "decay", diffusion = "diffusion",
                      width = "width", lowCut = "lowcut", highCut = "highcut", mix = "mix", low = "lowdecay",
                      mid = "middecay", high = "highdecay", duck = "duck", sync = "sync", note = "note",
                      freeze = "freeze", purge = "purge", sens = "sensitivity", phrase = "throw", trigger = "trigger",
                      gap = "gap", split = "split", algoC = "algoc", algoD = "algod", balance = "balance",
                      tune = "tune", key = "key", scale = "scale", tuneAmount = "tuneamount", crush = "crush",
                      crushAmount = "crushamount", output = "output";
}

inline const juce::StringArray kAlgoNames{"Room", "Hall", "Plate", "Chamber"};
inline const juce::StringArray kNoteNames{"1/64", "1/32", "1/16", "1/8"};
/** Same notes in quarter-note beats. */
inline constexpr double kNoteBeats[] = {0.0625, 0.125, 0.25, 0.5};

/** Slider position (0..1) <-> value laws of the mock-up. */
inline float decaySeconds(float p) { return 0.2f + p * p * 11.8f; }
inline float cutHz(float p) { return 20.0f * std::pow(1000.0f, p); }

struct Preset
{
    const char* name;
    int v[8]; ///< mock-up slider positions: pre-delay, size, decay, diffusion, width, low cut, high cut, mix
};
inline constexpr Preset kPresets[] = {{"Black Aurora", {28, 62, 55, 70, 80, 12, 78, 42}},
                                      {"Bathroom", {8, 18, 22, 40, 60, 20, 80, 35}},
                                      {"My Documents", {15, 35, 35, 55, 55, 15, 70, 30}},
                                      {"Cathedral.zip", {45, 92, 88, 85, 95, 10, 66, 55}},
                                      {"NT Hangar", {35, 78, 70, 45, 90, 25, 85, 48}}};

/** Real values of a preset, in the order of the eight main parameters. */
inline float presetValue(const Preset& p, int i)
{
    const auto x = static_cast<float>(p.v[i]);
    if (i == 0)
        return x * 2.5f;
    if (i == 2)
        return decaySeconds(x / 100.0f);
    if (i == 5 || i == 6)
        return cutHz(x / 100.0f);
    return x;
}
inline constexpr const char* kMainIds[8] = {id::preDelay, id::size,   id::decay,   id::diffusion,
                                            id::width,    id::lowCut, id::highCut, id::mix};

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    using Text = std::function<String(float, int)>;

    const Text percent = [](float v, int) { return String(roundToInt(v)) + "%"; };
    const Text millis = [](float v, int) { return String(roundToInt(v)) + " ms"; };
    const Text seconds = [](float v, int) { return String(v, 1) + " s"; };
    const Text hertz = [](float v, int) {
        return v >= 1000.0f ? String(v / 1000.0f, 1) + " kHz" : String(roundToInt(v)) + " Hz";
    };
    const Text times = [](float v, int) { return String(v, 2) + "x"; };
    const Text decibels = [](float v, int) { return String(v > 0.05f ? "+" : "") + String(v, 1) + " dB"; };

    auto addFloat = [&l](const char* paramId, const char* name, NormalisableRange<float> range, float def, Text text) {
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{paramId, 1}, name, range, def,
                                                    AudioParameterFloatAttributes().withStringFromValueFunction(text)));
    };
    auto addBool = [&l](const char* paramId, const char* name, bool def) {
        l.add(std::make_unique<AudioParameterBool>(ParameterID{paramId, 1}, name, def));
    };
    auto addChoice = [&l](const char* paramId, const char* name, const StringArray& items, int def) {
        l.add(std::make_unique<AudioParameterChoice>(ParameterID{paramId, 1}, name, items, def));
    };
    const NormalisableRange<float> pct(0.0f, 100.0f);
    const NormalisableRange<float> decayRange(
        0.2f, 12.0f, [](float, float, float p) { return decaySeconds(p); },
        [](float, float, float v) { return std::sqrt(jlimit(0.0f, 1.0f, (v - 0.2f) / 11.8f)); });
    const NormalisableRange<float> cutRange(
        20.0f, 20000.0f, [](float, float, float p) { return cutHz(p); },
        [](float, float, float v) { return jlimit(0.0f, 1.0f, std::log10(v / 20.0f) / 3.0f); });
    auto& a = id::preDelay;
    const auto& d = kPresets[0];

    addChoice(id::algo, "Algorithm", kAlgoNames, 1);
    addFloat(a, "Pre-delay", {0.0f, 250.0f}, presetValue(d, 0), millis);
    addFloat(id::size, "Size", pct, presetValue(d, 1), percent);
    addFloat(id::decay, "Decay", decayRange, presetValue(d, 2), seconds);
    addFloat(id::diffusion, "Diffusion", pct, presetValue(d, 3), percent);
    addFloat(id::width, "Width", pct, presetValue(d, 4), percent);
    addFloat(id::lowCut, "Low cut", cutRange, presetValue(d, 5), hertz);
    addFloat(id::highCut, "High cut", cutRange, presetValue(d, 6), hertz);
    addFloat(id::mix, "Mix", pct, presetValue(d, 7), percent);
    addFloat(id::low, "Low decay", {0.5f, 1.5f}, 1.1f, times);
    addFloat(id::mid, "Mid decay", {0.5f, 1.5f}, 1.0f, times);
    addFloat(id::high, "High decay", {0.5f, 1.5f}, 0.85f, times);
    addFloat(id::duck, "Ducking", pct, 30.0f, percent);
    addBool(id::sync, "Sync pre-delay", false);
    addChoice(id::note, "Pre-delay note", kNoteNames, 1);
    addBool(id::freeze, "Freeze", false);
    addBool(id::purge, "Chord Purge", true);
    addFloat(id::sens, "Purge sensitivity", pct, 55.0f, percent);
    addBool(id::phrase, "Phrase Throw", false);
    addChoice(id::trigger, "Throw trigger", {"Last word", "Last note"}, 0);
    addFloat(id::gap, "Throw gap", {100.0f, 1000.0f}, 460.0f, millis);
    addBool(id::split, "Attack / Body split", false);
    addChoice(id::algoC, "Attack algorithm (C:)", kAlgoNames, 0);
    addChoice(id::algoD, "Body algorithm (D:)", kAlgoNames, 1);
    addFloat(id::balance, "Attack / Body balance", pct, 60.0f, [](float v, int) {
        return String(100 - roundToInt(v)) + "/" + String(roundToInt(v));
    });
    addBool(id::tune, "Tuned Tail", true);
    addChoice(id::key, "Key", {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 9);
    addChoice(id::scale, "Scale", {"Minor", "Major"}, 0);
    addFloat(id::tuneAmount, "Tuning amount", pct, 45.0f, percent);
    addBool(id::crush, "Bounce Decay", false);
    addFloat(id::crushAmount, "Compression amount", pct, 40.0f, percent);
    addFloat(id::output, "Output", {-28.0f, 12.0f}, 0.0f, decibels);
    return l;
}
} // namespace kotoba::yamabiko
