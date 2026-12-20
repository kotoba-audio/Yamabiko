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
        clear();
    }

    void clear()
    {
        for (auto& ch : bank)
            for (auto& b : ch)
                b.clear();
    }

    void set(int newKey, bool newMajor)
    {
        if (newKey == key && newMajor == major)
            return;
        key = newKey;
        major = newMajor;
        const int majorSteps[7] = {0, 2, 4, 5, 7, 9, 11}, minorSteps[7] = {0, 2, 3, 5, 7, 8, 10};
        double power = 0;
        for (int i = 0; i < kNotes; ++i)
        {
            const int degree = i % 7;
            const int midi = 48 + key + (major ? majorSteps : minorSteps)[degree] + 12 * (i / 7);
            const double f = 440.0 * std::pow(2.0, (midi - 69) / 12.0);
            // Tonic, third and fifth ring louder than the passing notes.
            weight[i] = degree == 0 ? 1.0f : degree == 4 ? 0.8f : degree == 2 ? 0.7f : 0.3f;
            for (auto& ch : bank)
                ch[i].bandPass(sr, f, 60.0);
            power += weight[i] * weight[i] * kPi * f / (60.0 * sr);
        }
        makeup = static_cast<float>(std::min(8.0, 0.7 / std::sqrt(power)));
    }

    /** amount 0..1 crossfades from the plain tail to the resonances. */
    void process(float& l, float& r, float amount)
    {
        float* x[2] = {&l, &r};
        for (int c = 0; c < 2; ++c)
        {
            float sum = 0;
            for (int i = 0; i < kNotes; ++i)
                sum += weight[i] * bank[c][i].process(*x[c]);
            *x[c] += amount * (sum * makeup - *x[c]);
        }
    }

private:
    double sr = 48000.0;
    int key = -1;
    bool major = false;
    float makeup = 1, weight[kNotes] = {};
    Biquad bank[2][kNotes];
};
} // namespace kotoba::yamabiko::dsp
