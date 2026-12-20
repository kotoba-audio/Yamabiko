#pragma once

#include "dsp/Util.h"

/** Phrase Throw: keeps the last seconds of input and, once `gap` of silence has proven that a
    phrase is over, replays its last word or last note into the reverb.
    Limit (a word is only known to be last after the silence): the reverb starts `gap` after the
    phrase ends. The dry signal is never delayed, so no plug-in latency is reported.
    "Last word" = since the last pause of 60 ms or more (1.5 s at most).
    "Last note" = since the last attack (1 s at most). */
namespace kotoba::yamabiko::dsp
{
class PhraseThrow
{
public:
    void prepare(double sampleRate)
    {
        sr = sampleRate;
        ring[0].prepare(static_cast<int>(4.0 * sr));
        ring[1].prepare(static_cast<int>(4.0 * sr));
        fast.set(0.001, 0.02, sr);
        slow.set(0.04, 0.1, sr);
        peakFall = static_cast<float>(std::exp(-1.0 / (2.0 * sr)));
        clear();
    }

    void clear()
    {
        ring[0].clear();
        ring[1].clear();
        fast.clear();
        slow.clear();
        peak = 0;
        now = lastActive = lastOnset = wordStart = noteStart = 0;
        pending = false;
        playLeft = playLen = 0;
        throws = 0;
    }

    void process(float inL, float inR, int gapSamples, bool lastNote, float& outL, float& outR)
    {
        ring[0].push(inL);
        ring[1].push(inR);
        const float mono = 0.5f * (inL + inR);
        const float f = fast.process(mono), s = slow.process(mono);
        peak = std::max(f, peak * peakFall);
        const bool active = f > std::max(0.004f, 0.08f * peak);

        if (active)
        {
            const bool afterPause = !pending || now - lastActive > static_cast<long long>(0.06 * sr);
            if (afterPause)
                wordStart = noteStart = lastOnset = now;
            else if (f > 1.8f * s && now - lastOnset > static_cast<long long>(0.12 * sr))
                noteStart = lastOnset = now;
            lastActive = now;
            pending = true;
        }
        else if (pending && now - lastActive >= gapSamples)
        {
            pending = false;
            const auto end = lastActive + static_cast<long long>(0.03 * sr);
            const auto maxLen = static_cast<long long>((lastNote ? 1.0 : 1.5) * sr);
            // 10 ms of pre-roll so the attack is not clipped.
            const auto start = std::max(end - maxLen, (lastNote ? noteStart : wordStart) - static_cast<long long>(0.01 * sr));
            playLen = playLeft = static_cast<int>(std::max<long long>(1, std::min(end, now) - std::max<long long>(0, start)));
            playDelay = static_cast<int>(now - std::max<long long>(0, start)) + 1;
            ++throws;
        }

        outL = outR = 0.0f;
        if (playLeft > 0)
        {
            const int done = playLen - playLeft;
            const auto ramp = static_cast<float>(0.01 * sr);
            const float g = std::min({1.0f, static_cast<float>(done) / ramp, static_cast<float>(playLeft) / ramp});
            outL = g * ring[0].read(playDelay);
            outR = g * ring[1].read(playDelay);
            --playLeft;
        }
        ++now;
    }

    int throwCount() const { return throws; }
    bool waiting() const { return pending; }

private:
    double sr = 48000.0;
    Delay ring[2];
    Envelope fast, slow;
    float peak = 0, peakFall = 1;
    long long now = 0, lastActive = 0, lastOnset = 0, wordStart = 0, noteStart = 0;
    int playLeft = 0, playLen = 0, playDelay = 1, throws = 0;
    bool pending = false;
};
} // namespace kotoba::yamabiko::dsp
