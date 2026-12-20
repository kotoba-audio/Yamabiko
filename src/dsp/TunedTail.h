#pragma once

#include "dsp/Util.h"

/** Tuned Tail: resonators on the notes of a key, over three octaves, applied to the wet signal
    (outside the feedback loop, so they cannot make it unstable). */
namespace kotoba::yamabiko::dsp
{
class TunedTail
{
public:
    static constexpr int kNotes = 21;

    void prepare(double sampleRate)
    {
        sr = sampleRate;
        key = -1;
        meterA = timeCoef(0.05, sr);
        clear();
    }

    void clear()
    {
        for (auto& ch : bank)
            for (auto& b : ch)
                b.clear();
        plainPower = tunedPower = 0.0f;
    }

    void set(int newKey, bool newMajor)
    {
        if (newKey == key && newMajor == major)
            return;
        key = newKey;
        major = newMajor;
        const int majorSteps[7] = {0, 2, 4, 5, 7, 9, 11}, minorSteps[7] = {0, 2, 3, 5, 7, 8, 10};
        for (int i = 0; i < kNotes; ++i)
        {
            const int degree = i % 7;
            const int midi = 48 + key + (major ? majorSteps : minorSteps)[degree] + 12 * (i / 7);
            const double f = 440.0 * std::pow(2.0, (midi - 69) / 12.0);
            // Tonic, third and fifth ring louder than the passing notes.
            weight[i] = degree == 0 ? 1.0f : degree == 4 ? 0.8f : degree == 2 ? 0.7f : 0.3f;
            for (auto& ch : bank)
                ch[i].bandPass(sr, f, 60.0);
        }
    }

    /** amount 0..1 crossfades from the plain tail to the resonances. */
    void process(float& l, float& r, float amount)
    {
        const float plain[2] = {l, r};
        float tuned[2] = {0.0f, 0.0f};
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < kNotes; ++i)
                tuned[c] += weight[i] * bank[c][i].process(plain[c]);
        // Level matching: the resonances are brought to the loudness of the plain tail, so a note
        // sitting on a resonance cannot jump out (and trip the clip cut-out).
        plainPower = undenorm(plainPower + meterA * (plain[0] * plain[0] + plain[1] * plain[1] - plainPower));
        tunedPower = undenorm(tunedPower + meterA * (tuned[0] * tuned[0] + tuned[1] * tuned[1] - tunedPower));
        const float match = std::min(6.0f, std::sqrt(plainPower / (tunedPower + 1.0e-12f)));
        l += amount * (tuned[0] * match - l);
        r += amount * (tuned[1] * match - r);
    }

private:
    double sr = 48000.0;
    int key = -1;
    bool major = false;
    float meterA = 0.001f, plainPower = 0, tunedPower = 0, weight[kNotes] = {};
    Biquad bank[2][kNotes];
};
} // namespace kotoba::yamabiko::dsp
